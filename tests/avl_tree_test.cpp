#include "ds/avl_tree.h"

#include <gtest/gtest.h>

#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <utility>
#include <vector>

#include "avl_checker.h"
#include "random_map_comparison.h"

namespace {

template <typename K, typename V>
std::vector<std::pair<K, V>> entries(const ds::AvlTree<K, V>& tree) {
  std::vector<std::pair<K, V>> result;
  tree.for_each(
      [&](const K& key, const V& value) { result.emplace_back(key, value); });
  return result;
}

template <typename K, typename V>
void expect_valid(const ds::AvlTree<K, V>& tree) {
  ASSERT_EQ(ds::AvlTreeInspector::find_problem(tree), "");
  // The known worst case for a tree that obeys the balance rule everywhere.
  ASSERT_LE(tree.height(), 1.44 * std::log2(tree.size() + 2.0));
}

// Checking the balance walks the whole tree, so check_every trades how often
// that happens against how large the tree is. Everything else is compared after
// every operation either way.
template <typename K>
void compare_with_map(int key_range, int check_every) {
  ds::AvlTree<K, int> tree;
  std::map<K, int> expected;
  compare_random_operations<K>(tree, expected, key_range, [&](int step) {
    if (step % check_every == 0) {
      ASSERT_NO_FATAL_FAILURE(expect_valid(tree));
    }
  });
  expect_valid(tree);
  EXPECT_EQ(entries(tree), (std::vector<std::pair<K, int>>(expected.begin(),
                                                           expected.end())));
}

}  // namespace

TEST(AvlTree, InsertsAndFinds) {
  ds::AvlTree<int, std::string> tree;
  EXPECT_TRUE(tree.empty());
  EXPECT_TRUE(tree.insert(2, "two"));
  EXPECT_TRUE(tree.insert(1, "one"));
  EXPECT_TRUE(tree.insert(3, "three"));
  EXPECT_EQ(tree.size(), 3u);
  ASSERT_NE(tree.find(1), nullptr);
  EXPECT_EQ(*tree.find(1), "one");
  ASSERT_NE(tree.find(3), nullptr);
  EXPECT_EQ(*tree.find(3), "three");
}

TEST(AvlTree, FindingAMissingKeyDoesNotInsertIt) {
  ds::AvlTree<int, int> tree;
  EXPECT_EQ(tree.find(5), nullptr);
  tree.insert(4, 40);
  EXPECT_EQ(tree.find(5), nullptr);
  EXPECT_EQ(tree.size(), 1u);
}

TEST(AvlTree, InsertingTwiceReplacesTheValue) {
  ds::AvlTree<int, std::string> tree;
  EXPECT_TRUE(tree.insert(1, "first"));
  EXPECT_FALSE(tree.insert(1, "second"));
  EXPECT_EQ(tree.size(), 1u);
  EXPECT_EQ(*tree.find(1), "second");
}

TEST(AvlTree, FoundValueCanBeChangedInPlace) {
  ds::AvlTree<int, int> tree;
  tree.insert(1, 10);
  *tree.find(1) += 5;
  EXPECT_EQ(*std::as_const(tree).find(1), 15);
}

TEST(AvlTree, VisitsInKeyOrder) {
  ds::AvlTree<int, int> tree;
  EXPECT_TRUE(entries(tree).empty());
  for (int key : {5, 2, 8, 1, 9, 3}) {
    tree.insert(key, key * 10);
  }
  EXPECT_EQ(entries(tree),
            (std::vector<std::pair<int, int>>{
                {1, 10}, {2, 20}, {3, 30}, {5, 50}, {8, 80}, {9, 90}}));
}

TEST(AvlTree, WorksWithStringKeys) {
  ds::AvlTree<std::string, int> tree;
  tree.insert("pear", 1);
  tree.insert("a string too long for the small buffer", 2);
  tree.insert("apple", 3);
  EXPECT_EQ(entries(tree), (std::vector<std::pair<std::string, int>>{
                               {"a string too long for the small buffer", 2},
                               {"apple", 3},
                               {"pear", 1}}));
  EXPECT_EQ(tree.find("missing"), nullptr);
}

TEST(AvlTree, StoresTheHeight) {
  ds::AvlTree<int, int> tree;
  EXPECT_EQ(tree.height(), 0);
  tree.insert(2, 0);
  EXPECT_EQ(tree.height(), 1);
  tree.insert(1, 0);
  EXPECT_EQ(tree.height(), 2);
  tree.insert(3, 0);
  EXPECT_EQ(tree.height(), 2);
  tree.insert(4, 0);
  EXPECT_EQ(tree.height(), 3);
  expect_valid(tree);
}

TEST(AvlTree, RotatesInAllFourCases) {
  const std::vector<std::vector<int>> cases = {
      {3, 2, 1},  // left-left
      {1, 2, 3},  // right-right
      {3, 1, 2},  // left-right
      {1, 3, 2},  // right-left
  };
  for (const auto& keys : cases) {
    SCOPED_TRACE(testing::PrintToString(keys));
    ds::AvlTree<int, int> tree;
    for (int key : keys) {
      tree.insert(key, 0);
    }
    const auto& root = ds::AvlTreeInspector::root(tree);
    EXPECT_EQ(root.key, 2);
    ASSERT_NE(root.left, nullptr);
    EXPECT_EQ(root.left->key, 1);
    ASSERT_NE(root.right, nullptr);
    EXPECT_EQ(root.right->key, 3);
    expect_valid(tree);
  }
}

TEST(AvlTree, StaysValidForEveryInsertOrderOfSevenKeys) {
  std::vector<int> keys = {1, 2, 3, 4, 5, 6, 7};
  do {
    SCOPED_TRACE(testing::PrintToString(keys));
    ds::AvlTree<int, int> tree;
    for (int key : keys) {
      tree.insert(key, key);
      ASSERT_NO_FATAL_FAILURE(expect_valid(tree));
    }
    ASSERT_EQ(tree.size(), keys.size());
  } while (std::next_permutation(keys.begin(), keys.end()));
}

TEST(AvlTree, StaysShallowWhenKeysArriveSorted) {
  ds::AvlTree<int, int> ascending;
  ds::AvlTree<int, int> descending;
  for (int key = 0; key < 100'000; ++key) {
    ascending.insert(key, key);
    descending.insert(-key, key);
    // Checking walks the whole tree, so do it at every step only while small.
    if (key < 1'000) {
      ASSERT_NO_FATAL_FAILURE(expect_valid(ascending));
      ASSERT_NO_FATAL_FAILURE(expect_valid(descending));
    }
  }
  expect_valid(ascending);
  expect_valid(descending);
  EXPECT_EQ(*ascending.find(99'999), 99'999);
  EXPECT_EQ(*descending.find(-99'999), 99'999);
}

TEST(AvlTree, Erases) {
  ds::AvlTree<int, int> tree;
  EXPECT_FALSE(tree.erase(1)) << "empty tree";
  tree.insert(1, 10);
  EXPECT_FALSE(tree.erase(2)) << "missing key";
  EXPECT_EQ(tree.size(), 1u);
  EXPECT_TRUE(tree.erase(1)) << "the root, which is also the last entry";
  EXPECT_FALSE(tree.erase(1)) << "already erased";
  EXPECT_TRUE(tree.empty());
  EXPECT_EQ(tree.height(), 0);
  EXPECT_TRUE(tree.insert(1, 11)) << "usable again after the last erase";
  EXPECT_EQ(*tree.find(1), 11);
}

TEST(AvlTree, ErasingTheRootPromotesTheNextKey) {
  ds::AvlTree<int, int> tree;
  for (int key : {4, 2, 6, 1, 3, 5, 7}) {
    tree.insert(key, key * 10);
  }
  ASSERT_EQ(ds::AvlTreeInspector::root(tree).key, 4);
  EXPECT_TRUE(tree.erase(4));
  EXPECT_EQ(ds::AvlTreeInspector::root(tree).key, 5);
  EXPECT_EQ(entries(tree),
            (std::vector<std::pair<int, int>>{
                {1, 10}, {2, 20}, {3, 30}, {5, 50}, {6, 60}, {7, 70}}));
  expect_valid(tree);
}

TEST(AvlTree, ErasingKeepsPointersToOtherValues) {
  ds::AvlTree<int, int> tree;
  for (int key : {4, 2, 6, 1, 3, 5, 7}) {
    tree.insert(key, key * 10);
  }
  const int* successor = tree.find(5);
  EXPECT_TRUE(tree.erase(4));
  EXPECT_EQ(successor, tree.find(5));
  EXPECT_EQ(*successor, 50);
}

TEST(AvlTree, StaysValidForEveryEraseOrderOfSevenKeys) {
  // These insert orders give trees of different shapes.
  const std::vector<std::vector<int>> insert_orders = {
      {4, 2, 6, 1, 3, 5, 7}, {3, 2, 5, 1, 4, 6, 7}, {5, 3, 6, 2, 4, 7, 1}};
  for (const auto& insert_order : insert_orders) {
    std::vector<int> erase_order = {1, 2, 3, 4, 5, 6, 7};
    do {
      SCOPED_TRACE(testing::PrintToString(erase_order));
      ds::AvlTree<int, int> tree;
      for (int key : insert_order) {
        tree.insert(key, key);
      }
      for (int key : erase_order) {
        ASSERT_TRUE(tree.erase(key));
        ASSERT_EQ(tree.find(key), nullptr);
        ASSERT_NO_FATAL_FAILURE(expect_valid(tree));
      }
      ASSERT_TRUE(tree.empty());
    } while (std::next_permutation(erase_order.begin(), erase_order.end()));
  }
}

TEST(AvlTree, MovedFromTreeIsEmptyAndUsable) {
  ds::AvlTree<int, int> source;
  source.insert(1, 10);
  ds::AvlTree<int, int> target = std::move(source);
  EXPECT_EQ(*target.find(1), 10);
  EXPECT_EQ(source.size(), 0u);
  EXPECT_EQ(source.find(1), nullptr);
  EXPECT_TRUE(source.insert(2, 20));

  target = std::move(source);
  EXPECT_EQ(target.size(), 1u);
  EXPECT_EQ(*target.find(2), 20);
  EXPECT_TRUE(source.empty());
  expect_valid(source);
  expect_valid(target);
}

TEST(AvlTree, RandomOperationsMatchMapCheckingEveryStep) {
  compare_with_map<int>(200, 1);
}

TEST(AvlTree, RandomOperationsMatchMapWithStringsCheckingEveryStep) {
  compare_with_map<std::string>(200, 1);
}

TEST(AvlTree, RandomOperationsMatchMapOnALargeTree) {
  compare_with_map<int>(50'000, 500);
}
