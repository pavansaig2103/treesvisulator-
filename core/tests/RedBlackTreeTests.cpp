#include "RedBlackTree.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <random>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

namespace {
int validateRedBlackSubtree(
    const std::unordered_map<int, const TreeNodeSnapshot*>& nodes,
    const std::optional<int>& key,
    const std::optional<int>& parent,
    const std::optional<int>& lower,
    const std::optional<int>& upper,
    std::unordered_set<int>& visited) {
  if (!key.has_value()) {
    return 1;
  }

  const auto found = nodes.find(*key);
  if (found == nodes.end()) {
    ADD_FAILURE() << "Snapshot references missing key " << *key;
    return 0;
  }
  const TreeNodeSnapshot& node = *found->second;
  EXPECT_EQ(node.parentKey, parent);
  EXPECT_NE(node.color, TreeNodeColor::None);
  if (lower.has_value()) {
    EXPECT_GT(node.key, *lower);
  }
  if (upper.has_value()) {
    EXPECT_LT(node.key, *upper);
  }
  EXPECT_TRUE(visited.insert(node.key).second);

  if (node.color == TreeNodeColor::Red) {
    for (const std::optional<int>& child : {node.leftKey, node.rightKey}) {
      if (child.has_value()) {
        const auto childNode = nodes.find(*child);
        if (childNode == nodes.end()) {
          ADD_FAILURE() << "Snapshot references missing child " << *child;
        } else {
          EXPECT_EQ(childNode->second->color, TreeNodeColor::Black);
        }
      }
    }
  }

  const int leftBlackHeight = validateRedBlackSubtree(nodes, node.leftKey, node.key, lower, node.key, visited);
  const int rightBlackHeight = validateRedBlackSubtree(nodes, node.rightKey, node.key, node.key, upper, visited);
  EXPECT_EQ(leftBlackHeight, rightBlackHeight);
  return leftBlackHeight + (node.color == TreeNodeColor::Black ? 1 : 0);
}

void expectValidRedBlackTree(const RedBlackTree& tree) {
  const TreeSnapshot snapshot = tree.snapshot();
  EXPECT_EQ(snapshot.algorithm, "red-black");
  std::unordered_map<int, const TreeNodeSnapshot*> nodes;
  for (const TreeNodeSnapshot& node : snapshot.nodes) {
    EXPECT_TRUE(nodes.emplace(node.key, &node).second);
  }
  if (snapshot.rootKey.has_value()) {
    const auto root = nodes.find(*snapshot.rootKey);
    ASSERT_NE(root, nodes.end());
    EXPECT_EQ(root->second->color, TreeNodeColor::Black);
    EXPECT_FALSE(root->second->parentKey.has_value());
  }
  std::unordered_set<int> visited;
  validateRedBlackSubtree(nodes, snapshot.rootKey, std::nullopt, std::nullopt, std::nullopt, visited);
  EXPECT_EQ(visited.size(), snapshot.nodes.size());
  EXPECT_EQ(snapshot.nodes.size(), tree.inorder().size());
}
}  // namespace

TEST(RedBlackTreeTest, EmptyAndSingleNode) {
  RedBlackTree tree;
  expectValidRedBlackTree(tree);
  EXPECT_EQ(tree.height(), 0);
  EXPECT_FALSE(tree.findMin().has_value());
  EXPECT_FALSE(tree.findMax().has_value());

  ASSERT_TRUE(tree.insert(42));
  expectValidRedBlackTree(tree);
  EXPECT_EQ(tree.height(), 1);
  EXPECT_EQ(tree.findMin(), 42);
  EXPECT_EQ(tree.findMax(), 42);
}

TEST(RedBlackTreeTest, HandlesInsertionRecoloringAndAllRotationShapes) {
  const std::vector<std::vector<int>> cases = {
      {30, 20, 10},
      {10, 20, 30},
      {30, 10, 20},
      {10, 30, 20},
      {10, 5, 15, 1},
  };
  const std::vector<std::uint64_t> expectedRotations = {1, 1, 2, 2, 0};

  for (std::size_t index = 0; index < cases.size(); ++index) {
    RedBlackTree tree;
    for (const int key : cases[index]) {
      ASSERT_TRUE(tree.insert(key));
      expectValidRedBlackTree(tree);
    }
    EXPECT_EQ(tree.getMetrics().rotations, expectedRotations[index]);
  }
}

TEST(RedBlackTreeTest, RejectsDuplicatesAndTracksSearchCounters) {
  RedBlackTree tree;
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
  expectValidRedBlackTree(tree);
}

TEST(RedBlackTreeTest, SupportsAllQueriesAndTraversals) {
  RedBlackTree tree;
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
  expectValidRedBlackTree(tree);
}

TEST(RedBlackTreeTest, DeletesLeafOneChildTwoChildrenAndRoot) {
  RedBlackTree tree;
  for (const int key : {20, 10, 30, 5, 15, 25, 35, 13}) {
    ASSERT_TRUE(tree.insert(key));
  }
  expectValidRedBlackTree(tree);

  for (const int key : {5, 15, 20, 13, 10, 25, 30, 35}) {
    ASSERT_TRUE(tree.remove(key)) << "key " << key;
    expectValidRedBlackTree(tree);
  }
  EXPECT_EQ(tree.height(), 0);
  EXPECT_FALSE(tree.remove(999));
  EXPECT_EQ(tree.getMetrics().failedDeletions, 1U);
}

TEST(RedBlackTreeTest, RepeatedlyDeletesInDifferentOrders) {
  for (const bool reverse : {false, true}) {
    RedBlackTree tree;
    for (int key = 0; key < 500; ++key) {
      ASSERT_TRUE(tree.insert(key));
      expectValidRedBlackTree(tree);
    }
    for (int index = 0; index < 500; ++index) {
      const int key = reverse ? 499 - index : index;
      ASSERT_TRUE(tree.remove(key));
      expectValidRedBlackTree(tree);
    }
  }
}

TEST(RedBlackTreeTest, MetricsResetLeavesTreeUntouched) {
  RedBlackTree tree;
  ASSERT_TRUE(tree.insert(3));
  ASSERT_TRUE(tree.insert(2));
  ASSERT_TRUE(tree.insert(1));
  const auto values = tree.inorder();

  tree.resetMetrics();
  EXPECT_EQ(tree.getMetrics().keyComparisons, 0U);
  EXPECT_EQ(tree.getMetrics().rotations, 0U);
  EXPECT_EQ(tree.getMetrics().successfulInsertions, 0U);
  EXPECT_EQ(tree.inorder(), values);
  expectValidRedBlackTree(tree);
}

TEST(RedBlackRandomizedTest, MatchesSortedReferenceAndValidatesEveryOperation) {
  RedBlackTree tree;
  std::vector<int> reference;
  std::mt19937 generator(0xB1AC);
  std::uniform_int_distribution<int> keyDistribution(-200, 200);
  std::uniform_int_distribution<int> operationDistribution(0, 2);

  for (int index = 0; index < 2500; ++index) {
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
    expectValidRedBlackTree(tree);
  }
}

TEST(RedBlackLargeWorkloadTest, HandlesSortedAndReverseSorted200000Keys) {
  constexpr int count = 200000;
  for (const bool reverse : {false, true}) {
    RedBlackTree tree;
    for (int index = 0; index < count; ++index) {
      const int key = reverse ? count - index : index;
      ASSERT_TRUE(tree.insert(key));
    }
    EXPECT_LT(tree.height(), 40);
    EXPECT_EQ(tree.findMin(), reverse ? 1 : 0);
    EXPECT_EQ(tree.findMax(), reverse ? count : count - 1);
    EXPECT_EQ(tree.inorder().size(), static_cast<std::size_t>(count));
    expectValidRedBlackTree(tree);
  }
}
