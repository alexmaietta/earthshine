#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <vector>

#include <gtest/gtest.h>

#include "earthshine/constants.h"
#include "earthshine/dataset.h"
#include "earthshine/phase.h"

namespace {

using earthshine::EvaluateDoubleHenyeyGreenstein;
using earthshine::EvaluatePhaseCurve;
using earthshine::SpectralPhaseCurve;

using earthshine::kDegToRad;
using earthshine::kPi;

const std::vector<double>& PublishedBroadening() {
    return earthshine::Dataset::Spring2008().Broadening();
}

TEST(PhaseCurve, UnityAtZeroPhase) {
    for (double broadening : PublishedBroadening()) {
        EXPECT_DOUBLE_EQ(EvaluatePhaseCurve(0.0, broadening), 1.0) << "b " << broadening;
    }
}

TEST(PhaseCurve, SymmetricInPhase) {
    constexpr double kBroadening = 0.3;
    for (int phaseDeg = 1; phaseDeg <= 180; phaseDeg += 7) {
        const double phaseRad = phaseDeg * kDegToRad;
        EXPECT_DOUBLE_EQ(EvaluatePhaseCurve(phaseRad, kBroadening),
                         EvaluatePhaseCurve(-phaseRad, kBroadening))
            << phaseDeg << " degrees";
    }
}

TEST(PhaseCurve, FallsWithPhaseForPublishedBroadening) {
    for (double broadening : PublishedBroadening()) {
        double previous = EvaluatePhaseCurve(0.0, broadening);
        for (int phaseDeg = 1; phaseDeg <= 180; ++phaseDeg) {
            const double current = EvaluatePhaseCurve(phaseDeg * kDegToRad, broadening);
            ASSERT_LT(current, previous) << "b " << broadening << " at " << phaseDeg << " degrees";
            previous = current;
        }
    }
}

TEST(PhaseCurve, IsotropicLobesGiveIlluminatedFraction) {
    for (int phaseDeg = 0; phaseDeg <= 180; phaseDeg += 15) {
        const double phaseRad = phaseDeg * kDegToRad;
        EXPECT_DOUBLE_EQ(EvaluateDoubleHenyeyGreenstein(phaseRad, 0.0), 1.0)
            << phaseDeg << " degrees";
        EXPECT_NEAR(EvaluatePhaseCurve(phaseRad, 0.0), 0.5 * (1.0 + std::cos(phaseRad)), 1e-15)
            << phaseDeg << " degrees";
    }
}

TEST(PhaseCurve, LobesMirrorAboutQuadrature) {
    constexpr double kBroadening = 0.25;
    for (int phaseDeg = 0; phaseDeg <= 90; phaseDeg += 10) {
        const double phaseRad = phaseDeg * kDegToRad;
        EXPECT_NEAR(EvaluateDoubleHenyeyGreenstein(phaseRad, kBroadening),
                    EvaluateDoubleHenyeyGreenstein(kPi - phaseRad, kBroadening), 1e-12)
            << phaseDeg << " degrees";
    }
}

TEST(PhaseCurve, MatchesIndependentValues) {
    EXPECT_NEAR(EvaluateDoubleHenyeyGreenstein(30.0 * kDegToRad, 0.3), 1.2790392259976551, 1e-14);
    EXPECT_NEAR(EvaluatePhaseCurve(30.0 * kDegToRad, 0.3), 0.77812699754161363, 1e-14);
    EXPECT_NEAR(EvaluatePhaseCurve(57.8 * kDegToRad, 0.25), 0.54794342636340687, 1e-14);
}

TEST(PhaseCurve, RejectsBroadeningOutsideRange) {
    EXPECT_THROW(EvaluateDoubleHenyeyGreenstein(0.0, -0.1), std::invalid_argument);
    EXPECT_THROW(EvaluateDoubleHenyeyGreenstein(0.0, 1.0), std::invalid_argument);
}

TEST(SpectralPhaseCurve, MatchesThePerChannelPhaseCurve) {
    const SpectralPhaseCurve phaseCurve(PublishedBroadening());
    for (int phaseDeg = 0; phaseDeg <= 60; phaseDeg += 15) {
        const double phaseRad = phaseDeg * kDegToRad;
        const std::vector<double> values = phaseCurve.Evaluate(phaseRad);
        ASSERT_EQ(values.size(), PublishedBroadening().size());
        for (std::size_t i = 0; i < values.size(); ++i) {
            EXPECT_DOUBLE_EQ(values[i], EvaluatePhaseCurve(phaseRad, PublishedBroadening()[i]))
                << "channel " << i << " at " << phaseDeg << " degrees";
        }
    }
}

TEST(SpectralPhaseCurve, RejectsBroadeningOutsideRange) {
    EXPECT_THROW(SpectralPhaseCurve({0.2, 1.0}), std::invalid_argument);
}

} // namespace
