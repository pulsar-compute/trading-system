#include "exchange/version.hpp"

#include <gtest/gtest.h>

// Proves the test binary links against the library, and that the version
// the library reports is the one CMake built it with.
TEST(Version, MatchesProjectVersion) {
    EXPECT_EQ(Exchange::version(), EXCHANGE_VERSION);
}
