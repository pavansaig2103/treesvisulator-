#pragma once

#include "Metrics.h"

#include <optional>
#include <string>
#include <vector>

enum class TreeNodeColor {
  None,
  Red,
  Black,
};

struct TreeNodeSnapshot {
  int key;
  std::optional<int> parentKey;
  std::optional<int> leftKey;
  std::optional<int> rightKey;
  TreeNodeColor color = TreeNodeColor::None;
  std::optional<int> storedHeight;
};

struct TreeSnapshot {
  std::string algorithm;
  std::optional<int> rootKey;
  std::vector<TreeNodeSnapshot> nodes;
  TreeNodeColor nilColor = TreeNodeColor::None;
  bool nilLinksConsistent = false;
};

class ITree {
 public:
  virtual ~ITree() = default;

  // Keys are unique; duplicate insertion returns false.
  virtual bool insert(int key) = 0;
  virtual bool search(int key) = 0;
  virtual bool remove(int key) = 0;

  // An empty tree has no extrema, predecessor, or successor.
  virtual std::optional<int> findMin() const = 0;
  virtual std::optional<int> findMax() const = 0;
  virtual std::optional<int> predecessor(int key) = 0;
  virtual std::optional<int> successor(int key) = 0;
  virtual std::vector<int> rangeQuery(int low, int high) = 0;

  virtual std::vector<int> inorder() const = 0;
  virtual std::vector<int> levelOrder() const = 0;
  virtual int height() const = 0;
  virtual TreeSnapshot snapshot() const = 0;

  virtual Metrics getMetrics() const noexcept = 0;
  virtual void resetMetrics() noexcept = 0;
};
