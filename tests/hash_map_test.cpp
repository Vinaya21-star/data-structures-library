#include "ds/hash_map.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <string>
#include <utility>

namespace {

struct AlwaysZeroHash {
  std::size_t operator()(int) const { return 0; }
};

}  // namespace

TEST(HashMap, InsertsAndFinds) {
  ds::HashMap<int, std::string> map;
  EXPECT_TRUE(map.empty());
  EXPECT_TRUE(map.insert(1, "one"));
  EXPECT_TRUE(map.insert(-2, "minus two"));
  EXPECT_EQ(map.size(), 2u);
  ASSERT_NE(map.find(1), nullptr);
  EXPECT_EQ(*map.find(1), "one");
  ASSERT_NE(map.find(-2), nullptr);
  EXPECT_EQ(*map.find(-2), "minus two");
}

TEST(HashMap, FindingAMissingKeyDoesNotInsertIt) {
  ds::HashMap<int, int> map;
  EXPECT_EQ(map.find(5), nullptr);
  EXPECT_EQ(map.find(5), nullptr);
  EXPECT_EQ(map.size(), 0u);
}

TEST(HashMap, InsertingTwiceReplacesTheValue) {
  ds::HashMap<int, std::string> map;
  EXPECT_TRUE(map.insert(1, "first"));
  EXPECT_FALSE(map.insert(1, "second"));
  EXPECT_EQ(map.size(), 1u);
  EXPECT_EQ(*map.find(1), "second");
}

TEST(HashMap, FoundValueCanBeChangedInPlace) {
  ds::HashMap<int, int> map;
  map.insert(1, 10);
  *map.find(1) += 5;
  EXPECT_EQ(*std::as_const(map).find(1), 15);
}

TEST(HashMap, Erases) {
  ds::HashMap<int, int> map;
  EXPECT_FALSE(map.erase(1)) << "empty map";
  map.insert(1, 10);
  map.insert(2, 20);
  EXPECT_FALSE(map.erase(3)) << "missing key";
  EXPECT_TRUE(map.erase(1));
  EXPECT_FALSE(map.erase(1)) << "already erased";
  EXPECT_EQ(map.find(1), nullptr);
  EXPECT_EQ(map.size(), 1u);
  EXPECT_TRUE(map.erase(2));
  EXPECT_TRUE(map.empty());
  EXPECT_TRUE(map.insert(2, 21)) << "usable again after the last erase";
  EXPECT_EQ(*map.find(2), 21);
}

TEST(HashMap, WorksWhenEveryKeyLandsInOneBucket) {
  ds::HashMap<int, int, AlwaysZeroHash> map;
  for (int key = 0; key < 100; ++key) {
    EXPECT_TRUE(map.insert(key, key * 10));
  }
  // First, middle and last entry of the bucket.
  EXPECT_TRUE(map.erase(0));
  EXPECT_TRUE(map.erase(50));
  EXPECT_TRUE(map.erase(99));
  EXPECT_FALSE(map.erase(50));
  EXPECT_EQ(map.size(), 97u);
  for (int key = 0; key < 100; ++key) {
    const int* value = map.find(key);
    if (key == 0 || key == 50 || key == 99) {
      EXPECT_EQ(value, nullptr) << key;
    } else {
      ASSERT_NE(value, nullptr) << key;
      EXPECT_EQ(*value, key * 10);
    }
  }
}

TEST(HashMap, WorksWithStringKeys) {
  ds::HashMap<std::string, int> map;
  const std::string long_key = "a string too long for the small buffer";
  EXPECT_TRUE(map.insert(long_key, 1));
  EXPECT_TRUE(map.insert("", 2));
  EXPECT_EQ(*map.find(long_key), 1);
  EXPECT_EQ(*map.find(""), 2);
  EXPECT_EQ(map.find("missing"), nullptr);
  EXPECT_TRUE(map.erase(long_key));
  EXPECT_EQ(map.find(long_key), nullptr);
}
