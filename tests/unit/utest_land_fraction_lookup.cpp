#include <cstddef>
#include <numeric>
#include <stdexcept>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "earthshine/dataset.h"
#include "earthshine/land_fraction.h"

namespace {

using earthshine::DiurnalMeanSource;
using earthshine::LandFraction;
using earthshine::LandFractionGrid;

const LandFractionGrid& Grid() {
    return earthshine::Dataset::Spring2008().LandFractions();
}

double Node(std::size_t row, std::size_t col) {
    return Grid().values[row * Grid().cmlWestDeg.size() + col];
}

double RowMean(std::size_t row) {
    const std::size_t columns = Grid().cmlWestDeg.size();
    const auto first = Grid().values.begin() + static_cast<std::ptrdiff_t>(row * columns);
    const auto last = first + static_cast<std::ptrdiff_t>(columns - 1);
    return std::accumulate(first, last, 0.0) / static_cast<double>(columns - 1);
}

TEST(LandFraction, ReturnsGridNodes) {
    const LandFraction landFraction(Grid());
    for (std::size_t row = 0; row < Grid().subLatitudeDeg.size(); ++row) {
        for (std::size_t col = 0; col < Grid().cmlWestDeg.size(); ++col) {
            EXPECT_DOUBLE_EQ(
                landFraction.Interpolate(Grid().cmlWestDeg[col], Grid().subLatitudeDeg[row]),
                Node(row, col))
                << "row " << row << ", column " << col;
        }
    }
}

TEST(LandFraction, LinearAlongCml) {
    const LandFraction landFraction(Grid());
    EXPECT_DOUBLE_EQ(landFraction.Interpolate(2.5, -20.0), 0.75 * Node(0, 0) + 0.25 * Node(0, 1));
}

TEST(LandFraction, BilinearInsideCell) {
    const LandFraction landFraction(Grid());
    const double average = (Node(0, 0) + Node(0, 1) + Node(1, 0) + Node(1, 1)) / 4.0;
    EXPECT_DOUBLE_EQ(landFraction.Interpolate(5.0, -17.5), average);
}

TEST(LandFraction, WrapsCml) {
    const LandFraction landFraction(Grid());
    constexpr double kLatitudeDeg = 7.9;
    EXPECT_DOUBLE_EQ(landFraction.Interpolate(360.0, kLatitudeDeg),
                     landFraction.Interpolate(0.0, kLatitudeDeg));
    EXPECT_DOUBLE_EQ(landFraction.Interpolate(372.3, kLatitudeDeg),
                     landFraction.Interpolate(12.3, kLatitudeDeg));
    EXPECT_DOUBLE_EQ(landFraction.Interpolate(-10.0, kLatitudeDeg),
                     landFraction.Interpolate(350.0, kLatitudeDeg));
}

TEST(LandFraction, ClampsLatitudeToGrid) {
    const LandFraction landFraction(Grid());
    constexpr double kCmlDeg = 38.2;
    EXPECT_DOUBLE_EQ(landFraction.Interpolate(kCmlDeg, -25.0),
                     landFraction.Interpolate(kCmlDeg, -20.0));
    EXPECT_DOUBLE_EQ(landFraction.Interpolate(kCmlDeg, 40.0),
                     landFraction.Interpolate(kCmlDeg, 30.0));
}

TEST(LandFraction, CoversGridLatitudes) {
    const LandFraction landFraction(Grid());
    EXPECT_TRUE(landFraction.Covers(-20.0));
    EXPECT_TRUE(landFraction.Covers(0.0));
    EXPECT_TRUE(landFraction.Covers(30.0));
    EXPECT_FALSE(landFraction.Covers(-20.001));
    EXPECT_FALSE(landFraction.Covers(30.001));
}

TEST(LandFraction, QuadraticDiurnalMean) {
    const LandFraction landFraction(Grid());
    constexpr double kZeroPhaseLatitudeDeg = 10.272677632167495;
    EXPECT_DOUBLE_EQ(landFraction.ComputeDiurnalMean(0.0, DiurnalMeanSource::Quadratic), 0.181);
    EXPECT_NEAR(
        landFraction.ComputeDiurnalMean(kZeroPhaseLatitudeDeg, DiurnalMeanSource::Quadratic),
        LandFraction::kZeroPhaseDiurnalMean, 1e-12);
    EXPECT_DOUBLE_EQ(landFraction.ComputeDiurnalMean(30.0, DiurnalMeanSource::Quadratic),
                     0.181 + 7.578e-4 * 30.0 + 1.1517e-5 * 900.0);
}

TEST(LandFraction, GridRowMeanSkipsTheSeam) {
    const LandFraction landFraction(Grid());
    EXPECT_DOUBLE_EQ(landFraction.ComputeDiurnalMean(-20.0, DiurnalMeanSource::GridRowMean),
                     RowMean(0));
    EXPECT_DOUBLE_EQ(landFraction.ComputeDiurnalMean(30.0, DiurnalMeanSource::GridRowMean),
                     RowMean(Grid().subLatitudeDeg.size() - 1));
}

TEST(LandFraction, GridRowMeanIsLinearInLatitude) {
    const LandFraction landFraction(Grid());
    EXPECT_DOUBLE_EQ(landFraction.ComputeDiurnalMean(-17.5, DiurnalMeanSource::GridRowMean),
                     0.5 * (RowMean(0) + RowMean(1)));
}

TEST(LandFraction, RejectsMalformedGrid) {
    LandFractionGrid missingValues = Grid();
    missingValues.values.pop_back();
    EXPECT_THROW(LandFraction{missingValues}, std::invalid_argument);

    LandFractionGrid partialTurn = Grid();
    partialTurn.cmlWestDeg.back() = 350.0;
    EXPECT_THROW(LandFraction{partialTurn}, std::invalid_argument);

    LandFractionGrid descending = Grid();
    std::swap(descending.subLatitudeDeg.front(), descending.subLatitudeDeg.back());
    EXPECT_THROW(LandFraction{descending}, std::invalid_argument);
}

} // namespace
