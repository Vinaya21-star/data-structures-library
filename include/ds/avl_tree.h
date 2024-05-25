#pragma once

#include <algorithm>
#include <cstddef>
#include <memory>
#include <utility>

namespace ds {

// Ordered key-value map stored as a binary search tree. Keys need operator<.
template <typename K, typename V>
class AvlTree {
 public:
  // Returns true if the key is new. If it exists, replaces its value and
  // returns false.
  bool insert(const K& key, V value) {
    const bool is_new = insert_below(root_, key, value);
    if (is_new) {
      ++size_;
    }
    return is_new;
  }

  // Returns nullptr when the key is missing. Never inserts.
  const V* find(const K& key) const {
    const Node* node = root_.get();
    while (node != nullptr) {
      if (key < node->key) {
        node = node->left.get();
      } else if (node->key < key) {
        node = node->right.get();
      } else {
        return &node->value;
      }
    }
    return nullptr;
  }

  V* find(const K& key) {
    // Safe: *this is not const here, so the value found is not const either.
    return const_cast<V*>(std::as_const(*this).find(key));
  }

  // Calls visit(key, value) for every entry, smallest key first.
  template <typename Visit>
  void for_each(Visit visit) const {
    visit_in_order(root_.get(), visit);
  }

  std::size_t size() const { return size_; }
  bool empty() const { return size_ == 0; }

  // Number of nodes on the longest path from the root down; 0 when empty.
  int height() const { return height_of(root_); }

 private:
  // Defined in tests/avl_checker.h, so that the checks stay out of the library.
  friend struct AvlTreeInspector;

  struct Node {
    Node(const K& k, V v) : key(k), value(std::move(v)) {}

    K key;
    V value;
    std::unique_ptr<Node> left;
    std::unique_ptr<Node> right;
    int height = 1;  // of the subtree that starts here
  };

  static int height_of(const std::unique_ptr<Node>& node) {
    return node == nullptr ? 0 : node->height;
  }

  static void update_height(Node& node) {
    node.height = 1 + std::max(height_of(node.left), height_of(node.right));
  }

  // Takes the owning pointer by reference, so that a new node can be attached
  // to it directly, whether it is the root or the child of another node.
  static bool insert_below(std::unique_ptr<Node>& node, const K& key,
                           V& value) {
    if (node == nullptr) {
      node = std::make_unique<Node>(key, std::move(value));
      return true;
    }
    bool is_new = false;
    if (key < node->key) {
      is_new = insert_below(node->left, key, value);
    } else if (node->key < key) {
      is_new = insert_below(node->right, key, value);
    } else {
      node->value = std::move(value);
    }
    // Runs on the way back up, so the children are already correct.
    if (is_new) {
      update_height(*node);
    }
    return is_new;
  }

  template <typename Visit>
  static void visit_in_order(const Node* node, Visit& visit) {
    if (node == nullptr) {
      return;
    }
    visit_in_order(node->left.get(), visit);
    visit(node->key, node->value);
    visit_in_order(node->right.get(), visit);
  }

  std::unique_ptr<Node> root_;
  std::size_t size_ = 0;
};

}  // namespace ds
