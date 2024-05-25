cmake_minimum_required(VERSION 3.20)
project(data_structures_library CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
add_compile_options(-Wall -Wextra -Wpedantic)

option(ASAN "Address and undefined behaviour checks" OFF)
if(ASAN)
  # Without -fno-sanitize-recover, undefined behaviour is only printed and the
  # test still passes.
  add_compile_options(-fsanitize=address,undefined -fno-sanitize-recover=all -g)
  add_link_options(-fsanitize=address,undefined)
endif()

include(FetchContent)
FetchContent_Declare(googletest
  GIT_REPOSITORY https://github.com/google/googletest.git
  GIT_TAG v1.14.0)
FetchContent_MakeAvailable(googletest)

# The library is header-only: linking to it just adds the include path.
add_library(ds INTERFACE)
target_include_directories(ds INTERFACE include)

enable_testing()
find_package(Threads REQUIRED)
add_executable(tests
  tests/avl_checker_test.cpp
  tests/avl_tree_test.cpp
  tests/binary_heap_test.cpp
  tests/hash_map_test.cpp
  tests/random_seed_test.cpp)
target_link_libraries(tests PRIVATE ds GTest::gtest_main Threads::Threads)
include(GoogleTest)
gtest_discover_tests(tests)
