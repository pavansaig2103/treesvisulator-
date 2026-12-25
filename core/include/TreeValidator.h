#pragma once

#include "ITree.h"

#include <cstddef>
#include <string>
#include <vector>

struct ValidationResult {
  bool valid = false;
  std::string algorithm;
  std::vector<std::string> errors;
  std::size_t nodesChecked = 0;
  int height = 0;
};

class TreeValidator {
 public:
  static ValidationResult validate(const ITree& tree);
  static ValidationResult validateSnapshot(const TreeSnapshot& snapshot);
};
