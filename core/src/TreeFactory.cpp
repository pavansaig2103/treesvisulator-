#include "TreeFactory.h"

#include "AVLTree.h"
#include "BST.h"
#include "RedBlackTree.h"

#include <stdexcept>

std::unique_ptr<ITree> createTree(TreeAlgorithm algorithm) {
  switch (algorithm) {
    case TreeAlgorithm::BST:
      return std::make_unique<BST>();
    case TreeAlgorithm::AVL:
      return std::make_unique<AVLTree>();
    case TreeAlgorithm::RedBlack:
      return std::make_unique<RedBlackTree>();
    default:
      throw std::invalid_argument("Unknown tree algorithm.");
  }
}

TreeAlgorithm treeAlgorithmFromString(const std::string& name) {
  if (name == "bst") {
    return TreeAlgorithm::BST;
  }
  if (name == "avl") {
    return TreeAlgorithm::AVL;
  }
  if (name == "red-black") {
    return TreeAlgorithm::RedBlack;
  }
  throw std::invalid_argument("Unknown tree algorithm: " + name);
}

std::string toString(TreeAlgorithm algorithm) {
  switch (algorithm) {
    case TreeAlgorithm::BST:
      return "bst";
    case TreeAlgorithm::AVL:
      return "avl";
    case TreeAlgorithm::RedBlack:
      return "red-black";
    default:
      throw std::invalid_argument("Unknown tree algorithm.");
  }
}
