#pragma once

#include <gtest/gtest.h>

#include <random>
#include <string>

#include "random_keys.h"
#include "random_seed.h"

template <typename K, typename Map, typename StdMap>
void expect_same_lookup(const Map& map, const StdMap& expected, const K& key) {
  const auto* found = map.find(key);
  const auto wanted = expected.find(key);
  ASSERT_EQ(found != nullptr, wanted != expected.end()) << "key " << key;
  if (found != nullptr) {
    ASSERT_EQ(*found, wanted->second) << "key " << key;
  }
}

// Runs the same 100,000 random operations on our map and on a standard one.
// After each operation it compares the return value, the size and two lookups,
// then calls check(step) for whatever else the caller wants to verify.
//
// About half of the key_range possible keys are present once it has settled, so
// inserts, replacements, successful erases and missing keys are all common.
template <typename K, typename Map, typename StdMap, typename Check>
void compare_random_operations(Map& map, StdMap& expected, int key_range,
                               Check check) {
  std::mt19937_64 random(random_seed());
  std::uniform_int_distribution<int> any_key(0, key_range - 1);
  std::uniform_int_distribution<int> coin(0, 1);

  for (int step = 0; step < 100'000; ++step) {
    SCOPED_TRACE("step " + std::to_string(step));
    const K key = make_key<K>(any_key(random));
    if (coin(random) == 0) {
      const bool is_new = expected.insert_or_assign(key, step).second;
      ASSERT_EQ(map.insert(key, step), is_new);
    } else {
      const bool existed = expected.erase(key) == 1;
      ASSERT_EQ(map.erase(key), existed);
    }
    ASSERT_EQ(map.size(), expected.size());
    ASSERT_NO_FATAL_FAILURE(expect_same_lookup(map, expected, key));
    ASSERT_NO_FATAL_FAILURE(
        expect_same_lookup(map, expected, make_key<K>(any_key(random))));
    ASSERT_NO_FATAL_FAILURE(check(step));
  }

  for (int number = 0; number < key_range; ++number) {
    ASSERT_NO_FATAL_FAILURE(
        expect_same_lookup(map, expected, make_key<K>(number)));
  }
}
