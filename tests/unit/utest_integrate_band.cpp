#include <stdexcept>

#include <gtest/gtest.h>

#include "earthshine/integrate.h"

namespace {

using earthshine::IntegrateBand;
using earthshine::ResponseCurve;
using earthshine::Spectrum;

Spectrum ThreeChannels() {
    Spectrum spectrum;
    spectrum.wavelengthUm = {0.4, 0.5, 0.6};
    spectrum.widthUm = {0.1, 0.2, 0.3};
    spectrum.value = {1.0, 2.0, 3.0};
    return spectrum;
}

TEST(IntegrateBand, SumsValueTimesWidth) {
    EXPECT_DOUBLE_EQ(IntegrateBand(ThreeChannels()), 0.1 + 0.4 + 0.9);
}

TEST(IntegrateBand, FlatResponseMatchesThePlainSum) {
    const ResponseCurve flat{{0.3, 0.7}, {1.0, 1.0}};
    EXPECT_DOUBLE_EQ(IntegrateBand(ThreeChannels(), flat), IntegrateBand(ThreeChannels()));
}

TEST(IntegrateBand, ResponseIsZeroOutsideItsRange) {
    const ResponseCurve middle{{0.45, 0.55}, {1.0, 1.0}};
    EXPECT_DOUBLE_EQ(IntegrateBand(ThreeChannels(), middle), 0.4);
}

TEST(IntegrateBand, ResponseIsLinearBetweenSamples) {
    const ResponseCurve ramp{{0.4, 0.6}, {0.0, 1.0}};
    EXPECT_DOUBLE_EQ(IntegrateBand(ThreeChannels(), ramp), 0.5 * 0.4 + 1.0 * 0.9);
}

TEST(IntegrateBand, RejectsMismatchedSpectrum) {
    Spectrum spectrum = ThreeChannels();
    spectrum.widthUm.pop_back();
    EXPECT_THROW(IntegrateBand(spectrum), std::invalid_argument);
}

TEST(IntegrateBand, RejectsMalformedResponseCurve) {
    EXPECT_THROW(IntegrateBand(ThreeChannels(), {{0.5}, {1.0}}), std::invalid_argument);
    EXPECT_THROW(IntegrateBand(ThreeChannels(), {{0.6, 0.4}, {1.0, 1.0}}), std::invalid_argument);
    EXPECT_THROW(IntegrateBand(ThreeChannels(), {{0.4, 0.6}, {1.0}}), std::invalid_argument);
}

} // namespace
