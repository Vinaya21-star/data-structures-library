#include "ds/avl_tree.h"

#include <gtest/gtest.h>

#include <string>
#include <utility>
#include <vector>

#include "avl_checker.h"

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
