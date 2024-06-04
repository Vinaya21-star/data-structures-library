#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdlib>
#include <sstream>
#include <string>

#include "ds/avl_tree.h"

namespace ds {

// AvlTree names this struct as a friend, which lets the tests see its nodes.
struct AvlTreeInspector {
  // Walks the whole tree and describes the first broken rule it finds.
  // Returns an empty string when the tree is valid.
  template <typename K, typename V>
  static std::string find_problem(const AvlTree<K, V>& tree) {
    Walk<K> walk;
    check_below(tree.root_.get(), walk);
    if (walk.problem.empty() && walk.node_count != tree.size()) {
      walk.problem = "size() does not match the number of nodes";
    }
    return walk.problem;
  }

  // Lets a test damage a tree, to prove that find_problem notices.
  template <typename K, typename V>
  static auto& root(AvlTree<K, V>& tree) {
    return *tree.root_;
  }

 private:
  template <typename K>
  struct Walk {
    const K* previous_key = nullptr;
    std::size_t node_count = 0;
    std::string problem;
  };

  // Returns the real height, worked out from the shape and not from the stored
  // heights, which may be wrong. Visits in key order, so comparing each key
  // with the previous one is enough to prove the order of the whole tree.
  template <typename Node, typename K>
  static int check_below(const Node* node, Walk<K>& walk) {
    if (node == nullptr) {
      return 0;
    }
    const int left = check_below(node->left.get(), walk);

    if (walk.previous_key != nullptr && !(*walk.previous_key < node->key)) {
      report(walk, "wrong order", node->key);
    }
    walk.previous_key = &node->key;
    ++walk.node_count;

    const int right = check_below(node->right.get(), walk);
    const int height = 1 + std::max(left, right);
    if (node->height != height) {
      report(walk, "wrong stored height", node->key);
    }
    if (std::abs(left - right) > 1) {
      report(walk, "not balanced", node->key);
    }
    return height;
  }

  template <typename K>
  static void report(Walk<K>& walk, const char* what, const K& key) {
    if (walk.problem.empty()) {
      std::ostringstream text;
      text << what << " at key " << key;
      walk.problem = text.str();
    }
  }
};

}  // namespace ds
