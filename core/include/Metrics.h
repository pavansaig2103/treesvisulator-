#pragma once

#include <cstdint>

struct Metrics {
  // One invocation of the tree's tri-state key comparison helper.
  std::uint64_t keyComparisons = 0;
  std::uint64_t rotations = 0;
  std::uint64_t successfulInsertions = 0;
  std::uint64_t duplicateInsertionAttempts = 0;
  // These counters are updated only by explicit search() calls.
  std::uint64_t successfulSearches = 0;
  std::uint64_t unsuccessfulSearches = 0;
  std::uint64_t successfulDeletions = 0;
  std::uint64_t failedDeletions = 0;

  void reset() noexcept {
    keyComparisons = 0;
    rotations = 0;
    successfulInsertions = 0;
    duplicateInsertionAttempts = 0;
    successfulSearches = 0;
    unsuccessfulSearches = 0;
    successfulDeletions = 0;
    failedDeletions = 0;
  }
};
