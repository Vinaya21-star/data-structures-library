# Data structures library

A header-only C++20 hash map, binary heap and AVL tree, written from scratch on
top of `std::vector` and `std::unique_ptr`. Randomized tests compare each one
with its standard library counterpart, and a benchmark compares their speed.

## Build, test and use

Needs CMake 3.20 and a C++20 compiler. The first build downloads GoogleTest.

```bash
cmake -B build -DASAN=ON && cmake --build build && ctest --test-dir build --output-on-failure
```

Random tests pick a new seed on every run and print it. To repeat a failure:

```bash
TEST_SEED=12345 ./build/tests --gtest_filter='*Random*'
```

To use the library, add `include/` to the include path.

```cpp
#include "ds/hash_map.h"

ds::HashMap<std::string, int> ages;
ages.insert("Ada", 36);          // true: the key is new
if (int* age = ages.find("Ada")) ++*age;
ages.erase("Ada");               // false if the key was missing
```

## Design

- **`BinaryHeap<T, Compare>`** keeps the tree in a vector. Building from a list
  sifts down from the last parent to the root, which is O(n). `top` and `pop`
  throw `std::out_of_range` when the heap is empty: it is a bug in the caller,
  and a throw is harder to ignore than an empty optional.
- **`HashMap<K, V, Hash>`** has one vector of entries per bucket and doubles the
  bucket count when load would pass 0.75. It mixes the hash before choosing a
  bucket, because `std::hash<int>` returns the number itself, and keys such as
  multiples of 1024 would otherwise share a few buckets.
- **`AvlTree<K, V>`** nodes are owned by `std::unique_ptr` and store their
  height. Insert and erase rebalance on the way back up. Erasing a node with two
  children relinks the smallest node of its right subtree in its place.
- In both maps, `insert` on an existing key replaces the value and returns
  false, and `find` returns a pointer or `nullptr` and never inserts.

## Tests

50 tests pass with AddressSanitizer and UndefinedBehaviorSanitizer on. Eight
random comparisons run 100,000 operations each, with `int` and `std::string`
keys, and compare results after every one. A checker in `tests/avl_checker.h`
verifies key order, balance and stored heights of the whole tree. It runs after
**every** operation on trees of about 100 entries, but only every **500**
operations on the tree that grows to about 21,000, where one check takes about
2 ms and checking each step would add minutes. Small cases are exhaustive: every insert order of 7 keys, and
every erase order from three starting trees.

## Results

Nanoseconds per operation, **ours / standard library**, lower is better.

| Structure (vs `std::`) | Operation | 1,000 | 100,000 | 1,000,000 |
|---|---|---:|---:|---:|
| BinaryHeap (`priority_queue`) | push | 5.9 / 4.9 | 14.3 / 14.5 | 12.5 / 12.5 |
| BinaryHeap (`priority_queue`) | pop | 22.4 / 27.3 | 45.8 / 47.3 | 77.4 / 84.4 |
| BinaryHeap (`priority_queue`) | build from a list | 2.9 / 3.0 | 7.3 / 6.1 | 7.0 / 6.0 |
| HashMap (`unordered_map`) | insert | 93.3 / 32.2 | 121.0 / 48.3 | 177.7 / 100.0 |
| HashMap (`unordered_map`) | find (present) | 5.3 / 9.3 | 8.9 / 13.1 | 23.4 / 28.5 |
| HashMap (`unordered_map`) | find (missing) | 7.8 / 5.5 | 9.9 / 16.0 | 19.3 / 30.1 |
| HashMap (`unordered_map`) | erase | 6.1 / 25.9 | 8.8 / 46.0 | 23.2 / 129.7 |
| AvlTree (`map`) | insert | 93.0 / 89.8 | 188.3 / 184.6 | 496.5 / 476.1 |
| AvlTree (`map`) | find (present) | 45.6 / 47.9 | 143.0 / 174.6 | 466.3 / 644.2 |
| AvlTree (`map`) | find (missing) | 51.2 / 49.5 | 163.4 / 171.7 | 514.9 / 599.9 |
| AvlTree (`map`) | erase | 94.0 / 80.0 | 229.0 / 210.6 | 648.3 / 629.5 |

Intel Core i7-14700HX (mixed performance and efficiency cores; pinned to a
performance core), g++ 16.2.1, `-O3 -DNDEBUG`, random 64-bit keys, medians of
1,001, 21 and 7 runs. A desktop session was running. A second run agreed within
about 5% up to 100,000 items, but tree times at 1,000,000 moved by up to 23%.

- The heap and the tree are mostly within 20% of the standard library. Finding a
  present key among 1,000,000 was faster in our tree: 0.72 and 0.63 times the
  time of `std::map` in the two runs.
- `HashMap::insert` is about 2 to 3 times slower. Every bucket is a separate
  vector, so its first entry allocates memory, and each doubling does so again.
- `HashMap::erase` looks 4 to 6 times faster partly because it does less: a
  bucket keeps its memory for reuse, while `std::unordered_map` frees each node.
  The time to destroy a map is not measured.

```bash
cmake -B build-release -DCMAKE_BUILD_TYPE=Release && cmake --build build-release
taskset -c 4 ./build-release/benchmark
```

## Known limits

- No iterators, custom allocators or thread safety.
- `HashMap` never shrinks, and its `insert` and `erase` can invalidate pointers
  returned by `find`. `AvlTree` pointers stay valid until their key is erased.
- `AvlTree` can be moved but not copied.
- `BinaryHeap<bool>` is not supported, because `std::vector<bool>` cannot give
  out references to its items.
