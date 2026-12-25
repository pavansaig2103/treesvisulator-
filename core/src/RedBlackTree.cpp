#include "RedBlackTree.h"

#include <algorithm>
#include <queue>
#include <utility>

RedBlackTree::RedBlackTree()
    : nil_(std::make_unique<Node>(0, Color::Black)), root_(nil_.get()) {
  nil_->left = nil_.get();
  nil_->right = nil_.get();
  nil_->parent = nil_.get();
}

RedBlackTree::~RedBlackTree() {
  destroySubtree(root_);
}

int RedBlackTree::compareKeys(int lhs, int rhs) noexcept {
  ++metrics_.keyComparisons;
  if (lhs < rhs) {
    return -1;
  }
  if (lhs > rhs) {
    return 1;
  }
  return 0;
}

RedBlackTree::Color RedBlackTree::colorOf(const Node* node) const noexcept {
  return node == nil_.get() ? Color::Black : node->color;
}

void RedBlackTree::setColor(Node* node, Color color) noexcept {
  if (node != nil_.get()) {
    node->color = color;
  }
}

RedBlackTree::Node* RedBlackTree::minimumNode(Node* node) const noexcept {
  while (node != nil_.get() && node->left != nil_.get()) {
    node = node->left;
  }
  return node;
}

RedBlackTree::Node* RedBlackTree::maximumNode(Node* node) const noexcept {
  while (node != nil_.get() && node->right != nil_.get()) {
    node = node->right;
  }
  return node;
}

void RedBlackTree::leftRotate(Node* node) {
  Node* pivot = node->right;
  node->right = pivot->left;
  if (pivot->left != nil_.get()) {
    pivot->left->parent = node;
  }
  pivot->parent = node->parent;
  if (node->parent == nil_.get()) {
    root_ = pivot;
  } else if (node == node->parent->left) {
    node->parent->left = pivot;
  } else {
    node->parent->right = pivot;
  }
  pivot->left = node;
  node->parent = pivot;
  ++metrics_.rotations;
}

void RedBlackTree::rightRotate(Node* node) {
  Node* pivot = node->left;
  node->left = pivot->right;
  if (pivot->right != nil_.get()) {
    pivot->right->parent = node;
  }
  pivot->parent = node->parent;
  if (node->parent == nil_.get()) {
    root_ = pivot;
  } else if (node == node->parent->right) {
    node->parent->right = pivot;
  } else {
    node->parent->left = pivot;
  }
  pivot->right = node;
  node->parent = pivot;
  ++metrics_.rotations;
}

void RedBlackTree::insertFixup(Node* node) {
  while (colorOf(node->parent) == Color::Red) {
    if (node->parent == node->parent->parent->left) {
      Node* uncle = node->parent->parent->right;
      if (colorOf(uncle) == Color::Red) {
        setColor(node->parent, Color::Black);
        setColor(uncle, Color::Black);
        setColor(node->parent->parent, Color::Red);
        node = node->parent->parent;
      } else {
        if (node == node->parent->right) {
          node = node->parent;
          leftRotate(node);
        }
        setColor(node->parent, Color::Black);
        setColor(node->parent->parent, Color::Red);
        rightRotate(node->parent->parent);
      }
    } else {
      Node* uncle = node->parent->parent->left;
      if (colorOf(uncle) == Color::Red) {
        setColor(node->parent, Color::Black);
        setColor(uncle, Color::Black);
        setColor(node->parent->parent, Color::Red);
        node = node->parent->parent;
      } else {
        if (node == node->parent->left) {
          node = node->parent;
          rightRotate(node);
        }
        setColor(node->parent, Color::Black);
        setColor(node->parent->parent, Color::Red);
        leftRotate(node->parent->parent);
      }
    }
  }
  setColor(root_, Color::Black);
}

bool RedBlackTree::insert(int key) {
  Node* parent = nil_.get();
  Node* current = root_;
  int comparison = 0;
  while (current != nil_.get()) {
    parent = current;
    comparison = compareKeys(key, current->key);
    if (comparison == 0) {
      ++metrics_.duplicateInsertionAttempts;
      return false;
    }
    current = comparison < 0 ? current->left : current->right;
  }

  Node* node = new Node(key, Color::Red);
  node->left = nil_.get();
  node->right = nil_.get();
  node->parent = parent;
  if (parent == nil_.get()) {
    root_ = node;
  } else if (comparison < 0) {
    parent->left = node;
  } else {
    parent->right = node;
  }
  ++metrics_.successfulInsertions;
  insertFixup(node);
  return true;
}

RedBlackTree::Node* RedBlackTree::findNode(int key) {
  Node* current = root_;
  while (current != nil_.get()) {
    const int comparison = compareKeys(key, current->key);
    if (comparison == 0) {
      return current;
    }
    current = comparison < 0 ? current->left : current->right;
  }
  return nil_.get();
}

bool RedBlackTree::search(int key) {
  const bool found = findNode(key) != nil_.get();
  if (found) {
    ++metrics_.successfulSearches;
  } else {
    ++metrics_.unsuccessfulSearches;
  }
  return found;
}

void RedBlackTree::transplant(Node* oldNode, Node* newNode) noexcept {
  if (oldNode->parent == nil_.get()) {
    root_ = newNode;
  } else if (oldNode == oldNode->parent->left) {
    oldNode->parent->left = newNode;
  } else {
    oldNode->parent->right = newNode;
  }
  newNode->parent = oldNode->parent;
}

void RedBlackTree::deleteFixup(Node* node) {
  while (node != root_ && colorOf(node) == Color::Black) {
    if (node == node->parent->left) {
      Node* sibling = node->parent->right;
      if (colorOf(sibling) == Color::Red) {
        setColor(sibling, Color::Black);
        setColor(node->parent, Color::Red);
        leftRotate(node->parent);
        sibling = node->parent->right;
      }
      if (colorOf(sibling->left) == Color::Black && colorOf(sibling->right) == Color::Black) {
        setColor(sibling, Color::Red);
        node = node->parent;
      } else {
        if (colorOf(sibling->right) == Color::Black) {
          setColor(sibling->left, Color::Black);
          setColor(sibling, Color::Red);
          rightRotate(sibling);
          sibling = node->parent->right;
        }
        setColor(sibling, colorOf(node->parent));
        setColor(node->parent, Color::Black);
        setColor(sibling->right, Color::Black);
        leftRotate(node->parent);
        node = root_;
      }
    } else {
      Node* sibling = node->parent->left;
      if (colorOf(sibling) == Color::Red) {
        setColor(sibling, Color::Black);
        setColor(node->parent, Color::Red);
        rightRotate(node->parent);
        sibling = node->parent->left;
      }
      if (colorOf(sibling->right) == Color::Black && colorOf(sibling->left) == Color::Black) {
        setColor(sibling, Color::Red);
        node = node->parent;
      } else {
        if (colorOf(sibling->left) == Color::Black) {
          setColor(sibling->right, Color::Black);
          setColor(sibling, Color::Red);
          leftRotate(sibling);
          sibling = node->parent->left;
        }
        setColor(sibling, colorOf(node->parent));
        setColor(node->parent, Color::Black);
        setColor(sibling->left, Color::Black);
        rightRotate(node->parent);
        node = root_;
      }
    }
  }
  setColor(node, Color::Black);
}

bool RedBlackTree::remove(int key) {
  Node* target = findNode(key);
  if (target == nil_.get()) {
    ++metrics_.failedDeletions;
    return false;
  }

  Node* moved = target;
  Color originalColor = moved->color;
  Node* replacement = nil_.get();
  if (target->left == nil_.get()) {
    replacement = target->right;
    transplant(target, target->right);
  } else if (target->right == nil_.get()) {
    replacement = target->left;
    transplant(target, target->left);
  } else {
    moved = minimumNode(target->right);
    originalColor = moved->color;
    replacement = moved->right;
    if (moved->parent == target) {
      replacement->parent = moved;
    } else {
      transplant(moved, moved->right);
      moved->right = target->right;
      moved->right->parent = moved;
    }
    transplant(target, moved);
    moved->left = target->left;
    moved->left->parent = moved;
    moved->color = target->color;
  }

  delete target;
  if (originalColor == Color::Black) {
    deleteFixup(replacement);
  }
  if (root_ != nil_.get()) {
    root_->parent = nil_.get();
  }
  nil_->parent = nil_.get();
  ++metrics_.successfulDeletions;
  return true;
}

std::optional<int> RedBlackTree::findMin() const {
  const Node* node = minimumNode(root_);
  return node == nil_.get() ? std::nullopt : std::optional<int>{node->key};
}

std::optional<int> RedBlackTree::findMax() const {
  const Node* node = maximumNode(root_);
  return node == nil_.get() ? std::nullopt : std::optional<int>{node->key};
}

std::optional<int> RedBlackTree::predecessor(int key) {
  Node* current = root_;
  Node* candidate = nil_.get();
  while (current != nil_.get()) {
    const int comparison = compareKeys(key, current->key);
    if (comparison <= 0) {
      current = current->left;
    } else {
      candidate = current;
      current = current->right;
    }
  }
  return candidate == nil_.get() ? std::nullopt : std::optional<int>{candidate->key};
}

std::optional<int> RedBlackTree::successor(int key) {
  Node* current = root_;
  Node* candidate = nil_.get();
  while (current != nil_.get()) {
    const int comparison = compareKeys(key, current->key);
    if (comparison < 0) {
      candidate = current;
      current = current->left;
    } else {
      current = current->right;
    }
  }
  return candidate == nil_.get() ? std::nullopt : std::optional<int>{candidate->key};
}

std::vector<int> RedBlackTree::rangeQuery(int low, int high) {
  std::vector<int> result;
  if (compareKeys(low, high) > 0) {
    return result;
  }

  std::vector<const Node*> stack;
  const Node* current = root_;
  while (current != nil_.get() || !stack.empty()) {
    while (current != nil_.get()) {
      if (compareKeys(current->key, low) < 0) {
        current = current->right;
      } else {
        stack.push_back(current);
        current = current->left;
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
    current = node->right;
  }
  return result;
}

std::vector<int> RedBlackTree::inorder() const {
  std::vector<int> values;
  std::vector<const Node*> stack;
  const Node* current = root_;
  while (current != nil_.get() || !stack.empty()) {
    while (current != nil_.get()) {
      stack.push_back(current);
      current = current->left;
    }
    current = stack.back();
    stack.pop_back();
    values.push_back(current->key);
    current = current->right;
  }
  return values;
}

std::vector<int> RedBlackTree::levelOrder() const {
  std::vector<int> values;
  if (root_ == nil_.get()) {
    return values;
  }

  std::queue<const Node*> queue;
  queue.push(root_);
  while (!queue.empty()) {
    const Node* node = queue.front();
    queue.pop();
    values.push_back(node->key);
    if (node->left != nil_.get()) {
      queue.push(node->left);
    }
    if (node->right != nil_.get()) {
      queue.push(node->right);
    }
  }
  return values;
}

int RedBlackTree::height() const {
  if (root_ == nil_.get()) {
    return 0;
  }

  int maximumDepth = 0;
  std::vector<std::pair<const Node*, int>> stack;
  stack.emplace_back(root_, 1);
  while (!stack.empty()) {
    const auto [node, depth] = stack.back();
    stack.pop_back();
    maximumDepth = std::max(maximumDepth, depth);
    if (node->left != nil_.get()) {
      stack.emplace_back(node->left, depth + 1);
    }
    if (node->right != nil_.get()) {
      stack.emplace_back(node->right, depth + 1);
    }
  }
  return maximumDepth;
}

TreeSnapshot RedBlackTree::snapshot() const {
  TreeSnapshot result;
  result.algorithm = "red-black";
  result.nilColor = nil_->color == Color::Black ? TreeNodeColor::Black : TreeNodeColor::Red;
  result.nilLinksConsistent =
      nil_->left == nil_.get() && nil_->right == nil_.get() && nil_->parent == nil_.get();
  if (root_ == nil_.get()) {
    return result;
  }

  result.rootKey = root_->key;
  std::vector<const Node*> stack{root_};
  while (!stack.empty()) {
    const Node* node = stack.back();
    stack.pop_back();
    result.nodes.push_back({
        node->key,
        node->parent == nil_.get() ? std::nullopt : std::optional<int>{node->parent->key},
        node->left == nil_.get() ? std::nullopt : std::optional<int>{node->left->key},
        node->right == nil_.get() ? std::nullopt : std::optional<int>{node->right->key},
        node->color == Color::Red ? TreeNodeColor::Red : TreeNodeColor::Black,
        std::nullopt,
    });
    if (node->right != nil_.get()) {
      stack.push_back(node->right);
    }
    if (node->left != nil_.get()) {
      stack.push_back(node->left);
    }
  }
  return result;
}

Metrics RedBlackTree::getMetrics() const noexcept {
  return metrics_;
}

void RedBlackTree::resetMetrics() noexcept {
  metrics_.reset();
}

void RedBlackTree::destroySubtree(Node* node) noexcept {
  if (node == nil_.get()) {
    return;
  }
  destroySubtree(node->left);
  destroySubtree(node->right);
  delete node;
}
