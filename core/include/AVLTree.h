#pragma once

#include "ITree.h"

#include <memory>
#include <vector>

class AVLTree final : public ITree {
 public:
  AVLTree() = default;
  ~AVLTree() override = default;

  AVLTree(const AVLTree&) = delete;
  AVLTree& operator=(const AVLTree&) = delete;
  AVLTree(AVLTree&&) = delete;
  AVLTree& operator=(AVLTree&&) = delete;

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
  struct Node {
    explicit Node(int value) : key(value) {}

    int key;
    int height = 1;
    std::unique_ptr<Node> left;
    std::unique_ptr<Node> right;
  };

  using Link = std::unique_ptr<Node>;

  Link root_;
  Metrics metrics_;

  int compareKeys(int lhs, int rhs) noexcept;
  static int nodeHeight(const Node* node) noexcept;
  static int balanceFactor(const Node* node) noexcept;
  static void updateHeight(Node* node) noexcept;
  Link rotateLeft(Link root);
  Link rotateRight(Link root);
  Link rebalance(Link root);
  Link insertNode(Link node, int key, bool& inserted);
  Link removeNode(Link node, int key, bool& removed);
  Link extractMinimum(Link node, int& minimumKey);
  static Node* minimumNode(Node* node) noexcept;
  static Node* maximumNode(Node* node) noexcept;
};
