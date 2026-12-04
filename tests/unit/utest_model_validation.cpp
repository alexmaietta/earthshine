#include <gtest/gtest.h>

#include "earthshine/integrate.h"
#include "earthshine/model.h"

namespace {

using earthshine::Geometry;
using earthshine::IntegrateBand;
using earthshine::LightCurve;
using earthshine::Model;
using earthshine::Options;

constexpr double kWToMw = 1000.0;
constexpr double kZeroPhaseLatitudeDeg = 10.272677632167495;

const Model& SpringModel() {
    static const Model model;
    return model;
}

// Sec. 6.2
TEST(ModelValidation, ZeroPhaseBandRadianceNearThePaper) {
    constexpr double kPaperWPerM2Sr = 77.0;
    constexpr double kPaperAgreement = 0.05;
    Options options;
    options.lightCurve = LightCurve::DiurnalAverage;
    const double bandWPerM2Sr =
        IntegrateBand(SpringModel().ComputeRadiance({0.0, 0.0, kZeroPhaseLatitudeDeg}, options));
    EXPECT_NEAR(bandWPerM2Sr, 74.72, 0.01);
    EXPECT_NEAR(bandWPerM2Sr, kPaperWPerM2Sr, kPaperAgreement * kPaperWPerM2Sr);
}

// Table 1, Fig. 6
TEST(ModelValidation, MarchEighthIrradianceSpansFigureSix) {
    constexpr double kMarch8SolidAngleSr = 9.25e-4;
    constexpr double kFigureLowMwPerM2 = 60.0;
    constexpr double kFigureHighMwPerM2 = 75.0;
    const Geometry pacific{4.1, 174.6, -1.7};
    const Geometry africa{4.1, 330.0, -1.7};

    const double pacificMwPerM2 =
        kWToMw * IntegrateBand(SpringModel().ComputeIrradiance(pacific, kMarch8SolidAngleSr));
    const double africaMwPerM2 =
        kWToMw * IntegrateBand(SpringModel().ComputeIrradiance(africa, kMarch8SolidAngleSr));

    EXPECT_NEAR(pacificMwPerM2, 64.016972, 1e-5);
    EXPECT_NEAR(africaMwPerM2, 71.405257, 1e-5);
    EXPECT_GT(pacificMwPerM2, kFigureLowMwPerM2);
    EXPECT_LT(africaMwPerM2, kFigureHighMwPerM2);
    EXPECT_GT(africaMwPerM2, pacificMwPerM2);
}

} // namespace
