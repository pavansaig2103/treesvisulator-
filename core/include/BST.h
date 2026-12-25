#pragma once

#include "ITree.h"

#include <memory>
#include <vector>

class BST final : public ITree {
 public:
  BST() = default;
  ~BST() override;

  BST(const BST&) = delete;
  BST& operator=(const BST&) = delete;
  BST(BST&&) = delete;
  BST& operator=(BST&&) = delete;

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
    std::unique_ptr<Node> left;
    std::unique_ptr<Node> right;
  };

  using Link = std::unique_ptr<Node>;

  Link root_;
  Node* minimum_ = nullptr;
  Node* maximum_ = nullptr;
  Metrics metrics_;

  int compareKeys(int lhs, int rhs) noexcept;
  static Node* minimumNode(Node* node) noexcept;
  static Node* maximumNode(Node* node) noexcept;
  void destroyIteratively() noexcept;
};
