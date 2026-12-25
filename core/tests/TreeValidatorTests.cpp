#include "AVLTree.h"
#include "BST.h"
#include "RedBlackTree.h"
#include "TreeValidator.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <optional>
#include <vector>

TEST(TreeValidatorTest, AcceptsAllThreeValidTreeImplementations) {
  BST bst;
  AVLTree avl;
  RedBlackTree redBlack;
  for (const int key : {20, 10, 30, 5, 15, 25, 35}) {
    ASSERT_TRUE(bst.insert(key));
    ASSERT_TRUE(avl.insert(key));
    ASSERT_TRUE(redBlack.insert(key));
  }

  const ValidationResult bstResult = TreeValidator::validate(bst);
  const ValidationResult avlResult = TreeValidator::validate(avl);
  const ValidationResult redBlackResult = TreeValidator::validate(redBlack);
  EXPECT_TRUE(bstResult.valid) << (bstResult.errors.empty() ? "" : bstResult.errors.front());
  EXPECT_TRUE(avlResult.valid) << (avlResult.errors.empty() ? "" : avlResult.errors.front());
  EXPECT_TRUE(redBlackResult.valid) << (redBlackResult.errors.empty() ? "" : redBlackResult.errors.front());
  EXPECT_EQ(bstResult.nodesChecked, 7U);
  EXPECT_EQ(bstResult.height, bst.height());
  EXPECT_EQ(avlResult.height, avl.height());
  EXPECT_EQ(redBlackResult.height, redBlack.height());
}

TEST(TreeValidatorTest, DetectsBSTOrderingAndParentLinkErrors) {
  TreeSnapshot snapshot{
      "bst",
      10,
      {
          {10, std::nullopt, 12, std::nullopt, TreeNodeColor::None, std::nullopt},
          {12, 10, std::nullopt, std::nullopt, TreeNodeColor::None, std::nullopt},
      },
  };
  const ValidationResult result = TreeValidator::validateSnapshot(snapshot);
  EXPECT_FALSE(result.valid);
  EXPECT_TRUE(std::any_of(result.errors.begin(), result.errors.end(), [](const std::string& error) {
    return error.find("ordering violation") != std::string::npos;
  }));

  snapshot.nodes[1].parentKey.reset();
  const ValidationResult parentResult = TreeValidator::validateSnapshot(snapshot);
  EXPECT_TRUE(std::any_of(parentResult.errors.begin(), parentResult.errors.end(), [](const std::string& error) {
    return error.find("Parent link") != std::string::npos ||
           error.find("Child and parent") != std::string::npos;
  }));
}

TEST(TreeValidatorTest, DetectsMissingAndUnreachableNodes) {
  TreeSnapshot snapshot{
      "bst",
      1,
      {
          {1, std::nullopt, 99, std::nullopt, TreeNodeColor::None, std::nullopt},
          {2, std::nullopt, std::nullopt, std::nullopt, TreeNodeColor::None, std::nullopt},
      },
  };
  const ValidationResult result = TreeValidator::validateSnapshot(snapshot);
  EXPECT_FALSE(result.valid);
  EXPECT_TRUE(std::any_of(result.errors.begin(), result.errors.end(), [](const std::string& error) {
    return error.find("missing key") != std::string::npos;
  }));
  EXPECT_TRUE(std::any_of(result.errors.begin(), result.errors.end(), [](const std::string& error) {
    return error.find("Unreachable node") != std::string::npos;
  }));
}

TEST(TreeValidatorTest, DetectsIncorrectAVLStoredHeightAndBalance) {
  TreeSnapshot snapshot{
      "avl",
      3,
      {
          {3, std::nullopt, 2, std::nullopt, TreeNodeColor::None, 3},
          {2, 3, 1, std::nullopt, TreeNodeColor::None, 2},
          {1, 2, std::nullopt, std::nullopt, TreeNodeColor::None, 1},
      },
  };
  const ValidationResult result = TreeValidator::validateSnapshot(snapshot);
  EXPECT_FALSE(result.valid);
  EXPECT_TRUE(std::any_of(result.errors.begin(), result.errors.end(), [](const std::string& error) {
    return error.find("balance factor") != std::string::npos;
  }));

  snapshot.nodes[0].storedHeight = 9;
  const ValidationResult heightResult = TreeValidator::validateSnapshot(snapshot);
  EXPECT_TRUE(std::any_of(heightResult.errors.begin(), heightResult.errors.end(), [](const std::string& error) {
    return error.find("stored height") != std::string::npos;
  }));
}

TEST(TreeValidatorTest, DetectsRedBlackRootColorRedEdgesAndBlackHeight) {
  TreeSnapshot snapshot{
      "red-black",
      2,
      {
          {2, std::nullopt, 1, 3, TreeNodeColor::Red, std::nullopt},
          {1, 2, std::nullopt, std::nullopt, TreeNodeColor::Red, std::nullopt},
          {3, 2, std::nullopt, std::nullopt, TreeNodeColor::Black, std::nullopt},
      },
      TreeNodeColor::Black,
      true,
  };
  const ValidationResult result = TreeValidator::validateSnapshot(snapshot);
  EXPECT_FALSE(result.valid);
  EXPECT_TRUE(std::any_of(result.errors.begin(), result.errors.end(), [](const std::string& error) {
    return error.find("root must be black") != std::string::npos;
  }));
  EXPECT_TRUE(std::any_of(result.errors.begin(), result.errors.end(), [](const std::string& error) {
    return error.find("red child") != std::string::npos;
  }));
  EXPECT_TRUE(std::any_of(result.errors.begin(), result.errors.end(), [](const std::string& error) {
    return error.find("black height") != std::string::npos;
  }));

  snapshot.nilLinksConsistent = false;
  const ValidationResult nilResult = TreeValidator::validateSnapshot(snapshot);
  EXPECT_TRUE(std::any_of(nilResult.errors.begin(), nilResult.errors.end(), [](const std::string& error) {
    return error.find("NIL sentinel links") != std::string::npos;
  }));
}

TEST(TreeValidatorTest, DoesNotChangeOperationMetrics) {
  AVLTree tree;
  ASSERT_TRUE(tree.insert(10));
  ASSERT_TRUE(tree.insert(5));
  ASSERT_TRUE(tree.search(10));
  const Metrics before = tree.getMetrics();

  const ValidationResult result = TreeValidator::validate(tree);
  EXPECT_TRUE(result.valid);
  const Metrics after = tree.getMetrics();
  EXPECT_EQ(after.keyComparisons, before.keyComparisons);
  EXPECT_EQ(after.rotations, before.rotations);
  EXPECT_EQ(after.successfulSearches, before.successfulSearches);
  EXPECT_EQ(after.successfulInsertions, before.successfulInsertions);
}

TEST(TreeValidatorTest, HandlesEmptyAndUnknownAlgorithmSnapshots) {
  TreeSnapshot empty{"bst", std::nullopt, {}};
  EXPECT_TRUE(TreeValidator::validateSnapshot(empty).valid);

  TreeSnapshot unknown{"other", std::nullopt, {}};
  EXPECT_FALSE(TreeValidator::validateSnapshot(unknown).valid);
}
