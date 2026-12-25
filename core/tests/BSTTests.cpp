#include "BST.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <iterator>
#include <random>
#include <utility>
#include <vector>

TEST(BSTEmptyTest, HasNoValuesAndZeroHeight) {
  BST tree;

  EXPECT_EQ(tree.height(), 0);
  EXPECT_FALSE(tree.findMin().has_value());
  EXPECT_FALSE(tree.findMax().has_value());
  EXPECT_FALSE(tree.search(1));
  EXPECT_FALSE(tree.remove(1));
  EXPECT_TRUE(tree.inorder().empty());
  EXPECT_TRUE(tree.levelOrder().empty());
  EXPECT_TRUE(tree.rangeQuery(0, 10).empty());
  EXPECT_FALSE(tree.predecessor(1).has_value());
  EXPECT_FALSE(tree.successor(1).has_value());

  const Metrics metrics = tree.getMetrics();
  EXPECT_EQ(metrics.successfulSearches, 0U);
  EXPECT_EQ(metrics.unsuccessfulSearches, 1U);
  EXPECT_EQ(metrics.failedDeletions, 1U);
}

TEST(BSTInsertTest, InsertsSingleNode) {
  BST tree;

  EXPECT_TRUE(tree.insert(42));
  EXPECT_EQ(tree.height(), 1);
  EXPECT_EQ(tree.findMin(), 42);
  EXPECT_EQ(tree.findMax(), 42);
  EXPECT_EQ(tree.inorder(), (std::vector<int>{42}));
  EXPECT_EQ(tree.levelOrder(), (std::vector<int>{42}));
  EXPECT_EQ(tree.getMetrics().successfulInsertions, 1U);
}

TEST(BSTInsertTest, InsertsMultipleNodesAndTraversesInExpectedOrder) {
  BST tree;
  for (const int key : {8, 3, 10, 1, 6, 14, 4, 7, 13}) {
    ASSERT_TRUE(tree.insert(key));
  }

  EXPECT_EQ(tree.inorder(), (std::vector<int>{1, 3, 4, 6, 7, 8, 10, 13, 14}));
  EXPECT_EQ(tree.levelOrder(), (std::vector<int>{8, 3, 10, 1, 6, 14, 4, 7, 13}));
  EXPECT_EQ(tree.height(), 4);
}

TEST(BSTInsertTest, RejectsDuplicatesAndCountsAttempts) {
  BST tree;
  ASSERT_TRUE(tree.insert(10));
  ASSERT_TRUE(tree.insert(5));
  ASSERT_TRUE(tree.insert(15));

  EXPECT_FALSE(tree.insert(10));
  EXPECT_FALSE(tree.insert(5));
  EXPECT_FALSE(tree.insert(15));
  EXPECT_EQ(tree.inorder(), (std::vector<int>{5, 10, 15}));

  const Metrics metrics = tree.getMetrics();
  EXPECT_EQ(metrics.successfulInsertions, 3U);
  EXPECT_EQ(metrics.duplicateInsertionAttempts, 3U);
}

TEST(BSTSearchTest, CountsSuccessfulAndUnsuccessfulSearches) {
  BST tree;
  ASSERT_TRUE(tree.insert(10));
  ASSERT_TRUE(tree.insert(5));
  ASSERT_TRUE(tree.insert(15));

  EXPECT_TRUE(tree.search(5));
  EXPECT_TRUE(tree.search(10));
  EXPECT_FALSE(tree.search(12));

  const Metrics metrics = tree.getMetrics();
  EXPECT_EQ(metrics.successfulSearches, 2U);
  EXPECT_EQ(metrics.unsuccessfulSearches, 1U);
}

TEST(BSTRemoveTest, DeletesLeafNode) {
  BST tree;
  for (const int key : {8, 3, 10, 1}) {
    ASSERT_TRUE(tree.insert(key));
  }

  EXPECT_TRUE(tree.remove(1));
  EXPECT_FALSE(tree.search(1));
  EXPECT_EQ(tree.inorder(), (std::vector<int>{3, 8, 10}));
  EXPECT_EQ(tree.getMetrics().successfulDeletions, 1U);
}

TEST(BSTRemoveTest, DeletesNodeWithOneChild) {
  BST tree;
  for (const int key : {8, 3, 10, 6}) {
    ASSERT_TRUE(tree.insert(key));
  }

  EXPECT_TRUE(tree.remove(3));
  EXPECT_EQ(tree.inorder(), (std::vector<int>{6, 8, 10}));
  EXPECT_EQ(tree.levelOrder(), (std::vector<int>{8, 6, 10}));
}

TEST(BSTRemoveTest, DeletesNodeWithTwoChildren) {
  BST tree;
  for (const int key : {8, 3, 10, 1, 6, 14, 4, 7, 13}) {
    ASSERT_TRUE(tree.insert(key));
  }

  EXPECT_TRUE(tree.remove(3));
  EXPECT_EQ(tree.inorder(), (std::vector<int>{1, 4, 6, 7, 8, 10, 13, 14}));
  EXPECT_EQ(tree.findMin(), 1);
  EXPECT_EQ(tree.findMax(), 14);
}

TEST(BSTRemoveTest, ReplacesTwoChildNodeWhenSuccessorHasRightChild) {
  BST tree;
  for (const int key : {30, 10, 40, 5, 20, 15, 17}) {
    ASSERT_TRUE(tree.insert(key));
  }

  EXPECT_TRUE(tree.remove(10));
  EXPECT_EQ(tree.inorder(), (std::vector<int>{5, 15, 17, 20, 30, 40}));
  EXPECT_EQ(tree.levelOrder(), (std::vector<int>{30, 15, 40, 5, 20, 17}));
}

TEST(BSTRemoveTest, DeletesRootForEachChildConfiguration) {
  {
    BST tree;
    ASSERT_TRUE(tree.insert(8));
    EXPECT_TRUE(tree.remove(8));
    EXPECT_EQ(tree.height(), 0);
    EXPECT_FALSE(tree.findMin().has_value());
    EXPECT_FALSE(tree.findMax().has_value());
  }
  {
    BST tree;
    ASSERT_TRUE(tree.insert(8));
    ASSERT_TRUE(tree.insert(10));
    EXPECT_TRUE(tree.remove(8));
    EXPECT_EQ(tree.inorder(), (std::vector<int>{10}));
  }
  {
    BST tree;
    ASSERT_TRUE(tree.insert(8));
    ASSERT_TRUE(tree.insert(3));
    EXPECT_TRUE(tree.remove(8));
    EXPECT_EQ(tree.inorder(), (std::vector<int>{3}));
  }
  {
    BST tree;
    for (const int key : {8, 3, 10, 1, 6}) {
      ASSERT_TRUE(tree.insert(key));
    }
    EXPECT_TRUE(tree.remove(8));
    EXPECT_EQ(tree.inorder(), (std::vector<int>{1, 3, 6, 10}));
  }
}

TEST(BSTRemoveTest, FailedDeletionDoesNotChangeTree) {
  BST tree;
  ASSERT_TRUE(tree.insert(8));

  EXPECT_FALSE(tree.remove(4));
  EXPECT_EQ(tree.inorder(), (std::vector<int>{8}));
  EXPECT_EQ(tree.getMetrics().failedDeletions, 1U);
}

TEST(BSTExtremaTest, FindsMinimumAndMaximumAfterUpdates) {
  BST tree;
  EXPECT_FALSE(tree.findMin().has_value());
  EXPECT_FALSE(tree.findMax().has_value());

  for (const int key : {8, 3, 10, 1, 14}) {
    ASSERT_TRUE(tree.insert(key));
  }
  EXPECT_EQ(tree.findMin(), 1);
  EXPECT_EQ(tree.findMax(), 14);

  EXPECT_TRUE(tree.remove(1));
  EXPECT_TRUE(tree.remove(14));
  EXPECT_EQ(tree.findMin(), 3);
  EXPECT_EQ(tree.findMax(), 10);

  EXPECT_TRUE(tree.remove(8));
  EXPECT_EQ(tree.findMin(), 3);
  EXPECT_EQ(tree.findMax(), 10);
}

TEST(BSTNeighborTest, ReturnsStrictPredecessorAndSuccessor) {
  BST tree;
  for (const int key : {20, 10, 30, 5, 15, 25, 35}) {
    ASSERT_TRUE(tree.insert(key));
  }

  EXPECT_EQ(tree.predecessor(20), 15);
  EXPECT_EQ(tree.successor(20), 25);
  EXPECT_EQ(tree.predecessor(21), 20);
  EXPECT_EQ(tree.successor(19), 20);
  EXPECT_FALSE(tree.predecessor(5).has_value());
  EXPECT_FALSE(tree.successor(35).has_value());
  EXPECT_EQ(tree.predecessor(17), 15);
  EXPECT_EQ(tree.successor(17), 20);
}

TEST(BSTRangeTest, ReturnsInclusiveSortedRangeAndHandlesInvalidBounds) {
  BST tree;
  for (const int key : {20, 10, 30, 5, 15, 25, 35}) {
    ASSERT_TRUE(tree.insert(key));
  }

  EXPECT_EQ(tree.rangeQuery(10, 30), (std::vector<int>{10, 15, 20, 25, 30}));
  EXPECT_EQ(tree.rangeQuery(16, 24), (std::vector<int>{20}));
  EXPECT_TRUE(tree.rangeQuery(40, 50).empty());
  EXPECT_TRUE(tree.rangeQuery(30, 10).empty());
}

TEST(BSTRangeTest, MatchesSortedReferenceForDeterministicRandomRanges) {
  BST tree;
  std::vector<int> reference;
  std::mt19937 generator(0xB57);
  std::uniform_int_distribution<int> keyDistribution(-200, 200);
  for (int index = 0; index < 300; ++index) {
    const int key = keyDistribution(generator);
    if (tree.insert(key)) {
      reference.insert(std::lower_bound(reference.begin(), reference.end(), key), key);
    }
  }

  for (int query = 0; query < 100; ++query) {
    int low = keyDistribution(generator);
    int high = keyDistribution(generator);
    if (low > high) {
      std::swap(low, high);
    }
    std::vector<int> expected;
    std::copy_if(reference.begin(), reference.end(), std::back_inserter(expected),
                 [low, high](int key) { return key >= low && key <= high; });
    EXPECT_EQ(tree.rangeQuery(low, high), expected);
  }
}

TEST(BSTTraversalTest, ReturnsInorderAndLevelOrder) {
  BST tree;
  for (const int key : {4, 2, 6, 1, 3, 5, 7}) {
    ASSERT_TRUE(tree.insert(key));
  }

  EXPECT_EQ(tree.inorder(), (std::vector<int>{1, 2, 3, 4, 5, 6, 7}));
  EXPECT_EQ(tree.levelOrder(), (std::vector<int>{4, 2, 6, 1, 3, 5, 7}));
}

TEST(BSTHeightTest, UsesZeroForEmptyAndOneForLeaf) {
  BST tree;
  EXPECT_EQ(tree.height(), 0);
  ASSERT_TRUE(tree.insert(4));
  EXPECT_EQ(tree.height(), 1);
  ASSERT_TRUE(tree.insert(2));
  ASSERT_TRUE(tree.insert(6));
  EXPECT_EQ(tree.height(), 2);
  ASSERT_TRUE(tree.insert(1));
  EXPECT_EQ(tree.height(), 3);
}

TEST(BSTMetricsTest, CountsComparisonHelperCallsAndResetsCounters) {
  BST tree;
  ASSERT_TRUE(tree.insert(10));
  EXPECT_EQ(tree.getMetrics().keyComparisons, 0U);

  ASSERT_TRUE(tree.insert(5));
  EXPECT_EQ(tree.getMetrics().keyComparisons, 1U);
  EXPECT_TRUE(tree.search(5));
  EXPECT_FALSE(tree.search(99));
  EXPECT_FALSE(tree.remove(99));

  const Metrics beforeReset = tree.getMetrics();
  EXPECT_EQ(beforeReset.successfulInsertions, 2U);
  EXPECT_EQ(beforeReset.successfulSearches, 1U);
  EXPECT_EQ(beforeReset.unsuccessfulSearches, 1U);
  EXPECT_EQ(beforeReset.failedDeletions, 1U);
  EXPECT_EQ(beforeReset.rotations, 0U);
  EXPECT_EQ(beforeReset.keyComparisons, 5U);

  tree.resetMetrics();
  const Metrics afterReset = tree.getMetrics();
  EXPECT_EQ(afterReset.keyComparisons, 0U);
  EXPECT_EQ(afterReset.rotations, 0U);
  EXPECT_EQ(afterReset.successfulInsertions, 0U);
  EXPECT_EQ(afterReset.duplicateInsertionAttempts, 0U);
  EXPECT_EQ(afterReset.successfulSearches, 0U);
  EXPECT_EQ(afterReset.unsuccessfulSearches, 0U);
  EXPECT_EQ(afterReset.successfulDeletions, 0U);
  EXPECT_EQ(afterReset.failedDeletions, 0U);
  EXPECT_EQ(tree.inorder(), (std::vector<int>{5, 10}));
}

TEST(BSTMetricsTest, InternalInsertAndDeleteSearchesDoNotAffectSearchCounters) {
  BST tree;
  ASSERT_TRUE(tree.insert(10));
  ASSERT_TRUE(tree.insert(5));
  ASSERT_FALSE(tree.insert(5));
  ASSERT_TRUE(tree.remove(10));
  ASSERT_FALSE(tree.remove(100));

  const Metrics metrics = tree.getMetrics();
  EXPECT_EQ(metrics.successfulSearches, 0U);
  EXPECT_EQ(metrics.unsuccessfulSearches, 0U);
  EXPECT_EQ(metrics.successfulInsertions, 2U);
  EXPECT_EQ(metrics.duplicateInsertionAttempts, 1U);
  EXPECT_EQ(metrics.successfulDeletions, 1U);
  EXPECT_EQ(metrics.failedDeletions, 1U);
}

TEST(BSTShapeTest, HandlesSortedInsertionWithoutRecursiveOperations) {
  constexpr int count = 2048;
  BST tree;
  for (int key = 0; key < count; ++key) {
    ASSERT_TRUE(tree.insert(key));
  }

  EXPECT_EQ(tree.height(), count);
  EXPECT_EQ(tree.inorder().front(), 0);
  EXPECT_EQ(tree.inorder().back(), count - 1);
}

TEST(BSTShapeTest, HandlesReverseSortedInsertion) {
  constexpr int count = 2048;
  BST tree;
  for (int key = count - 1; key >= 0; --key) {
    ASSERT_TRUE(tree.insert(key));
  }

  EXPECT_EQ(tree.height(), count);
  EXPECT_EQ(tree.inorder().front(), 0);
  EXPECT_EQ(tree.inorder().back(), count - 1);
}

TEST(BSTRandomizedTest, MatchesSortedReferenceVector) {
  BST tree;
  std::vector<int> reference;
  std::mt19937 generator(0x5EED);
  std::uniform_int_distribution<int> keyDistribution(-100, 100);
  std::uniform_int_distribution<int> operationDistribution(0, 2);

  for (int operationIndex = 0; operationIndex < 2500; ++operationIndex) {
    const int key = keyDistribution(generator);
    const int operation = operationDistribution(generator);
    const auto position = std::lower_bound(reference.begin(), reference.end(), key);
    const bool exists = position != reference.end() && *position == key;

    if (operation == 0) {
      const bool inserted = tree.insert(key);
      EXPECT_EQ(inserted, !exists);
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
    EXPECT_EQ(tree.findMin(), reference.empty() ? std::optional<int>{} : std::optional<int>{reference.front()});
    EXPECT_EQ(tree.findMax(), reference.empty() ? std::optional<int>{} : std::optional<int>{reference.back()});
  }
}

TEST(BSTLargeWorkloadTest, SortedInsertion200000) {
  constexpr int count = 200000;
  BST tree;
  for (int key = 0; key < count; ++key) {
    ASSERT_TRUE(tree.insert(key));
  }

  EXPECT_EQ(tree.height(), count);
  EXPECT_EQ(tree.findMin(), 0);
  EXPECT_EQ(tree.findMax(), count - 1);
  const std::vector<int> values = tree.inorder();
  ASSERT_EQ(values.size(), static_cast<std::size_t>(count));
  EXPECT_EQ(values.front(), 0);
  EXPECT_EQ(values.back(), count - 1);
  EXPECT_EQ(tree.getMetrics().successfulInsertions, static_cast<std::uint64_t>(count));
}
