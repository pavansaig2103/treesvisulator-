#pragma once

#include "Metrics.h"
#include "TreeFactory.h"
#include "WorkloadGenerator.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>

struct BenchmarkResult {
  std::string algorithm;
  std::string workload;
  std::size_t datasetSize = 0;
  std::size_t uniqueKeyCount = 0;
  std::uint32_t seed = 0;
  int finalTreeHeight = 0;
  std::uint64_t insertionDurationNanoseconds = 0;
  std::uint64_t successfulSearchDurationNanoseconds = 0;
  std::uint64_t unsuccessfulSearchDurationNanoseconds = 0;
  std::uint64_t successfulDeletionDurationNanoseconds = 0;
  std::uint64_t failedDeletionDurationNanoseconds = 0;
  std::uint64_t totalDurationNanoseconds = 0;
  Metrics metrics;
};

class BenchmarkRunner {
 public:
  using ProgressCallback = std::function<void(std::size_t completed, std::size_t total)>;

  static constexpr std::size_t DefaultSampleCount = 128;

  static BenchmarkResult run(
      TreeAlgorithm algorithm,
      WorkloadType workload,
      std::size_t datasetSize,
      std::uint32_t seed = 0,
      std::size_t sampleCount = DefaultSampleCount,
      ProgressCallback progress = {});
};
