#include "AVLTree.h"

#include <algorithm>
#include <queue>
#include <utility>

int AVLTree::compareKeys(int lhs, int rhs) noexcept {
  ++metrics_.keyComparisons;
  if (lhs < rhs) {
    return -1;
  }
  if (lhs > rhs) {
    return 1;
  }
  return 0;
}

int AVLTree::nodeHeight(const Node* node) noexcept {
  return node == nullptr ? 0 : node->height;
}

int AVLTree::balanceFactor(const Node* node) noexcept {
  return node == nullptr ? 0 : nodeHeight(node->left.get()) - nodeHeight(node->right.get());
}

void AVLTree::updateHeight(Node* node) noexcept {
  if (node != nullptr) {
    node->height = 1 + std::max(nodeHeight(node->left.get()), nodeHeight(node->right.get()));
  }
}

AVLTree::Link AVLTree::rotateLeft(Link root) {
  Link pivot = std::move(root->right);
  root->right = std::move(pivot->left);
  updateHeight(root.get());
  pivot->left = std::move(root);
  updateHeight(pivot.get());
  ++metrics_.rotations;
  return pivot;
}

AVLTree::Link AVLTree::rotateRight(Link root) {
  Link pivot = std::move(root->left);
  root->left = std::move(pivot->right);
  updateHeight(root.get());
  pivot->right = std::move(root);
  updateHeight(pivot.get());
  ++metrics_.rotations;
  return pivot;
}

AVLTree::Link AVLTree::rebalance(Link root) {
  if (root == nullptr) {
    return root;
  }
  updateHeight(root.get());
  const int factor = balanceFactor(root.get());

  if (factor > 1) {
    if (balanceFactor(root->left.get()) < 0) {
      root->left = rotateLeft(std::move(root->left));
    }
    return rotateRight(std::move(root));
  }
  if (factor < -1) {
    if (balanceFactor(root->right.get()) > 0) {
      root->right = rotateRight(std::move(root->right));
    }
    return rotateLeft(std::move(root));
  }
  return root;
}

AVLTree::Link AVLTree::insertNode(Link node, int key, bool& inserted) {
  if (node == nullptr) {
    inserted = true;
    return std::make_unique<Node>(key);
  }

  const int comparison = compareKeys(key, node->key);
  if (comparison == 0) {
    return node;
  }
  if (comparison < 0) {
    node->left = insertNode(std::move(node->left), key, inserted);
  } else {
    node->right = insertNode(std::move(node->right), key, inserted);
  }
  return rebalance(std::move(node));
}

AVLTree::Link AVLTree::extractMinimum(Link node, int& minimumKey) {
  if (node->left == nullptr) {
    minimumKey = node->key;
    return std::move(node->right);
  }
  node->left = extractMinimum(std::move(node->left), minimumKey);
  return rebalance(std::move(node));
}

AVLTree::Link AVLTree::removeNode(Link node, int key, bool& removed) {
  if (node == nullptr) {
    return nullptr;
  }

  const int comparison = compareKeys(key, node->key);
  if (comparison < 0) {
    node->left = removeNode(std::move(node->left), key, removed);
  } else if (comparison > 0) {
    node->right = removeNode(std::move(node->right), key, removed);
  } else {
    removed = true;
    if (node->left == nullptr) {
      return std::move(node->right);
    }
    if (node->right == nullptr) {
      return std::move(node->left);
    }

    int replacementKey = 0;
    node->right = extractMinimum(std::move(node->right), replacementKey);
    node->key = replacementKey;
  }
  return rebalance(std::move(node));
}

AVLTree::Node* AVLTree::minimumNode(Node* node) noexcept {
  while (node != nullptr && node->left != nullptr) {
    node = node->left.get();
  }
  return node;
}

AVLTree::Node* AVLTree::maximumNode(Node* node) noexcept {
  while (node != nullptr && node->right != nullptr) {
    node = node->right.get();
  }
  return node;
}

bool AVLTree::insert(int key) {
  bool inserted = false;
  root_ = insertNode(std::move(root_), key, inserted);
  if (inserted) {
    ++metrics_.successfulInsertions;
  } else {
    ++metrics_.duplicateInsertionAttempts;
  }
  return inserted;
}

bool AVLTree::search(int key) {
  const Node* current = root_.get();
  while (current != nullptr) {
    const int comparison = compareKeys(key, current->key);
    if (comparison == 0) {
      ++metrics_.successfulSearches;
      return true;
    }
    current = comparison < 0 ? current->left.get() : current->right.get();
  }
  ++metrics_.unsuccessfulSearches;
  return false;
}

bool AVLTree::remove(int key) {
  bool removed = false;
  root_ = removeNode(std::move(root_), key, removed);
  if (removed) {
    ++metrics_.successfulDeletions;
  } else {
    ++metrics_.failedDeletions;
  }
  return removed;
}

std::optional<int> AVLTree::findMin() const {
  const Node* node = minimumNode(root_.get());
  return node == nullptr ? std::nullopt : std::optional<int>{node->key};
}

std::optional<int> AVLTree::findMax() const {
  const Node* node = maximumNode(root_.get());
  return node == nullptr ? std::nullopt : std::optional<int>{node->key};
}

std::optional<int> AVLTree::predecessor(int key) {
  Node* current = root_.get();
  Node* candidate = nullptr;
  while (current != nullptr) {
    const int comparison = compareKeys(key, current->key);
    if (comparison <= 0) {
      current = current->left.get();
    } else {
      candidate = current;
      current = current->right.get();
    }
  }
  return candidate == nullptr ? std::nullopt : std::optional<int>{candidate->key};
}

std::optional<int> AVLTree::successor(int key) {
  Node* current = root_.get();
  Node* candidate = nullptr;
  while (current != nullptr) {
    const int comparison = compareKeys(key, current->key);
    if (comparison < 0) {
      candidate = current;
      current = current->left.get();
    } else {
      current = current->right.get();
    }
  }
  return candidate == nullptr ? std::nullopt : std::optional<int>{candidate->key};
}

std::vector<int> AVLTree::rangeQuery(int low, int high) {
  std::vector<int> result;
  if (compareKeys(low, high) > 0) {
    return result;
  }

  std::vector<const Node*> stack;
  const Node* current = root_.get();
  while (current != nullptr || !stack.empty()) {
    while (current != nullptr) {
      if (compareKeys(current->key, low) < 0) {
        current = current->right.get();
      } else {
        stack.push_back(current);
        current = current->left.get();
      }
    }
    if (stack.empty()) {
      break;
    }

    const Node* node = stack.back();
    stack.pop_back();
    if (compareKeys(node->key, high) > 0) {
      continue;
    }
    result.push_back(node->key);
    current = node->right.get();
  }
  return result;
}

std::vector<int> AVLTree::inorder() const {
  std::vector<int> values;
  std::vector<const Node*> stack;
  const Node* current = root_.get();
  while (current != nullptr || !stack.empty()) {
    while (current != nullptr) {
      stack.push_back(current);
      current = current->left.get();
    }
    current = stack.back();
    stack.pop_back();
    values.push_back(current->key);
    current = current->right.get();
  }
  return values;
}

std::vector<int> AVLTree::levelOrder() const {
  std::vector<int> values;
  if (root_ == nullptr) {
    return values;
  }

  std::queue<const Node*> queue;
  queue.push(root_.get());
  while (!queue.empty()) {
    const Node* node = queue.front();
    queue.pop();
    values.push_back(node->key);
    if (node->left != nullptr) {
      queue.push(node->left.get());
    }
    if (node->right != nullptr) {
      queue.push(node->right.get());
    }
  }
  return values;
}

int AVLTree::height() const {
  return nodeHeight(root_.get());
}

TreeSnapshot AVLTree::snapshot() const {
  TreeSnapshot result;
  result.algorithm = "avl";
  if (root_ == nullptr) {
    return result;
  }

  result.rootKey = root_->key;
  std::vector<std::pair<const Node*, std::optional<int>>> stack;
  stack.emplace_back(root_.get(), std::nullopt);
  while (!stack.empty()) {
    const auto [node, parentKey] = stack.back();
    stack.pop_back();
    result.nodes.push_back({
        node->key,
        parentKey,
        node->left != nullptr ? std::optional<int>{node->left->key} : std::nullopt,
        node->right != nullptr ? std::optional<int>{node->right->key} : std::nullopt,
        TreeNodeColor::None,
        node->height,
    });
    if (node->right != nullptr) {
      stack.emplace_back(node->right.get(), node->key);
    }
    if (node->left != nullptr) {
      stack.emplace_back(node->left.get(), node->key);
    }
  }
  return result;
}

Metrics AVLTree::getMetrics() const noexcept {
  return metrics_;
}

void AVLTree::resetMetrics() noexcept {
  metrics_.reset();
}
