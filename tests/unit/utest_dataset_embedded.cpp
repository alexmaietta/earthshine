#include <fstream>
#include <sstream>
#include <string>

#include <gtest/gtest.h>

#include "earthshine/embedded_data.h"

namespace {

TEST(EmbeddedData, MatchesDataFile) {
    std::ifstream file(EARTHSHINE_SOURCE_DIR "/data/earthshine_spring.txt", std::ios::binary);
    ASSERT_TRUE(file);
    std::ostringstream contents;
    contents << file.rdbuf();
    EXPECT_EQ(earthshine::detail::EmbeddedSpring2008Text(), contents.str());
}

TEST(EmbeddedData, StartsWithPublishedHeader) {
    EXPECT_EQ(earthshine::detail::EmbeddedSpring2008Text().rfind("SPRING SEASON APPROXIMATION", 0),
              0u);
}

} // namespace
