#include "ds/binary_heap.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <functional>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

template <typename Heap>
auto pop_all(Heap& heap) {
  std::vector<decltype(heap.pop())> popped;
  while (!heap.empty()) {
    popped.push_back(heap.pop());
  }
  return popped;
}

}  // namespace

TEST(BinaryHeap, PopsLargestFirst) {
  ds::BinaryHeap<int> heap;
  for (int value : {3, 9, 1, 7, 5}) {
    heap.push(value);
  }
  EXPECT_EQ(heap.size(), 5u);
  EXPECT_EQ(heap.top(), 9);
  EXPECT_EQ(heap.size(), 5u) << "top must not remove anything";
  EXPECT_EQ(pop_all(heap), (std::vector<int>{9, 7, 5, 3, 1}));
}

TEST(BinaryHeap, EmptyHeapThrows) {
  ds::BinaryHeap<int> heap;
  EXPECT_TRUE(heap.empty());
  EXPECT_THROW(heap.top(), std::out_of_range);
  EXPECT_THROW(heap.pop(), std::out_of_range);
}

TEST(BinaryHeap, CanBeRefilledAfterRemovingTheLastItem) {
  ds::BinaryHeap<std::string> heap;
  heap.push("only");
  EXPECT_EQ(heap.pop(), "only");
  EXPECT_TRUE(heap.empty());
  EXPECT_THROW(heap.pop(), std::out_of_range);
  heap.push("again");
  EXPECT_EQ(heap.top(), "again");
}

TEST(BinaryHeap, KeepsEqualItems) {
  ds::BinaryHeap<int> heap;
  for (int value : {4, 4, 2, 4, 2}) {
    heap.push(value);
  }
  EXPECT_EQ(pop_all(heap), (std::vector<int>{4, 4, 4, 2, 2}));
}

TEST(BinaryHeap, GreaterGivesSmallestFirst) {
  ds::BinaryHeap<int, std::greater<int>> heap;
  for (int value : {3, 9, 1}) {
    heap.push(value);
  }
  EXPECT_EQ(pop_all(heap), (std::vector<int>{1, 3, 9}));
}

TEST(BinaryHeap, WorksWithStrings) {
  ds::BinaryHeap<std::string> heap;
  for (const char* value : {"pear", "a string too long for the small buffer",
                            "zebra", "apple"}) {
    heap.push(value);
  }
  EXPECT_EQ(pop_all(heap),
            (std::vector<std::string>{"zebra", "pear", "apple",
                                      "a string too long for the small buffer"}));
}

TEST(BinaryHeap, BuildsFromAList) {
  EXPECT_TRUE(ds::BinaryHeap<int>(std::vector<int>{}).empty());

  // Odd and even sizes differ in whether the last parent has one child or two.
  ds::BinaryHeap<int> odd(std::vector<int>{2, 8, 5, 1, 9});
  EXPECT_EQ(pop_all(odd), (std::vector<int>{9, 8, 5, 2, 1}));
  ds::BinaryHeap<int> even(std::vector<int>{2, 8, 5, 1, 9, 10});
  EXPECT_EQ(pop_all(even), (std::vector<int>{10, 9, 8, 5, 2, 1}));
}

TEST(BinaryHeap, BuildingTakesLinearComparisons) {
  static std::size_t comparisons;
  struct CountingLess {
    bool operator()(int a, int b) const {
      ++comparisons;
      return a < b;
    }
  };

  // Ascending input is the worst case: every item has to sink to the bottom.
  std::vector<int> ascending;
  for (int i = 0; i < 100'000; ++i) {
    ascending.push_back(i);
  }
  comparisons = 0;
  ds::BinaryHeap<int, CountingLess> heap(ascending);

  // Two comparisons per level, and the heights of all nodes add up to under n.
  EXPECT_LE(comparisons, 2 * ascending.size());
  EXPECT_EQ(heap.top(), 99'999);
}
