# Binary Heap and Hash Map

Two small C++ data structures built to practice how standard containers work internally.

## Run it

Use a C++20 compiler and CMake 3.20 or newer. The first build fetches GoogleTest.

```bash
cmake -S . -B build
cmake --build build
ctest --test-dir build --output-on-failure
```

## How it works

- [Binary heap](include/ds/binary_heap.h) stores items in a vector and moves them up or down to keep the highest-priority item at the root.
- [Hash map](include/ds/hash_map.h) puts entries in buckets, handles collisions inside each bucket, and grows the bucket array as entries are added.

## Try changing it

Insert 3, 1, and 7 into the heap and trace the first two pops. For the hash map, use two keys that land in the same bucket and verify that both can still be found.

## Scope

The library focuses on a heap and a hash map. The tests compare their behavior with standard-library containers.
