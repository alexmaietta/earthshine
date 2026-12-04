#include <cmath>
#include <stdexcept>

#include <gtest/gtest.h>

#include "earthshine/constants.h"
#include "earthshine/geometry.h"

namespace {

using earthshine::ComputeEarthSolidAngle;
using earthshine::ComputeObserverGeometry;
using earthshine::kPi;
using earthshine::ObserverGeometry;
using earthshine::Vec3;

constexpr double kAngleToleranceDeg = 1e-12;
constexpr double kMoonDistanceKm = 384400.0;
const Vec3 kSunFromEarthKm{1.496e8, 0.0, 0.0};

TEST(EarthSolidAngle, MatchesTheConeFormula) {
    constexpr double kRadiusKm = 6371.0;
    EXPECT_DOUBLE_EQ(ComputeEarthSolidAngle(2.0 * kRadiusKm, kRadiusKm),
                     2.0 * kPi * (1.0 - std::sqrt(0.75)));
}

TEST(EarthSolidAngle, ApproachesTheSmallAngleLimit) {
    const double ratio = earthshine::kDefaultEarthRadiusKm / kMoonDistanceKm;
    EXPECT_NEAR(ComputeEarthSolidAngle(kMoonDistanceKm), kPi * ratio * ratio,
                1e-4 * kPi * ratio * ratio);
}

TEST(EarthSolidAngle, IsAHemisphereAtTheSurface) {
    EXPECT_DOUBLE_EQ(ComputeEarthSolidAngle(earthshine::kDefaultEarthRadiusKm), 2.0 * kPi);
}

TEST(EarthSolidAngle, RejectsObserverInsideEarth) {
    EXPECT_THROW(ComputeEarthSolidAngle(1000.0), std::invalid_argument);
    EXPECT_THROW(ComputeEarthSolidAngle(kMoonDistanceKm, 0.0), std::invalid_argument);
}

TEST(ObserverGeometry, FullPhaseOverPrimeMeridian) {
    const ObserverGeometry observer =
        ComputeObserverGeometry(kSunFromEarthKm, {kMoonDistanceKm, 0.0, 0.0});
    EXPECT_NEAR(observer.geometry.phaseDeg, 0.0, kAngleToleranceDeg);
    EXPECT_NEAR(observer.geometry.cmlWestDeg, 0.0, kAngleToleranceDeg);
    EXPECT_NEAR(observer.geometry.subLatitudeDeg, 0.0, kAngleToleranceDeg);
    EXPECT_DOUBLE_EQ(observer.distanceKm, kMoonDistanceKm);
}

TEST(ObserverGeometry, LongitudeIsMeasuredWest) {
    EXPECT_NEAR(
        ComputeObserverGeometry(kSunFromEarthKm, {0.0, kMoonDistanceKm, 0.0}).geometry.cmlWestDeg,
        270.0, kAngleToleranceDeg);
    EXPECT_NEAR(
        ComputeObserverGeometry(kSunFromEarthKm, {0.0, -kMoonDistanceKm, 0.0}).geometry.cmlWestDeg,
        90.0, kAngleToleranceDeg);
    EXPECT_NEAR(
        ComputeObserverGeometry(kSunFromEarthKm, {-kMoonDistanceKm, 0.0, 0.0}).geometry.cmlWestDeg,
        180.0, kAngleToleranceDeg);
}

TEST(ObserverGeometry, PhaseIsTheSunEarthObserverAngle) {
    EXPECT_NEAR(
        ComputeObserverGeometry(kSunFromEarthKm, {0.0, kMoonDistanceKm, 0.0}).geometry.phaseDeg,
        90.0, kAngleToleranceDeg);
    EXPECT_NEAR(
        ComputeObserverGeometry(kSunFromEarthKm, {-kMoonDistanceKm, 0.0, 0.0}).geometry.phaseDeg,
        180.0, kAngleToleranceDeg);
}

TEST(ObserverGeometry, SubObserverLatitude) {
    EXPECT_NEAR(ComputeObserverGeometry(kSunFromEarthKm, {1.0, 0.0, 1.0}).geometry.subLatitudeDeg,
                45.0, kAngleToleranceDeg);
    EXPECT_NEAR(ComputeObserverGeometry(kSunFromEarthKm, {0.0, 1.0, -1.0}).geometry.subLatitudeDeg,
                -45.0, kAngleToleranceDeg);
}

TEST(ObserverGeometry, RejectsVectorsAtEarthsCentre) {
    EXPECT_THROW(ComputeObserverGeometry({}, {kMoonDistanceKm, 0.0, 0.0}), std::invalid_argument);
    EXPECT_THROW(ComputeObserverGeometry(kSunFromEarthKm, {}), std::invalid_argument);
}

} // namespace
