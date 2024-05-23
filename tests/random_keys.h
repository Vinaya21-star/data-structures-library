#pragma once

#include <string>

// Turns a random number into a key of the type under test, so that the random
// comparisons can run the same operations on int and std::string.
template <typename K>
K make_key(int number);

template <>
inline int make_key<int>(int number) {
  return number;
}

template <>
inline std::string make_key<std::string>(int number) {
  // Longer than the small-string buffer, so AddressSanitizer sees heap memory.
  return "a fairly long key " + std::to_string(number);
}
