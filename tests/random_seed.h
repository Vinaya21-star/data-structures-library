#pragma once

#include <cstdint>
#include <cstdlib>
#include <iostream>
#include <random>
#include <string>

// Picks a new seed on every run and prints it, so that a failure can be
// repeated by setting the TEST_SEED environment variable to the printed value.
inline std::uint64_t random_seed() {
  const char* chosen = std::getenv("TEST_SEED");
  const std::uint64_t seed =
      chosen != nullptr ? std::stoull(chosen) : std::random_device{}();
  std::cout << "random seed: " << seed << " (repeat with TEST_SEED=" << seed
            << ")\n";
  return seed;
}
