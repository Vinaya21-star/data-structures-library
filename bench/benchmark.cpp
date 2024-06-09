// Times each structure against its standard counterpart at three sizes.
//
// Both sides run the same operations on the same random data. Every result is
// added to a checksum, which stops the optimizer from removing the work and,
// because the two checksums must match, also proves both sides did the same.

#include <algorithm>
#include <chrono>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <functional>
#include <iomanip>
#include <iostream>
#include <map>
#include <queue>
#include <random>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "ds/avl_tree.h"
#include "ds/binary_heap.h"
#include "ds/hash_map.h"

namespace {

using Key = std::int64_t;
using Value = std::int64_t;

struct Data {
  std::vector<Key> keys;         // even numbers, in random order
  std::vector<Key> missing;      // odd numbers, so never in keys
  std::vector<Key> find_order;   // keys, shuffled again
  std::vector<Key> erase_order;  // keys, shuffled again
};

// What one run of one structure produced: nanoseconds per operation for each
// phase, and the checksum of everything it returned.
struct Round {
  std::vector<double> times;
  std::uint64_t checksum = 0;
};

Data make_data(std::size_t count) {
  // A fixed seed: every benchmark run should measure the same work.
  std::mt19937_64 random(42);
  Data data;
  for (std::size_t i = 0; i < count; ++i) {
    data.keys.push_back(static_cast<Key>(random() & ~std::uint64_t{1}));
    data.missing.push_back(static_cast<Key>(random() | 1));
  }
  data.find_order = data.keys;
  std::shuffle(data.find_order.begin(), data.find_order.end(), random);
  data.erase_order = data.keys;
  std::shuffle(data.erase_order.begin(), data.erase_order.end(), random);
  return data;
}

// Runs action once and records the average time of one of its operations.
template <typename Action>
void time_phase(Round& round, std::size_t operations, Action action) {
  const auto start = std::chrono::steady_clock::now();
  action();
  const std::chrono::duration<double, std::nano> elapsed =
      std::chrono::steady_clock::now() - start;
  round.times.push_back(elapsed.count() / static_cast<double>(operations));
}

// The two libraries spell the same operations differently. These overloads hide
// that, so that one function can time both.

template <typename Map>
bool put(Map& map, Key key, Value value) {
  return map.insert_or_assign(key, value).second;
}
template <typename K, typename V>
bool put(ds::HashMap<K, V>& map, Key key, Value value) {
  return map.insert(key, value);
}
template <typename K, typename V>
bool put(ds::AvlTree<K, V>& map, Key key, Value value) {
  return map.insert(key, value);
}

template <typename Map>
const Value* look_up(const Map& map, Key key) {
  const auto found = map.find(key);
  return found == map.end() ? nullptr : &found->second;
}
template <typename K, typename V>
const Value* look_up(const ds::HashMap<K, V>& map, Key key) {
  return map.find(key);
}
template <typename K, typename V>
const Value* look_up(const ds::AvlTree<K, V>& map, Key key) {
  return map.find(key);
}

Key take_top(std::priority_queue<Key>& heap) {
  const Key top = heap.top();
  heap.pop();
  return top;
}
Key take_top(ds::BinaryHeap<Key>& heap) { return heap.pop(); }

void build(std::priority_queue<Key>& heap, std::vector<Key> items) {
  heap = std::priority_queue<Key>(std::less<Key>(), std::move(items));
}
void build(ds::BinaryHeap<Key>& heap, std::vector<Key> items) {
  heap = ds::BinaryHeap<Key>(std::move(items));
}

const std::vector<std::string> map_phases = {"insert", "find (present)",
                                             "find (missing)", "erase"};

template <typename Map>
Round run_map(const Data& data) {
  Round round;
  Map map;
  const std::size_t count = data.keys.size();
  time_phase(round, count, [&] {
    for (Key key : data.keys) {
      round.checksum += put(map, key, key / 2) ? 1 : 0;
    }
  });
  time_phase(round, count, [&] {
    for (Key key : data.find_order) {
      round.checksum += static_cast<std::uint64_t>(*look_up(map, key));
    }
  });
  time_phase(round, count, [&] {
    for (Key key : data.missing) {
      round.checksum += look_up(map, key) == nullptr ? 1 : 0;
    }
  });
  time_phase(round, count, [&] {
    for (Key key : data.erase_order) {
      round.checksum += map.erase(key) ? 1 : 0;
    }
  });
  return round;
}

const std::vector<std::string> heap_phases = {"push", "pop",
                                              "build from a list"};

template <typename Heap>
Round run_heap(const Data& data) {
  Round round;
  Heap heap;
  const std::size_t count = data.keys.size();
  time_phase(round, count, [&] {
    for (Key key : data.keys) {
      heap.push(key);
    }
  });
  time_phase(round, count, [&] {
    for (std::size_t i = 0; i < count; ++i) {
      // Multiplying makes the checksum depend on the order as well.
      round.checksum =
          round.checksum * 31 + static_cast<std::uint64_t>(take_top(heap));
    }
  });
  std::vector<Key> items = data.keys;  // copied before the clock starts
  time_phase(round, count, [&] { build(heap, std::move(items)); });
  round.checksum += static_cast<std::uint64_t>(take_top(heap));
  return round;
}

double median(std::vector<double> values) {
  std::sort(values.begin(), values.end());
  return values[values.size() / 2];
}

// Runs both sides `repeats` times and prints the median of each phase.
void compare(const std::string& name, const std::vector<std::string>& phases,
             const Data& data, int repeats, Round (*ours)(const Data&),
             Round (*standard)(const Data&)) {
  std::vector<std::vector<double>> our_times(phases.size());
  std::vector<std::vector<double>> standard_times(phases.size());
  std::uint64_t checksum = 0;
  for (int repeat = 0; repeat < repeats; ++repeat) {
    // Take turns going first, so neither side always gets the warmer caches.
    const bool ours_first = repeat % 2 == 0;
    Round a = ours_first ? ours(data) : standard(data);
    Round b = ours_first ? standard(data) : ours(data);
    if (a.checksum != b.checksum) {
      std::cerr << name << ": the two sides returned different results\n";
      std::exit(1);
    }
    checksum = a.checksum;
    if (!ours_first) {
      std::swap(a, b);
    }
    for (std::size_t phase = 0; phase < phases.size(); ++phase) {
      our_times[phase].push_back(a.times[phase]);
      standard_times[phase].push_back(b.times[phase]);
    }
  }
  for (std::size_t phase = 0; phase < phases.size(); ++phase) {
    const double our_median = median(our_times[phase]);
    const double standard_median = median(standard_times[phase]);
    std::cout << "| " << std::left << std::setw(10) << name << " | "
              << std::setw(17) << phases[phase] << " | " << std::right
              << std::setw(9) << data.keys.size() << " | " << std::fixed
              << std::setprecision(1) << std::setw(7) << our_median << " | "
              << std::setw(7) << standard_median << " | "
              << std::setprecision(2) << std::setw(5)
              << our_median / standard_median << " |\n";
  }
  // Printing the checksum is what makes every result observable.
  std::cerr << name << " checksum " << checksum << ", median of " << repeats
            << "\n";
}

}  // namespace

int main() {
  std::cout << "compiler " << __VERSION__ << ", build type " << BUILD_TYPE
            << ", flags " << BUILD_FLAGS << "\n\n";
#ifndef __OPTIMIZE__
  std::cout << "WARNING: built without optimization; use a Release build\n\n";
#endif
  std::cout << "| Structure  | Operation         |     Items | ours ns | std "
               "ns  | ratio |\n"
            << "|---|---|---:|---:|---:|---:|\n";

  const std::vector<std::pair<std::size_t, int>> sizes_and_repeats = {
      {1'000, 1'001}, {100'000, 21}, {1'000'000, 7}};
  for (const auto& [size, repeats] : sizes_and_repeats) {
    const Data data = make_data(size);
    compare("BinaryHeap", heap_phases, data, repeats,
            run_heap<ds::BinaryHeap<Key>>, run_heap<std::priority_queue<Key>>);
    compare("HashMap", map_phases, data, repeats,
            run_map<ds::HashMap<Key, Value>>,
            run_map<std::unordered_map<Key, Value>>);
    compare("AvlTree", map_phases, data, repeats,
            run_map<ds::AvlTree<Key, Value>>, run_map<std::map<Key, Value>>);
  }
}
