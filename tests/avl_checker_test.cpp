#include "avl_checker.h"

#include <gtest/gtest.h>

// The other tests trust the checker, so prove that it notices each fault.

namespace {

ds::AvlTree<int, int> make_tree() {
  ds::AvlTree<int, int> tree;
  for (int key : {4, 2, 6, 1, 3, 5, 7}) {
    tree.insert(key, 0);
  }
  return tree;
}

}  // namespace

TEST(AvlChecker, AcceptsValidTrees) {
  EXPECT_EQ(ds::AvlTreeInspector::find_problem(ds::AvlTree<int, int>{}), "");
  EXPECT_EQ(ds::AvlTreeInspector::find_problem(make_tree()), "");
}

TEST(AvlChecker, NoticesAKeyOnTheWrongSideOfADistantAncestor) {
  auto tree = make_tree();
  // Still right of its parent 2, but it is in the left half of root 4.
  ds::AvlTreeInspector::root(tree).left->right->key = 9;
  EXPECT_EQ(ds::AvlTreeInspector::find_problem(tree), "wrong order at key 4");
}

TEST(AvlChecker, NoticesAWrongStoredHeight) {
  auto tree = make_tree();
  ds::AvlTreeInspector::root(tree).right->height = 3;
  EXPECT_EQ(ds::AvlTreeInspector::find_problem(tree),
            "wrong stored height at key 6");
}

TEST(AvlChecker, NoticesALostNode) {
  auto tree = make_tree();
  ds::AvlTreeInspector::root(tree).left->left.reset();
  EXPECT_EQ(ds::AvlTreeInspector::find_problem(tree),
            "size() does not match the number of nodes");
}

TEST(AvlChecker, NoticesAnUnbalancedNode) {
  auto tree = make_tree();
  // The right side keeps its two levels, so every stored height stays correct.
  ds::AvlTreeInspector::root(tree).left.reset();
  EXPECT_EQ(ds::AvlTreeInspector::find_problem(tree), "not balanced at key 4");
}
