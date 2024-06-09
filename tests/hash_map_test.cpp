#include "ds/hash_map.h"

#include <gtest/gtest.h>

#include <cstddef>
#include <functional>
#include <string>
#include <unordered_map>
#include <utility>

#include "random_map_comparison.h"

namespace {

struct AlwaysZeroHash {
  std::size_t operator()(int) const { return 0; }
};

// Counts how many keys a lookup looks at, which shows how full the buckets are.
struct CountedKey {
  int number;
  bool operator==(const CountedKey& other) const {
    ++comparisons;
    return number == other.number;
  }
  static inline std::size_t comparisons = 0;
};

struct CountedKeyHash {
  std::size_t operator()(const CountedKey& key) const {
    return std::hash<int>{}(key.number);
  }
};

template <typename K, typename Hash = std::hash<K>>
void compare_with_unordered_map(int key_range) {
  ds::HashMap<K, int, Hash> map;
  std::unordered_map<K, int> expected;
  compare_random_operations<K>(map, expected, key_range, [](int) {});
}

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

TEST(HashMap, GrowingKeepsEveryEntry) {
  ds::HashMap<int, std::string> map;
  for (int key = 0; key < 1'000; ++key) {
    ASSERT_TRUE(map.insert(key, std::to_string(key)));
    ASSERT_EQ(map.size(), static_cast<std::size_t>(key) + 1);
    // Around each doubling as well as between them.
    for (int earlier = 0; earlier <= key; ++earlier) {
      const std::string* value = map.find(earlier);
      ASSERT_NE(value, nullptr) << earlier << " after inserting " << key;
      ASSERT_EQ(*value, std::to_string(earlier));
    }
  }
}

TEST(HashMap, BucketsStayShortAsItGrows) {
  ds::HashMap<CountedKey, int, CountedKeyHash> map;
  const std::size_t count = 10'000;
  for (std::size_t i = 0; i < count; ++i) {
    map.insert({static_cast<int>(i)}, 0);
  }
  CountedKey::comparisons = 0;
  for (std::size_t i = 0; i < count; ++i) {
    ASSERT_NE(map.find({static_cast<int>(i)}), nullptr);
  }
  EXPECT_LE(CountedKey::comparisons, 2 * count);
}

TEST(HashMap, BucketsStayShortWhenHashesShareTheirLowBits) {
  // std::hash<int> returns the number itself, so without mixing all of these
  // would pick the same few buckets. Pointers have the same pattern.
  ds::HashMap<CountedKey, int, CountedKeyHash> map;
  const std::size_t count = 10'000;
  for (std::size_t i = 0; i < count; ++i) {
    map.insert({static_cast<int>(i * 1024)}, 0);
  }
  CountedKey::comparisons = 0;
  for (std::size_t i = 0; i < count; ++i) {
    ASSERT_NE(map.find({static_cast<int>(i * 1024)}), nullptr);
  }
  EXPECT_LE(CountedKey::comparisons, 2 * count);
}

TEST(HashMap, CopiesAreIndependent) {
  ds::HashMap<int, int> original;
  original.insert(1, 10);
  ds::HashMap<int, int> copy = original;
  copy.insert(1, 11);
  copy.insert(2, 20);
  EXPECT_EQ(*original.find(1), 10);
  EXPECT_EQ(original.size(), 1u);
}

TEST(HashMap, MovedFromMapIsEmptyAndUsable) {
  ds::HashMap<int, int> source;
  source.insert(1, 10);
  ds::HashMap<int, int> target = std::move(source);
  EXPECT_EQ(*target.find(1), 10);
  EXPECT_EQ(source.size(), 0u);
  EXPECT_EQ(source.find(1), nullptr);
  EXPECT_TRUE(source.insert(2, 20));

  target = std::move(source);
  EXPECT_EQ(target.size(), 1u);
  EXPECT_EQ(target.find(1), nullptr);
  EXPECT_EQ(*target.find(2), 20);
  EXPECT_TRUE(source.empty());
  EXPECT_FALSE(source.erase(2));
}

TEST(HashMap, RandomOperationsMatchUnorderedMapWithInts) {
  compare_with_unordered_map<int>(20'000);
}

TEST(HashMap, RandomOperationsMatchUnorderedMapWithStrings) {
  compare_with_unordered_map<std::string>(20'000);
}

TEST(HashMap, RandomOperationsMatchUnorderedMapInOneBucket) {
  // Few keys, because every operation searches the whole map.
  compare_with_unordered_map<int, AlwaysZeroHash>(100);
}
