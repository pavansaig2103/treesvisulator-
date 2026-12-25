#include "BenchmarkRunner.h"

#include "ITree.h"

#include <algorithm>
#include <chrono>
#include <limits>
#include <memory>
#include <stdexcept>
#include <vector>

namespace {
using Clock = std::chrono::steady_clock;

std::uint64_t elapsedNanoseconds(Clock::time_point start, Clock::time_point end) {
  return static_cast<std::uint64_t>(
      std::chrono::duration_cast<std::chrono::nanoseconds>(end - start).count());
}

void addMetrics(Metrics& total, const Metrics& part) {
  total.keyComparisons += part.keyComparisons;
  total.rotations += part.rotations;
  total.successfulInsertions += part.successfulInsertions;
  total.duplicateInsertionAttempts += part.duplicateInsertionAttempts;
  total.successfulSearches += part.successfulSearches;
  total.unsuccessfulSearches += part.unsuccessfulSearches;
  total.successfulDeletions += part.successfulDeletions;
  total.failedDeletions += part.failedDeletions;
}

std::vector<int> sampledKeys(const std::vector<int>& sortedKeys, std::size_t sampleCount) {
  const std::size_t count = std::min(sortedKeys.size(), sampleCount);
  std::vector<int> result;
  result.reserve(count);
  for (std::size_t index = 0; index < count; ++index) {
    result.push_back(sortedKeys[index * sortedKeys.size() / count]);
  }
  return result;
}
}  // namespace

BenchmarkResult BenchmarkRunner::run(
    TreeAlgorithm algorithm,
    WorkloadType workload,
    std::size_t datasetSize,
    std::uint32_t seed,
    std::size_t sampleCount,
    ProgressCallback progress) {
  if (sampleCount == 0) {
    throw std::invalid_argument("Benchmark sample count must be greater than zero.");
  }

  const std::vector<int> values = WorkloadGenerator::generate(workload, datasetSize, seed);
  std::vector<int> uniqueKeys = values;
  std::sort(uniqueKeys.begin(), uniqueKeys.end());
  uniqueKeys.erase(std::unique(uniqueKeys.begin(), uniqueKeys.end()), uniqueKeys.end());
  const std::vector<int> keysToSample = sampledKeys(uniqueKeys, sampleCount);

  BenchmarkResult result;
  result.algorithm = toString(algorithm);
  result.workload = toString(workload);
  result.datasetSize = datasetSize;
  result.uniqueKeyCount = uniqueKeys.size();
  result.seed = seed;

  std::unique_ptr<ITree> tree = createTree(algorithm);
  if (!values.empty()) {
    const std::size_t progressInterval = std::max<std::size_t>(values.size() / 100, 1);
    Clock::time_point intervalStart = Clock::now();
    std::uint64_t insertionDuration = 0;
    for (std::size_t index = 0; index < values.size(); ++index) {
      tree->insert(values[index]);
      const std::size_t completed = index + 1;
      if (progress && (completed % progressInterval == 0 || completed == values.size())) {
        const Clock::time_point now = Clock::now();
        insertionDuration += elapsedNanoseconds(intervalStart, now);
        progress(completed, values.size());
        intervalStart = Clock::now();
      }
    }
    result.insertionDurationNanoseconds =
        insertionDuration + elapsedNanoseconds(intervalStart, Clock::now());
  }
  result.finalTreeHeight = tree->height();
  addMetrics(result.metrics, tree->getMetrics());

  tree->resetMetrics();
  Clock::time_point start = Clock::now();
  for (const int key : keysToSample) {
    tree->search(key);
  }
  result.successfulSearchDurationNanoseconds = elapsedNanoseconds(start, Clock::now());
  start = Clock::now();
  for (std::size_t index = 0; index < keysToSample.size(); ++index) {
    tree->search(std::numeric_limits<int>::min() + static_cast<int>(index));
  }
  result.unsuccessfulSearchDurationNanoseconds = elapsedNanoseconds(start, Clock::now());
  addMetrics(result.metrics, tree->getMetrics());

  std::unique_ptr<ITree> deletionTree = createTree(algorithm);
  for (const int value : values) {
    deletionTree->insert(value);
  }
  deletionTree->resetMetrics();
  start = Clock::now();
  for (const int key : keysToSample) {
    deletionTree->remove(key);
  }
  result.successfulDeletionDurationNanoseconds = elapsedNanoseconds(start, Clock::now());
  start = Clock::now();
  for (std::size_t index = 0; index < keysToSample.size(); ++index) {
    deletionTree->remove(std::numeric_limits<int>::min() + static_cast<int>(index));
  }
  result.failedDeletionDurationNanoseconds = elapsedNanoseconds(start, Clock::now());
  addMetrics(result.metrics, deletionTree->getMetrics());

  result.totalDurationNanoseconds =
      result.insertionDurationNanoseconds +
      result.successfulSearchDurationNanoseconds +
      result.unsuccessfulSearchDurationNanoseconds +
      result.successfulDeletionDurationNanoseconds +
      result.failedDeletionDurationNanoseconds;
  return result;
}
