#include <cstddef>
#include <stdexcept>
#include <utility>
#include <vector>

#include <gtest/gtest.h>

#include "earthshine/constants.h"
#include "earthshine/dataset.h"
#include "earthshine/integrate.h"
#include "earthshine/land_fraction.h"
#include "earthshine/model.h"
#include "earthshine/phase.h"

namespace {

using earthshine::Dataset;
using earthshine::DiurnalMeanSource;
using earthshine::Geometry;
using earthshine::LightCurve;
using earthshine::Model;
using earthshine::Options;
using earthshine::Spectrum;
namespace validity = earthshine::validity;

constexpr double kRelativeTolerance = 1e-12;
constexpr double kZeroPhaseLatitudeDeg = 10.272677632167495;

const Model& SpringModel() {
    static const Model model;
    return model;
}

const Dataset& Data() {
    return Dataset::Spring2008();
}

Options WithLightCurve(LightCurve lightCurve) {
    Options options;
    options.lightCurve = lightCurve;
    return options;
}

TEST(ModelRadiance, CarriesThePublishedChannels) {
    const Spectrum spectrum = SpringModel().ComputeRadiance({20.0, 100.0, 5.0});
    EXPECT_EQ(spectrum.wavelengthUm, Data().WavelengthUm());
    EXPECT_EQ(spectrum.widthUm, Data().ChannelWidthUm());
    EXPECT_EQ(spectrum.value.size(), Data().size());
    EXPECT_EQ(spectrum.uncertainty.size(), Data().size());
}

TEST(ModelRadiance, DiurnalAverageAtZeroPhaseIsTheTabulatedRadiance) {
    const Spectrum spectrum = SpringModel().ComputeRadiance(
        {0.0, 0.0, kZeroPhaseLatitudeDeg}, WithLightCurve(LightCurve::DiurnalAverage));
    for (std::size_t i = 0; i < Data().size(); ++i) {
        const double expected = Data().ZeroPhaseRadiance()[i];
        EXPECT_NEAR(spectrum.value[i], expected, kRelativeTolerance * expected) << "channel " << i;
    }
}

TEST(ModelRadiance, SymmetricDiurnalAverageScalesThePhaseCurve) {
    constexpr double kPhaseDeg = 37.0;
    const Spectrum spectrum = SpringModel().ComputeRadiance(
        {kPhaseDeg, 0.0, 25.0}, WithLightCurve(LightCurve::SymmetricDiurnalAverage));
    for (std::size_t i = 0; i < Data().size(); ++i) {
        const double expected = Data().ZeroPhaseRadiance()[i] *
                                earthshine::EvaluatePhaseCurve(kPhaseDeg * earthshine::kDegToRad,
                                                               Data().Broadening()[i]);
        EXPECT_NEAR(spectrum.value[i], expected, kRelativeTolerance * expected) << "channel " << i;
    }
}

TEST(ModelRadiance, AsymmetryFollowsDiurnalLandFraction) {
    const Geometry geometry{20.0, 0.0, 25.0};
    const Spectrum average =
        SpringModel().ComputeRadiance(geometry, WithLightCurve(LightCurve::DiurnalAverage));
    const Spectrum symmetric = SpringModel().ComputeRadiance(
        geometry, WithLightCurve(LightCurve::SymmetricDiurnalAverage));

    const double landShift = 0.181 + 7.578e-4 * 25.0 + 1.1517e-5 * 625.0 - 0.190;
    for (std::size_t i = 0; i < Data().size(); ++i) {
        const double expected = symmetric.value[i] * (1.0 + Data().Asymmetry()[i] * landShift);
        EXPECT_NEAR(average.value[i], expected, kRelativeTolerance * expected) << "channel " << i;
    }
}

TEST(ModelRadiance, ModulationFollowsVisibleLandFraction) {
    const Geometry geometry{15.3, 38.2, 7.9};
    const Spectrum full = SpringModel().ComputeRadiance(geometry);
    const Spectrum average =
        SpringModel().ComputeRadiance(geometry, WithLightCurve(LightCurve::DiurnalAverage));

    const earthshine::LandFraction landFraction(Data().LandFractions());
    const double landShift =
        landFraction.Interpolate(geometry.cmlWestDeg, geometry.subLatitudeDeg) -
        landFraction.ComputeDiurnalMean(geometry.subLatitudeDeg, DiurnalMeanSource::Quadratic);
    for (std::size_t i = 0; i < Data().size(); ++i) {
        const double expected = average.value[i] * (1.0 + Data().Modulation()[i] * landShift);
        EXPECT_NEAR(full.value[i], expected, kRelativeTolerance * expected) << "channel " << i;
    }
}

TEST(ModelRadiance, MatchesThePythonPort) {
    const Spectrum spectrum = SpringModel().ComputeRadiance({15.3, 38.2, 7.9});
    const std::vector<std::pair<std::size_t, double>> expected = {
        {0, 0.48764522744173994},
        {378, 106.61985183028921},
        {582, 50.445160026651905},
        {732, 0.23088849119068733},
    };
    for (const auto& [channel, radiance] : expected) {
        EXPECT_NEAR(spectrum.value[channel], radiance, kRelativeTolerance * radiance)
            << "channel " << channel;
    }
    EXPECT_NEAR(earthshine::IntegrateBand(spectrum), 73.378244706139881, 1e-10);
}

TEST(ModelRadiance, UncertaintyFollowsTheLightCurve) {
    const Geometry geometry{30.0, 300.0, 0.0};
    const Spectrum full = SpringModel().ComputeRadiance(geometry);
    const Spectrum average =
        SpringModel().ComputeRadiance(geometry, WithLightCurve(LightCurve::DiurnalAverage));
    for (std::size_t i = 0; i < Data().size(); ++i) {
        EXPECT_DOUBLE_EQ(full.uncertainty[i], full.value[i] * Data().RelativeUncertainty()[i]);
        EXPECT_DOUBLE_EQ(average.uncertainty[i],
                         average.value[i] * Data().DiurnalMeanRelativeUncertainty()[i]);
    }
}

TEST(ModelValidity, InsideThePaperRange) {
    EXPECT_EQ(SpringModel().CheckValidity({59.9, 123.0, 7.9}), validity::kValid);
}

TEST(ModelValidity, PhaseAtOrBeyondSixtyDegrees) {
    EXPECT_EQ(SpringModel().CheckValidity({60.0, 0.0, 0.0}), validity::kPhaseOutOfRange);
    EXPECT_EQ(SpringModel().CheckValidity({120.0, 0.0, 0.0}), validity::kPhaseOutOfRange);
}

TEST(ModelValidity, LatitudeSouthOfTheGrid) {
    EXPECT_EQ(SpringModel().CheckValidity({10.0, 0.0, -25.0}), validity::kSubLatitudeClampedToGrid);
    EXPECT_EQ(SpringModel().CheckValidity({10.0, 0.0, -35.0}),
              validity::kSubLatitudeOutOfRange | validity::kSubLatitudeClampedToGrid);
}

TEST(ModelValidity, LatitudeNorthOfTheRange) {
    EXPECT_EQ(SpringModel().CheckValidity({10.0, 0.0, 35.0}),
              validity::kSubLatitudeOutOfRange | validity::kSubLatitudeClampedToGrid);
}

TEST(ModelValidity, ClampingOnlyCountsWhenTheGridIsUsed) {
    const Geometry geometry{10.0, 0.0, -25.0};
    Options quadratic = WithLightCurve(LightCurve::DiurnalAverage);
    EXPECT_EQ(SpringModel().CheckValidity(geometry, quadratic), validity::kValid);

    Options gridRowMean = quadratic;
    gridRowMean.diurnalMean = DiurnalMeanSource::GridRowMean;
    EXPECT_EQ(SpringModel().CheckValidity(geometry, gridRowMean),
              validity::kSubLatitudeClampedToGrid);
}

TEST(ModelValidity, SpectrumCarriesTheFlags) {
    const Geometry geometry{75.0, 0.0, -25.0};
    EXPECT_EQ(SpringModel().ComputeRadiance(geometry).flags, SpringModel().CheckValidity(geometry));
}

TEST(ModelIrradiance, ScalesRadianceBySolidAngle) {
    constexpr double kSolidAngleSr = 9.25e-4;
    const Geometry geometry{4.1, 174.6, -1.7};
    const Spectrum radiance = SpringModel().ComputeRadiance(geometry);
    const Spectrum irradiance = SpringModel().ComputeIrradiance(geometry, kSolidAngleSr);
    for (std::size_t i = 0; i < Data().size(); ++i) {
        EXPECT_DOUBLE_EQ(irradiance.value[i], radiance.value[i] * kSolidAngleSr);
        EXPECT_DOUBLE_EQ(irradiance.uncertainty[i], radiance.uncertainty[i] * kSolidAngleSr);
    }
}

TEST(ModelIrradiance, RejectsNonPositiveSolidAngle) {
    EXPECT_THROW(SpringModel().ComputeIrradiance({}, 0.0), std::invalid_argument);
    EXPECT_THROW(SpringModel().ComputeIrradiance({}, -1e-4), std::invalid_argument);
}

} // namespace
