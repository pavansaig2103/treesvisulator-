#include "AVLTree.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdlib>
#include <functional>
#include <random>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace {
int validateSubtree(
    const TreeSnapshot& snapshot,
    const std::unordered_map<int, const TreeNodeSnapshot*>& nodes,
    const std::optional<int>& key,
    const std::optional<int>& parent,
    const std::optional<int>& lower,
    const std::optional<int>& upper,
    std::unordered_set<int>& visited) {
  if (!key.has_value()) {
    return 0;
  }

  const auto found = nodes.find(*key);
  if (found == nodes.end()) {
    ADD_FAILURE() << "Snapshot references missing key " << *key;
    return 0;
  }
  const TreeNodeSnapshot& node = *found->second;
  EXPECT_EQ(node.parentKey, parent);
  if (lower.has_value()) {
    EXPECT_GT(node.key, *lower);
  }
  if (upper.has_value()) {
    EXPECT_LT(node.key, *upper);
  }
  EXPECT_TRUE(visited.insert(node.key).second);

  const int leftHeight = validateSubtree(snapshot, nodes, node.leftKey, node.key, lower, node.key, visited);
  const int rightHeight = validateSubtree(snapshot, nodes, node.rightKey, node.key, node.key, upper, visited);
  EXPECT_LE(std::abs(leftHeight - rightHeight), 1);
  const int expectedHeight = 1 + std::max(leftHeight, rightHeight);
  if (!node.storedHeight.has_value()) {
    ADD_FAILURE() << "AVL node has no stored height: " << node.key;
    return expectedHeight;
  }
  EXPECT_EQ(*node.storedHeight, expectedHeight);
  return expectedHeight;
}

void expectValidAVL(const AVLTree& tree) {
  const TreeSnapshot snapshot = tree.snapshot();
  EXPECT_EQ(snapshot.algorithm, "avl");
  std::unordered_map<int, const TreeNodeSnapshot*> nodes;
  for (const TreeNodeSnapshot& node : snapshot.nodes) {
    EXPECT_TRUE(nodes.emplace(node.key, &node).second);
  }
  std::unordered_set<int> visited;
  const int computedHeight = validateSubtree(snapshot, nodes, snapshot.rootKey, std::nullopt, std::nullopt, std::nullopt, visited);
  EXPECT_EQ(visited.size(), snapshot.nodes.size());
  EXPECT_EQ(computedHeight, tree.height());
}
}  // namespace

TEST(AVLTreeTest, EmptyAndSingleNode) {
  AVLTree tree;
  expectValidAVL(tree);
  EXPECT_EQ(tree.height(), 0);
  EXPECT_FALSE(tree.findMin().has_value());
  EXPECT_FALSE(tree.findMax().has_value());
  EXPECT_TRUE(tree.inorder().empty());

  ASSERT_TRUE(tree.insert(42));
  expectValidAVL(tree);
  EXPECT_EQ(tree.height(), 1);
  EXPECT_EQ(tree.findMin(), 42);
  EXPECT_EQ(tree.findMax(), 42);
}

TEST(AVLTreeTest, PerformsAllFourInsertionRotationCases) {
  const std::vector<std::vector<int>> cases = {
      {30, 20, 10},
      {10, 20, 30},
      {30, 10, 20},
      {10, 30, 20},
  };

  for (const auto& keys : cases) {
    AVLTree tree;
    for (const int key : keys) {
      ASSERT_TRUE(tree.insert(key));
      expectValidAVL(tree);
    }
    EXPECT_EQ(tree.snapshot().rootKey, 20);
    EXPECT_EQ(tree.height(), 2);
    EXPECT_EQ(tree.getMetrics().rotations, keys[1] == 20 ? 1U : 2U);
  }
}

TEST(AVLTreeTest, RejectsDuplicatesAndTracksExplicitSearchesOnly) {
  AVLTree tree;
  ASSERT_TRUE(tree.insert(10));
  ASSERT_TRUE(tree.insert(5));
  EXPECT_FALSE(tree.insert(5));
  EXPECT_TRUE(tree.search(10));
  EXPECT_FALSE(tree.search(8));

  const Metrics metrics = tree.getMetrics();
  EXPECT_EQ(metrics.successfulInsertions, 2U);
  EXPECT_EQ(metrics.duplicateInsertionAttempts, 1U);
  EXPECT_EQ(metrics.successfulSearches, 1U);
  EXPECT_EQ(metrics.unsuccessfulSearches, 1U);
  expectValidAVL(tree);
}

TEST(AVLTreeTest, SupportsAllQueriesAndTraversals) {
  AVLTree tree;
  for (const int key : {20, 10, 30, 5, 15, 25, 35}) {
    ASSERT_TRUE(tree.insert(key));
  }

  EXPECT_EQ(tree.findMin(), 5);
  EXPECT_EQ(tree.findMax(), 35);
  EXPECT_EQ(tree.predecessor(20), 15);
  EXPECT_EQ(tree.successor(20), 25);
  EXPECT_FALSE(tree.predecessor(5).has_value());
  EXPECT_FALSE(tree.successor(35).has_value());
  EXPECT_EQ(tree.rangeQuery(10, 30), (std::vector<int>{10, 15, 20, 25, 30}));
  EXPECT_EQ(tree.inorder(), (std::vector<int>{5, 10, 15, 20, 25, 30, 35}));
  EXPECT_EQ(tree.levelOrder().size(), 7U);
  expectValidAVL(tree);
}

TEST(AVLTreeTest, HandlesLeafOneChildTwoChildAndRootDeletion) {
  AVLTree tree;
  for (const int key : {20, 10, 30, 5, 15, 25, 35, 13}) {
    ASSERT_TRUE(tree.insert(key));
  }
  expectValidAVL(tree);

  EXPECT_TRUE(tree.remove(5));
  expectValidAVL(tree);
  EXPECT_TRUE(tree.remove(15));
  expectValidAVL(tree);
  EXPECT_TRUE(tree.remove(20));
  expectValidAVL(tree);
  EXPECT_FALSE(tree.remove(999));
  expectValidAVL(tree);
  EXPECT_EQ(tree.inorder(), (std::vector<int>{10, 13, 25, 30, 35}));
}

TEST(AVLTreeTest, RebalancesAfterDeletion) {
  AVLTree tree;
  for (const int key : {4, 2, 6, 1, 3, 5, 7}) {
    ASSERT_TRUE(tree.insert(key));
  }
  const std::uint64_t rotationsBeforeDelete = tree.getMetrics().rotations;
  for (const int key : {7, 6, 5}) {
    ASSERT_TRUE(tree.remove(key));
    expectValidAVL(tree);
  }
  EXPECT_GT(tree.getMetrics().rotations, rotationsBeforeDelete);
}

TEST(AVLTreeTest, MetricsResetDoesNotChangeTree) {
  AVLTree tree;
  ASSERT_TRUE(tree.insert(3));
  ASSERT_TRUE(tree.insert(2));
  ASSERT_TRUE(tree.insert(1));
  ASSERT_TRUE(tree.search(2));
  const auto traversal = tree.inorder();

  tree.resetMetrics();
  EXPECT_EQ(tree.getMetrics().keyComparisons, 0U);
  EXPECT_EQ(tree.getMetrics().rotations, 0U);
  EXPECT_EQ(tree.getMetrics().successfulInsertions, 0U);
  EXPECT_EQ(tree.inorder(), traversal);
  expectValidAVL(tree);
}

TEST(AVLTreeTest, RandomizedOperationsMatchSortedReferenceAndStayBalanced) {
  AVLTree tree;
  std::vector<int> reference;
  std::mt19937 generator(0xA71);
  std::uniform_int_distribution<int> keyDistribution(-150, 150);
  std::uniform_int_distribution<int> operationDistribution(0, 2);

  for (int index = 0; index < 2000; ++index) {
    const int key = keyDistribution(generator);
    const int operation = operationDistribution(generator);
    const auto position = std::lower_bound(reference.begin(), reference.end(), key);
    const bool exists = position != reference.end() && *position == key;
    if (operation == 0) {
      EXPECT_EQ(tree.insert(key), !exists);
      if (!exists) {
        reference.insert(position, key);
      }
    } else if (operation == 1) {
      EXPECT_EQ(tree.search(key), exists);
    } else {
      EXPECT_EQ(tree.remove(key), exists);
      if (exists) {
        reference.erase(position);
      }
    }
    EXPECT_EQ(tree.inorder(), reference);
    expectValidAVL(tree);
  }
}

TEST(AVLLargeWorkloadTest, HandlesSortedAndReverseSorted200000Keys) {
  constexpr int count = 200000;
  for (const bool reverse : {false, true}) {
    AVLTree tree;
    for (int index = 0; index < count; ++index) {
      const int key = reverse ? count - index : index;
      ASSERT_TRUE(tree.insert(key));
    }
    EXPECT_LT(tree.height(), 32);
    EXPECT_EQ(tree.findMin(), reverse ? 1 : 0);
    EXPECT_EQ(tree.findMax(), reverse ? count : count - 1);
    EXPECT_EQ(tree.inorder().size(), static_cast<std::size_t>(count));
    expectValidAVL(tree);
  }
}
