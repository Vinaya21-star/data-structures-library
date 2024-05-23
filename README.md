# Data structures library

A header-only C++20 hash map, binary heap and AVL tree, written from scratch.
Work in progress.

## Build and test

```bash
cmake -B build -DASAN=ON && cmake --build build && ctest --test-dir build --output-on-failure
```

Random tests print their seed. To repeat a run, pass the seed back:

```bash
TEST_SEED=12345 ./build/tests
```
