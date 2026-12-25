#include "WorkloadGenerator.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <limits>
#include <numeric>
#include <stdexcept>
#include <vector>

TEST(WorkloadGeneratorTest, ProducesSortedAndReverseSortedValues) {
  EXPECT_EQ(WorkloadGenerator::generate(WorkloadType::SortedInsertion, 5),
            (std::vector<int>{0, 1, 2, 3, 4}));
  EXPECT_EQ(WorkloadGenerator::generate(WorkloadType::ReverseSortedInsertion, 5),
            (std::vector<int>{4, 3, 2, 1, 0}));
}

TEST(WorkloadGeneratorTest, RandomWorkloadIsReproducibleAndContainsEveryKeyOnce) {
  const std::vector<int> first = WorkloadGenerator::generate(WorkloadType::RandomInsertion, 128, 42);
  const std::vector<int> second = WorkloadGenerator::generate(WorkloadType::RandomInsertion, 128, 42);
  std::vector<int> sorted = first;
  std::sort(sorted.begin(), sorted.end());

  EXPECT_EQ(first, second);
  std::vector<int> expected(128);
  std::iota(expected.begin(), expected.end(), 0);
  EXPECT_EQ(sorted, expected);
}

TEST(WorkloadGeneratorTest, DuplicateWorkloadHasRequestedAttemptsAndRepeatedKeys) {
  const std::vector<int> workload = WorkloadGenerator::generate(WorkloadType::DuplicateContaining, 9, 17);
  std::vector<int> sorted = workload;
  std::sort(sorted.begin(), sorted.end());

  EXPECT_EQ(workload.size(), 9U);
  EXPECT_EQ(sorted, (std::vector<int>{0, 0, 1, 1, 2, 2, 3, 3, 4}));
  EXPECT_EQ(workload, WorkloadGenerator::generate(WorkloadType::DuplicateContaining, 9, 17));
}

TEST(WorkloadGeneratorTest, HandlesEmptyAndSingleItemDuplicateWorkloads) {
  EXPECT_TRUE(WorkloadGenerator::generate(WorkloadType::RandomInsertion, 0).empty());
  EXPECT_TRUE(WorkloadGenerator::generate(WorkloadType::DuplicateContaining, 0).empty());
  EXPECT_EQ(WorkloadGenerator::generate(WorkloadType::DuplicateContaining, 1),
            (std::vector<int>{0}));
}

TEST(WorkloadGeneratorTest, RejectsUnknownWorkloadType) {
  EXPECT_THROW(WorkloadGenerator::generate(static_cast<WorkloadType>(99), 3), std::invalid_argument);
}

TEST(WorkloadGeneratorTest, RejectsKeysOutsideIntegerRange) {
  const std::size_t unsupportedSize =
      static_cast<std::size_t>(std::numeric_limits<int>::max()) + 1;
  EXPECT_THROW(
      WorkloadGenerator::generate(WorkloadType::SortedInsertion, unsupportedSize),
      std::length_error);
}

TEST(WorkloadGeneratorTest, GeneratesFullLargeUniqueWorkload) {
  std::vector<int> values = WorkloadGenerator::generate(WorkloadType::RandomInsertion, 200000, 37);
  ASSERT_EQ(values.size(), 200000U);
  std::sort(values.begin(), values.end());
  EXPECT_EQ(values.front(), 0);
  EXPECT_EQ(values.back(), 199999);
  EXPECT_TRUE(std::adjacent_find(values.begin(), values.end()) == values.end());
}
