#include "random_seed.h"

#include <gtest/gtest.h>

#include <cstdlib>
#include <string>

TEST(RandomSeed, UsesTheEnvironmentVariableAndPrintsIt) {
  const char* previous = std::getenv("TEST_SEED");
  const std::string saved = previous != nullptr ? previous : "";

  setenv("TEST_SEED", "12345", 1);
  testing::internal::CaptureStdout();
  const auto seed = random_seed();
  const std::string output = testing::internal::GetCapturedStdout();

  // Put the caller's value back: later tests in this process read it too.
  if (previous != nullptr) {
    setenv("TEST_SEED", saved.c_str(), 1);
  } else {
    unsetenv("TEST_SEED");
  }

  EXPECT_EQ(seed, 12345u);
  EXPECT_NE(output.find("TEST_SEED=12345"), std::string::npos);
}
