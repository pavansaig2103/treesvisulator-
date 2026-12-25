#include "BST.h"

#include <algorithm>
#include <queue>
#include <utility>

BST::~BST() {
  destroyIteratively();
}

int BST::compareKeys(int lhs, int rhs) noexcept {
  ++metrics_.keyComparisons;
  if (lhs < rhs) {
    return -1;
  }
  if (lhs > rhs) {
    return 1;
  }
  return 0;
}

BST::Node* BST::minimumNode(Node* node) noexcept {
  while (node != nullptr && node->left != nullptr) {
    node = node->left.get();
  }
  return node;
}

BST::Node* BST::maximumNode(Node* node) noexcept {
  while (node != nullptr && node->right != nullptr) {
    node = node->right.get();
  }
  return node;
}

bool BST::insert(int key) {
  if (root_ == nullptr) {
    root_ = std::make_unique<Node>(key);
    minimum_ = root_.get();
    maximum_ = root_.get();
    ++metrics_.successfulInsertions;
    return true;
  }

  const int minComparison = compareKeys(key, minimum_->key);
  if (minComparison == 0) {
    ++metrics_.duplicateInsertionAttempts;
    return false;
  }
  if (minComparison < 0) {
    minimum_->left = std::make_unique<Node>(key);
    minimum_ = minimum_->left.get();
    ++metrics_.successfulInsertions;
    return true;
  }

  if (minimum_ == maximum_) {
    maximum_->right = std::make_unique<Node>(key);
    maximum_ = maximum_->right.get();
    ++metrics_.successfulInsertions;
    return true;
  }

  const int maxComparison = compareKeys(key, maximum_->key);
  if (maxComparison == 0) {
    ++metrics_.duplicateInsertionAttempts;
    return false;
  }
  if (maxComparison > 0) {
    maximum_->right = std::make_unique<Node>(key);
    maximum_ = maximum_->right.get();
    ++metrics_.successfulInsertions;
    return true;
  }

  Link* link = &root_;
  while (*link != nullptr) {
    const int comparison = compareKeys(key, (*link)->key);
    if (comparison == 0) {
      ++metrics_.duplicateInsertionAttempts;
      return false;
    }
    link = comparison < 0 ? &(*link)->left : &(*link)->right;
  }

  *link = std::make_unique<Node>(key);
  ++metrics_.successfulInsertions;
  return true;
}

bool BST::search(int key) {
  Node* current = root_.get();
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

bool BST::remove(int key) {
  Link* link = &root_;
  while (*link != nullptr) {
    const int comparison = compareKeys(key, (*link)->key);
    if (comparison == 0) {
      break;
    }
    link = comparison < 0 ? &(*link)->left : &(*link)->right;
  }

  if (*link == nullptr) {
    ++metrics_.failedDeletions;
    return false;
  }

  Node* removedNode = link->get();
  if ((*link)->left != nullptr && (*link)->right != nullptr) {
    Link* successorLink = &(*link)->right;
    while ((*successorLink)->left != nullptr) {
      successorLink = &(*successorLink)->left;
    }

    removedNode = successorLink->get();
    (*link)->key = removedNode->key;
    Link successor = std::move(*successorLink);
    *successorLink = std::move(successor->right);
  } else {
    Link removed = std::move(*link);
    *link = removed->left != nullptr ? std::move(removed->left) : std::move(removed->right);
  }

  if (minimum_ == removedNode) {
    minimum_ = minimumNode(root_.get());
  }
  if (maximum_ == removedNode) {
    maximum_ = maximumNode(root_.get());
  }

  ++metrics_.successfulDeletions;
  return true;
}

std::optional<int> BST::findMin() const {
  if (minimum_ == nullptr) {
    return std::nullopt;
  }
  return minimum_->key;
}

std::optional<int> BST::findMax() const {
  if (maximum_ == nullptr) {
    return std::nullopt;
  }
  return maximum_->key;
}

std::optional<int> BST::predecessor(int key) {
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

  if (candidate == nullptr) {
    return std::nullopt;
  }
  return candidate->key;
}

std::optional<int> BST::successor(int key) {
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

  if (candidate == nullptr) {
    return std::nullopt;
  }
  return candidate->key;
}

std::vector<int> BST::rangeQuery(int low, int high) {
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

std::vector<int> BST::inorder() const {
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

std::vector<int> BST::levelOrder() const {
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

int BST::height() const {
  if (root_ == nullptr) {
    return 0;
  }

  int maximumDepth = 0;
  std::vector<std::pair<const Node*, int>> stack;
  stack.emplace_back(root_.get(), 1);
  while (!stack.empty()) {
    const auto [node, depth] = stack.back();
    stack.pop_back();
    maximumDepth = std::max(maximumDepth, depth);
    if (node->left != nullptr) {
      stack.emplace_back(node->left.get(), depth + 1);
    }
    if (node->right != nullptr) {
      stack.emplace_back(node->right.get(), depth + 1);
    }
  }
  return maximumDepth;
}

TreeSnapshot BST::snapshot() const {
  TreeSnapshot result;
  result.algorithm = "bst";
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
        std::nullopt,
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

Metrics BST::getMetrics() const noexcept {
  return metrics_;
}

void BST::resetMetrics() noexcept {
  metrics_.reset();
}

void BST::destroyIteratively() noexcept {
  while (root_ != nullptr) {
    if (root_->left != nullptr) {
      Link left = std::move(root_->left);
      root_->left = std::move(left->right);
      left->right = std::move(root_);
      root_ = std::move(left);
    } else {
      Link removed = std::move(root_);
      root_ = std::move(removed->right);
    }
  }
  minimum_ = nullptr;
  maximum_ = nullptr;
}
