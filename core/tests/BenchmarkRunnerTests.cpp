#include "BenchmarkRunner.h"

#include <gtest/gtest.h>

#include <stdexcept>
#include <vector>

TEST(BenchmarkRunnerTest, RunsMeasuredOperationsForEachTree) {
  for (const TreeAlgorithm algorithm : {
           TreeAlgorithm::BST,
           TreeAlgorithm::AVL,
           TreeAlgorithm::RedBlack,
       }) {
    const BenchmarkResult result =
        BenchmarkRunner::run(algorithm, WorkloadType::SortedInsertion, 9, 23);

    EXPECT_EQ(result.algorithm, toString(algorithm));
    EXPECT_EQ(result.workload, "sorted");
    EXPECT_EQ(result.datasetSize, 9U);
    EXPECT_EQ(result.uniqueKeyCount, 9U);
    if (algorithm == TreeAlgorithm::BST) {
      EXPECT_EQ(result.finalTreeHeight, 9);
    } else {
      EXPECT_LT(result.finalTreeHeight, 9);
      EXPECT_GT(result.finalTreeHeight, 0);
    }
    EXPECT_EQ(result.metrics.successfulInsertions, 9U);
    EXPECT_EQ(result.metrics.successfulSearches, 9U);
    EXPECT_EQ(result.metrics.unsuccessfulSearches, 9U);
    EXPECT_EQ(result.metrics.successfulDeletions, 9U);
    EXPECT_EQ(result.metrics.failedDeletions, 9U);
    EXPECT_GT(result.totalDurationNanoseconds, 0U);
  }
}

TEST(BenchmarkRunnerTest, ReportsDuplicateAttemptsAndKeepsPostInsertHeight) {
  const BenchmarkResult result =
      BenchmarkRunner::run(TreeAlgorithm::AVL, WorkloadType::DuplicateContaining, 9, 7);

  EXPECT_EQ(result.uniqueKeyCount, 5U);
  EXPECT_EQ(result.metrics.successfulInsertions, 5U);
  EXPECT_EQ(result.metrics.duplicateInsertionAttempts, 4U);
  EXPECT_EQ(result.metrics.successfulSearches, 5U);
  EXPECT_EQ(result.metrics.unsuccessfulSearches, 5U);
  EXPECT_EQ(result.metrics.successfulDeletions, 5U);
  EXPECT_EQ(result.metrics.failedDeletions, 5U);
  EXPECT_GT(result.finalTreeHeight, 0);
}

TEST(BenchmarkRunnerTest, ReportsProgressWithoutCountingCallbackTime) {
  std::vector<std::size_t> completedValues;
  const BenchmarkResult result = BenchmarkRunner::run(
      TreeAlgorithm::BST,
      WorkloadType::RandomInsertion,
      101,
      2,
      4,
      [&completedValues](std::size_t completed, std::size_t total) {
        EXPECT_EQ(total, 101U);
        completedValues.push_back(completed);
      });

  ASSERT_FALSE(completedValues.empty());
  EXPECT_EQ(completedValues.back(), 101U);
  for (std::size_t index = 1; index < completedValues.size(); ++index) {
    EXPECT_GT(completedValues[index], completedValues[index - 1]);
  }
  EXPECT_EQ(result.metrics.successfulSearches, 4U);
}

TEST(BenchmarkRunnerTest, RejectsInvalidAlgorithmAndZeroSampleCount) {
  EXPECT_THROW(
      BenchmarkRunner::run(static_cast<TreeAlgorithm>(99), WorkloadType::RandomInsertion, 3),
      std::invalid_argument);
  EXPECT_THROW(
      BenchmarkRunner::run(TreeAlgorithm::BST, WorkloadType::RandomInsertion, 3, 0, 0),
      std::invalid_argument);
}

TEST(BenchmarkRunnerTest, EmptyWorkloadHasNoOperationsOrHeight) {
  const BenchmarkResult result =
      BenchmarkRunner::run(TreeAlgorithm::RedBlack, WorkloadType::RandomInsertion, 0);

  EXPECT_EQ(result.datasetSize, 0U);
  EXPECT_EQ(result.uniqueKeyCount, 0U);
  EXPECT_EQ(result.finalTreeHeight, 0);
  EXPECT_EQ(result.metrics.successfulInsertions, 0U);
  EXPECT_EQ(result.metrics.successfulSearches, 0U);
  EXPECT_EQ(result.metrics.unsuccessfulSearches, 0U);
  EXPECT_EQ(result.metrics.successfulDeletions, 0U);
  EXPECT_EQ(result.metrics.failedDeletions, 0U);
}
