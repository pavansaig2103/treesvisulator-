#include "WorkloadGenerator.h"

#include <algorithm>
#include <limits>
#include <numeric>
#include <random>
#include <stdexcept>

std::vector<int> WorkloadGenerator::generate(
    WorkloadType type,
    std::size_t size,
    std::uint32_t seed) {
  if (size > static_cast<std::size_t>(std::numeric_limits<int>::max())) {
    throw std::length_error("Workload size exceeds the supported integer key range.");
  }

  std::vector<int> values;
  values.reserve(size);
  if (type == WorkloadType::DuplicateContaining) {
    const std::size_t uniqueCount = (size + 1) / 2;
    values.resize(uniqueCount);
    std::iota(values.begin(), values.end(), 0);
    for (std::size_t index = uniqueCount; index < size; ++index) {
      values.push_back(static_cast<int>((index - uniqueCount) % uniqueCount));
    }
    std::mt19937 generator(seed);
    std::shuffle(values.begin(), values.end(), generator);
    return values;
  }

  values.resize(size);
  std::iota(values.begin(), values.end(), 0);
  switch (type) {
    case WorkloadType::RandomInsertion: {
      std::mt19937 generator(seed);
      std::shuffle(values.begin(), values.end(), generator);
      break;
    }
    case WorkloadType::SortedInsertion:
      break;
    case WorkloadType::ReverseSortedInsertion:
      std::reverse(values.begin(), values.end());
      break;
    case WorkloadType::DuplicateContaining:
      break;
    default:
      throw std::invalid_argument("Unknown workload type.");
  }
  return values;
}

std::string toString(WorkloadType type) {
  switch (type) {
    case WorkloadType::RandomInsertion:
      return "random";
    case WorkloadType::SortedInsertion:
      return "sorted";
    case WorkloadType::ReverseSortedInsertion:
      return "reverse-sorted";
    case WorkloadType::DuplicateContaining:
      return "duplicates";
    default:
      throw std::invalid_argument("Unknown workload type.");
  }
}

WorkloadType workloadTypeFromString(const std::string& name) {
  if (name == "random") {
    return WorkloadType::RandomInsertion;
  }
  if (name == "sorted") {
    return WorkloadType::SortedInsertion;
  }
  if (name == "reverse-sorted") {
    return WorkloadType::ReverseSortedInsertion;
  }
  if (name == "duplicates") {
    return WorkloadType::DuplicateContaining;
  }
  throw std::invalid_argument("Unknown workload type: " + name);
}
