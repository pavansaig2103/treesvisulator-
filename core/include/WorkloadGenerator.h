#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

enum class WorkloadType {
  RandomInsertion,
  SortedInsertion,
  ReverseSortedInsertion,
  DuplicateContaining,
};

class WorkloadGenerator {
 public:
  static std::vector<int> generate(
      WorkloadType type,
      std::size_t size,
      std::uint32_t seed = 0);
};

std::string toString(WorkloadType type);
WorkloadType workloadTypeFromString(const std::string& name);
