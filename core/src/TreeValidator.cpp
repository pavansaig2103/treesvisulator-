#include "TreeValidator.h"

#include <algorithm>
#include <cstdlib>
#include <limits>
#include <optional>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace {
struct VisitFrame {
  int key;
  std::size_t depth;
  std::optional<int> parent;
  std::optional<int> lower;
  std::optional<int> upper;
};

void addError(ValidationResult& result, std::string message) {
  result.errors.push_back(std::move(message));
}
}  // namespace

ValidationResult TreeValidator::validate(const ITree& tree) {
  return validateSnapshot(tree.snapshot());
}

ValidationResult TreeValidator::validateSnapshot(const TreeSnapshot& snapshot) {
  ValidationResult result;
  result.algorithm = snapshot.algorithm;

  const bool isBST = snapshot.algorithm == "bst";
  const bool isAVL = snapshot.algorithm == "avl";
  const bool isRedBlack = snapshot.algorithm == "red-black";
  if (!isBST && !isAVL && !isRedBlack) {
    addError(result, "Unknown tree algorithm: " + snapshot.algorithm);
  }

  std::unordered_map<int, const TreeNodeSnapshot*> nodes;
  nodes.reserve(snapshot.nodes.size());
  bool safeToTraverse = true;
  for (const TreeNodeSnapshot& node : snapshot.nodes) {
    if (!nodes.emplace(node.key, &node).second) {
      addError(result, "Duplicate key in tree snapshot: " + std::to_string(node.key));
      safeToTraverse = false;
    }
    if (isRedBlack) {
      if (node.color == TreeNodeColor::None) {
        addError(result, "Red-Black node has no color: " + std::to_string(node.key));
      }
    } else if (node.color != TreeNodeColor::None) {
      addError(result, "Non-Red-Black node unexpectedly has a color: " + std::to_string(node.key));
    }
  }

  if (isRedBlack) {
    if (snapshot.nilColor != TreeNodeColor::Black) {
      addError(result, "Red-Black NIL sentinel must be black.");
    }
    if (!snapshot.nilLinksConsistent) {
      addError(result, "Red-Black NIL sentinel links are inconsistent.");
    }
  }

  if (!snapshot.rootKey.has_value()) {
    if (!snapshot.nodes.empty()) {
      addError(result, "Tree has nodes but no root key.");
    }
    result.valid = result.errors.empty();
    return result;
  }

  const auto root = nodes.find(*snapshot.rootKey);
  if (root == nodes.end()) {
    addError(result, "Root key is missing from the node snapshot.");
    result.valid = false;
    return result;
  }
  if (root->second->parentKey.has_value()) {
    addError(result, "Root node must not have a parent.");
  }
  if (isRedBlack && root->second->color != TreeNodeColor::Black) {
    addError(result, "Red-Black root must be black.");
  }

  std::unordered_set<int> visited;
  visited.reserve(nodes.size());
  std::vector<VisitFrame> stack;
  stack.push_back({*snapshot.rootKey, 1, std::nullopt, std::nullopt, std::nullopt});
  bool acyclic = true;

  while (!stack.empty()) {
    const VisitFrame frame = stack.back();
    stack.pop_back();
    const auto found = nodes.find(frame.key);
    if (found == nodes.end()) {
      addError(result, "Tree link references missing key: " + std::to_string(frame.key));
      safeToTraverse = false;
      continue;
    }
    if (!visited.insert(frame.key).second) {
      addError(result, "Cycle or shared child detected at key: " + std::to_string(frame.key));
      acyclic = false;
      continue;
    }

    const TreeNodeSnapshot& node = *found->second;
    ++result.nodesChecked;
    result.height = std::max(
        result.height,
        static_cast<int>(std::min(frame.depth, static_cast<std::size_t>(std::numeric_limits<int>::max()))));

    if (node.parentKey != frame.parent) {
      addError(result, "Parent link is inconsistent at key: " + std::to_string(node.key));
    }
    if (frame.lower.has_value() && node.key <= *frame.lower) {
      addError(result, "BST lower-bound ordering violation at key: " + std::to_string(node.key));
    }
    if (frame.upper.has_value() && node.key >= *frame.upper) {
      addError(result, "BST upper-bound ordering violation at key: " + std::to_string(node.key));
    }

    const auto visitChild = [&](const std::optional<int>& childKey, bool left) {
      if (!childKey.has_value()) {
        return;
      }
      const auto child = nodes.find(*childKey);
      if (child == nodes.end()) {
        addError(result, "Child link references missing key: " + std::to_string(*childKey));
        safeToTraverse = false;
        return;
      }
      if (child->second->parentKey != node.key) {
        addError(result, "Child and parent links disagree between keys " +
                             std::to_string(node.key) + " and " + std::to_string(*childKey));
      }
      if (isRedBlack && node.color == TreeNodeColor::Red && child->second->color == TreeNodeColor::Red) {
        addError(result, "Red node has a red child at key: " + std::to_string(node.key));
      }
      stack.push_back({
          *childKey,
          frame.depth + 1,
          node.key,
          left ? frame.lower : std::optional<int>{node.key},
          left ? std::optional<int>{node.key} : frame.upper,
      });
    };
    visitChild(node.rightKey, false);
    visitChild(node.leftKey, true);
  }

  if (visited.size() != nodes.size()) {
    for (const auto& [key, node] : nodes) {
      (void)node;
      if (visited.find(key) == visited.end()) {
        addError(result, "Unreachable node in tree snapshot: " + std::to_string(key));
      }
    }
  }

  if (isAVL && safeToTraverse && acyclic && visited.size() == nodes.size()) {
    std::unordered_map<int, int> computedHeights;
    computedHeights.reserve(nodes.size());
    std::vector<std::pair<int, bool>> postorder{{*snapshot.rootKey, false}};
    while (!postorder.empty()) {
      const auto [key, expanded] = postorder.back();
      postorder.pop_back();
      const TreeNodeSnapshot& node = *nodes.at(key);
      if (!expanded) {
        postorder.emplace_back(key, true);
        if (node.rightKey.has_value()) {
          postorder.emplace_back(*node.rightKey, false);
        }
        if (node.leftKey.has_value()) {
          postorder.emplace_back(*node.leftKey, false);
        }
        continue;
      }

      const int leftHeight = node.leftKey.has_value() ? computedHeights.at(*node.leftKey) : 0;
      const int rightHeight = node.rightKey.has_value() ? computedHeights.at(*node.rightKey) : 0;
      const int computedHeight = 1 + std::max(leftHeight, rightHeight);
      computedHeights.emplace(key, computedHeight);
      if (!node.storedHeight.has_value()) {
        addError(result, "AVL node is missing its stored height at key: " + std::to_string(key));
      } else if (*node.storedHeight != computedHeight) {
        addError(result, "AVL stored height is incorrect at key: " + std::to_string(key));
      }
      if (std::abs(leftHeight - rightHeight) > 1) {
        addError(result, "AVL balance factor is outside [-1, 1] at key: " + std::to_string(key));
      }
    }
  }

  if (isRedBlack && safeToTraverse && acyclic && visited.size() == nodes.size()) {
    std::unordered_map<int, int> blackHeights;
    blackHeights.reserve(nodes.size());
    std::vector<std::pair<int, bool>> postorder{{*snapshot.rootKey, false}};
    while (!postorder.empty()) {
      const auto [key, expanded] = postorder.back();
      postorder.pop_back();
      const TreeNodeSnapshot& node = *nodes.at(key);
      if (!expanded) {
        postorder.emplace_back(key, true);
        if (node.rightKey.has_value()) {
          postorder.emplace_back(*node.rightKey, false);
        }
        if (node.leftKey.has_value()) {
          postorder.emplace_back(*node.leftKey, false);
        }
        continue;
      }

      const int leftBlackHeight = node.leftKey.has_value() ? blackHeights.at(*node.leftKey) : 1;
      const int rightBlackHeight = node.rightKey.has_value() ? blackHeights.at(*node.rightKey) : 1;
      if (leftBlackHeight != rightBlackHeight) {
        addError(result, "Red-Black paths have unequal black height at key: " + std::to_string(key));
      }
      blackHeights.emplace(key, std::max(leftBlackHeight, rightBlackHeight) +
                                    (node.color == TreeNodeColor::Black ? 1 : 0));
    }
  }

  result.valid = result.errors.empty();
  return result;
}
