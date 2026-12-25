#pragma once

#include "ITree.h"

#include <memory>
#include <vector>

class RedBlackTree final : public ITree {
 public:
  RedBlackTree();
  ~RedBlackTree() override;

  RedBlackTree(const RedBlackTree&) = delete;
  RedBlackTree& operator=(const RedBlackTree&) = delete;
  RedBlackTree(RedBlackTree&&) = delete;
  RedBlackTree& operator=(RedBlackTree&&) = delete;

  bool insert(int key) override;
  bool search(int key) override;
  bool remove(int key) override;

  std::optional<int> findMin() const override;
  std::optional<int> findMax() const override;
  std::optional<int> predecessor(int key) override;
  std::optional<int> successor(int key) override;
  std::vector<int> rangeQuery(int low, int high) override;

  std::vector<int> inorder() const override;
  std::vector<int> levelOrder() const override;
  int height() const override;
  TreeSnapshot snapshot() const override;

  Metrics getMetrics() const noexcept override;
  void resetMetrics() noexcept override;

 private:
  enum class Color {
    Red,
    Black,
  };

  struct Node {
    Node(int value, Color nodeColor) : key(value), color(nodeColor) {}

    int key;
    Color color;
    Node* left = nullptr;
    Node* right = nullptr;
    Node* parent = nullptr;
  };

  std::unique_ptr<Node> nil_;
  Node* root_ = nullptr;
  Metrics metrics_;

  int compareKeys(int lhs, int rhs) noexcept;
  Color colorOf(const Node* node) const noexcept;
  void setColor(Node* node, Color color) noexcept;
  Node* minimumNode(Node* node) const noexcept;
  Node* maximumNode(Node* node) const noexcept;
  void leftRotate(Node* node);
  void rightRotate(Node* node);
  void insertFixup(Node* node);
  void transplant(Node* oldNode, Node* newNode) noexcept;
  void deleteFixup(Node* node);
  Node* findNode(int key);
  void destroySubtree(Node* node) noexcept;
};
