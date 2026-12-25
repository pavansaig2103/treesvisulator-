#pragma once

#include "ITree.h"

#include <memory>
#include <string>

enum class TreeAlgorithm {
  BST,
  AVL,
  RedBlack,
};

std::unique_ptr<ITree> createTree(TreeAlgorithm algorithm);
TreeAlgorithm treeAlgorithmFromString(const std::string& name);
std::string toString(TreeAlgorithm algorithm);
