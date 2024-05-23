#pragma once

#include <cstddef>
#include <functional>
#include <stdexcept>
#include <utility>
#include <vector>

namespace ds {

// A priority queue: top() is the largest item. Pass std::greater<T> as Compare
// to get the smallest item instead.
//
// top() and pop() throw std::out_of_range when the heap is empty.
template <typename T, typename Compare = std::less<T>>
class BinaryHeap {
 public:
  BinaryHeap() = default;

  // O(n). Sifting down from the last parent to the root is cheaper than n
  // pushes because most nodes are near the bottom and can only move a little.
  explicit BinaryHeap(std::vector<T> items) : items_(std::move(items)) {
    for (std::size_t i = items_.size() / 2; i > 0; --i) {
      sift_down(i - 1);
    }
  }

  // O(log n).
  void push(T value) {
    items_.push_back(std::move(value));
    sift_up(items_.size() - 1);
  }

  // O(1). The reference is valid until the next push or pop.
  const T& top() const {
    throw_if_empty();
    return items_.front();
  }

  // O(log n). Removes the top item and returns it.
  T pop() {
    throw_if_empty();
    std::swap(items_.front(), items_.back());
    T result = std::move(items_.back());
    items_.pop_back();
    sift_down(0);
    return result;
  }

  std::size_t size() const { return items_.size(); }
  bool empty() const { return items_.empty(); }

 private:
  void throw_if_empty() const {
    if (items_.empty()) {
      throw std::out_of_range("BinaryHeap is empty");
    }
  }

  void sift_up(std::size_t index) {
    while (index > 0) {
      const std::size_t parent = (index - 1) / 2;
      if (!comes_after_(items_[parent], items_[index])) {
        return;
      }
      std::swap(items_[parent], items_[index]);
      index = parent;
    }
  }

  void sift_down(std::size_t index) {
    while (true) {
      const std::size_t left = 2 * index + 1;
      const std::size_t right = left + 1;
      std::size_t largest = index;
      if (left < items_.size() && comes_after_(items_[largest], items_[left])) {
        largest = left;
      }
      if (right < items_.size() &&
          comes_after_(items_[largest], items_[right])) {
        largest = right;
      }
      if (largest == index) {
        return;
      }
      std::swap(items_[index], items_[largest]);
      index = largest;
    }
  }

  // The tree is stored level by level: the children of i are 2i + 1 and 2i + 2.
  std::vector<T> items_;
  // comes_after_(a, b) is true when b must be nearer the top than a.
  Compare comes_after_;
};

}  // namespace ds
