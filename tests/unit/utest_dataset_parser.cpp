#include <algorithm>
#include <cstddef>
#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "earthshine/dataset.h"
#include "earthshine/embedded_data.h"

namespace {

using earthshine::Dataset;
using earthshine::ParseError;

constexpr std::size_t kChannelCount = 733;
constexpr std::size_t kGridLatitudeCount = 11;
constexpr std::size_t kGridCmlCount = 37;
constexpr std::string_view kGridHeading = "The 37 X 11 array of fL values:";

std::string SpringText() {
    return std::string(earthshine::detail::EmbeddedSpring2008Text());
}

std::string ReplaceOnce(std::string text, const std::string& from, const std::string& to) {
    const std::size_t at = text.find(from);
    if (at == std::string::npos || text.find(from, at + 1) != std::string::npos) {
        throw std::invalid_argument("\"" + from + "\" is not unique in the data file");
    }
    return text.replace(at, from.size(), to);
}

std::size_t FindLineNumber(const std::string& text, const std::string& needle) {
    const std::size_t at = text.find(needle);
    if (at == std::string::npos) {
        throw std::invalid_argument("\"" + needle + "\" is not in the data file");
    }
    const auto end = text.begin() + static_cast<std::ptrdiff_t>(at);
    return 1 + static_cast<std::size_t>(std::count(text.begin(), end, '\n'));
}

ParseError CatchParseError(const std::string& text) {
    try {
        Dataset::Parse(text);
    } catch (const ParseError& error) {
        return error;
    }
    throw std::logic_error("expected a ParseError");
}

double GridValue(const Dataset& dataset, std::size_t row, std::size_t col) {
    return dataset.LandFractions().values[row * kGridCmlCount + col];
}

TEST(Dataset, HasEveryChannel) {
    const Dataset& d = Dataset::Spring2008();
    EXPECT_EQ(d.size(), kChannelCount);
    for (const auto* column :
         {&d.WavelengthUm(), &d.ChannelWidthUm(), &d.ZeroPhaseRadiance(),
          &d.ZeroPhaseRadianceUncertainty(), &d.Broadening(), &d.BroadeningUncertainty(),
          &d.Asymmetry(), &d.AsymmetryUncertainty(), &d.DiurnalMeanRelativeUncertainty(),
          &d.Modulation(), &d.ModulationUncertainty(), &d.RelativeUncertainty()}) {
        EXPECT_EQ(column->size(), kChannelCount);
    }
}

TEST(Dataset, FirstRow) {
    const Dataset& d = Dataset::Spring2008();
    EXPECT_DOUBLE_EQ(d.WavelengthUm().front(), 0.300300);
    EXPECT_DOUBLE_EQ(d.ZeroPhaseRadiance().front(), 0.5278);
    EXPECT_DOUBLE_EQ(d.ZeroPhaseRadianceUncertainty().front(), 0.0122);
    EXPECT_DOUBLE_EQ(d.Broadening().front(), 0.3215);
    EXPECT_DOUBLE_EQ(d.BroadeningUncertainty().front(), 0.0116);
    EXPECT_DOUBLE_EQ(d.Asymmetry().front(), 0.0953);
    EXPECT_DOUBLE_EQ(d.AsymmetryUncertainty().front(), 1.0055);
    EXPECT_DOUBLE_EQ(d.DiurnalMeanRelativeUncertainty().front(), 0.0195);
    EXPECT_DOUBLE_EQ(d.Modulation().front(), 0.0);
    EXPECT_DOUBLE_EQ(d.ModulationUncertainty().front(), 0.0);
    EXPECT_DOUBLE_EQ(d.RelativeUncertainty().front(), 0.0240);
}

TEST(Dataset, LastRow) {
    const Dataset& d = Dataset::Spring2008();
    EXPECT_DOUBLE_EQ(d.WavelengthUm().back(), 2.487562);
    EXPECT_DOUBLE_EQ(d.ZeroPhaseRadiance().back(), 0.2396);
    EXPECT_DOUBLE_EQ(d.ZeroPhaseRadianceUncertainty().back(), 0.0054);
    EXPECT_DOUBLE_EQ(d.Broadening().back(), 0.1860);
    EXPECT_DOUBLE_EQ(d.BroadeningUncertainty().back(), 0.0209);
    EXPECT_DOUBLE_EQ(d.Asymmetry().back(), 0.1964);
    EXPECT_DOUBLE_EQ(d.AsymmetryUncertainty().back(), 1.0065);
    EXPECT_DOUBLE_EQ(d.DiurnalMeanRelativeUncertainty().back(), 0.0625);
    EXPECT_DOUBLE_EQ(d.Modulation().back(), 0.0);
    EXPECT_DOUBLE_EQ(d.ModulationUncertainty().back(), 0.0);
    EXPECT_DOUBLE_EQ(d.RelativeUncertainty().back(), 0.2532);
}

TEST(Dataset, ChannelsAreFortyWavenumbersApart) {
    constexpr double kSpacingPerUm = 0.004;
    constexpr double kRoundingPerUm = 1e-5;
    const std::vector<double>& wavelength = Dataset::Spring2008().WavelengthUm();
    for (std::size_t i = 1; i < wavelength.size(); ++i) {
        EXPECT_NEAR(1.0 / wavelength[i - 1] - 1.0 / wavelength[i], kSpacingPerUm, kRoundingPerUm)
            << "channel " << i;
    }
}

TEST(Dataset, ChannelWidthIsFortyWavenumbers) {
    const Dataset& d = Dataset::Spring2008();
    for (std::size_t i = 0; i < d.size(); ++i) {
        const double wavelengthUm = d.WavelengthUm()[i];
        EXPECT_DOUBLE_EQ(d.ChannelWidthUm()[i], 0.004 * wavelengthUm * wavelengthUm)
            << "channel " << i;
    }
}

TEST(Dataset, BandIntegratedZeroPhaseRadiance) {
    constexpr double kExpectedWPerM2Sr = 74.72;
    constexpr double kTolerance = 0.01;
    const Dataset& d = Dataset::Spring2008();
    double sum = 0.0;
    for (std::size_t i = 0; i < d.size(); ++i) {
        sum += d.ZeroPhaseRadiance()[i] * d.ChannelWidthUm()[i];
    }
    EXPECT_NEAR(sum, kExpectedWPerM2Sr, kTolerance);
}

TEST(Dataset, UndeterminedCoefficients) {
    const Dataset& d = Dataset::Spring2008();
    const auto countZeros = [](const std::vector<double>& column) {
        return std::count(column.begin(), column.end(), 0.0);
    };
    EXPECT_EQ(countZeros(d.Asymmetry()), 56);
    EXPECT_EQ(countZeros(d.Modulation()), 390);
}

TEST(Dataset, LandFractionGridLayout) {
    const earthshine::LandFractionGrid& grid = Dataset::Spring2008().LandFractions();
    ASSERT_EQ(grid.subLatitudeDeg.size(), kGridLatitudeCount);
    ASSERT_EQ(grid.cmlWestDeg.size(), kGridCmlCount);
    ASSERT_EQ(grid.values.size(), kGridLatitudeCount * kGridCmlCount);
    EXPECT_DOUBLE_EQ(grid.subLatitudeDeg.front(), -20.0);
    EXPECT_DOUBLE_EQ(grid.subLatitudeDeg.back(), 30.0);
    EXPECT_DOUBLE_EQ(grid.cmlWestDeg.front(), 0.0);
    EXPECT_DOUBLE_EQ(grid.cmlWestDeg.back(), 360.0);
}

TEST(Dataset, LandFractionGridCorners) {
    const Dataset& d = Dataset::Spring2008();
    EXPECT_DOUBLE_EQ(GridValue(d, 0, 0), 0.28101);
    EXPECT_DOUBLE_EQ(GridValue(d, 0, 1), 0.26825);
    EXPECT_DOUBLE_EQ(GridValue(d, 0, 35), 0.29178);
    EXPECT_DOUBLE_EQ(GridValue(d, 10, 0), 0.25195);
    EXPECT_DOUBLE_EQ(GridValue(d, 10, 1), 0.24449);
}

TEST(Dataset, LandFractionGridIsPeriodic) {
    const Dataset& d = Dataset::Spring2008();
    for (std::size_t row = 0; row < kGridLatitudeCount; ++row) {
        EXPECT_DOUBLE_EQ(GridValue(d, row, 0), GridValue(d, row, kGridCmlCount - 1))
            << "row " << row;
    }
}

TEST(Dataset, LandFractionRowsRunSouthToNorth) {
    constexpr double kRowMeanTolerance = 0.01;
    const Dataset& d = Dataset::Spring2008();
    const std::vector<double>& subLatitudeDeg = d.LandFractions().subLatitudeDeg;
    for (std::size_t row = 0; row < kGridLatitudeCount; ++row) {
        double sum = 0.0;
        for (std::size_t col = 0; col + 1 < kGridCmlCount; ++col) {
            sum += GridValue(d, row, col);
        }
        const double latitudeDeg = subLatitudeDeg[row];
        const double quadratic =
            0.181 + 7.578e-4 * latitudeDeg + 1.1517e-5 * latitudeDeg * latitudeDeg;
        EXPECT_NEAR(sum / static_cast<double>(kGridCmlCount - 1), quadratic, kRowMeanTolerance)
            << "row " << row;
    }
}

TEST(Dataset, LoadMatchesEmbedded) {
    const Dataset loaded = Dataset::Load(EARTHSHINE_SOURCE_DIR "/data/earthshine_spring.txt");
    const Dataset& embedded = Dataset::Spring2008();
    EXPECT_EQ(loaded.WavelengthUm(), embedded.WavelengthUm());
    EXPECT_EQ(loaded.ZeroPhaseRadiance(), embedded.ZeroPhaseRadiance());
    EXPECT_EQ(loaded.RelativeUncertainty(), embedded.RelativeUncertainty());
    EXPECT_EQ(loaded.LandFractions().values, embedded.LandFractions().values);
}

TEST(Dataset, WindowsLineEndings) {
    std::string text;
    for (char c : SpringText()) {
        if (c == '\n') {
            text += '\r';
        }
        text += c;
    }
    const Dataset parsed = Dataset::Parse(text);
    EXPECT_EQ(parsed.WavelengthUm(), Dataset::Spring2008().WavelengthUm());
    EXPECT_EQ(parsed.LandFractions().values, Dataset::Spring2008().LandFractions().values);
}

TEST(Dataset, MissingFile) {
    EXPECT_THROW(Dataset::Load(EARTHSHINE_SOURCE_DIR "/data/no_such_file.txt"), std::runtime_error);
}

TEST(Dataset, EmptyText) {
    EXPECT_EQ(CatchParseError("").Line(), std::nullopt);
}

TEST(Dataset, NotANumber) {
    const std::string text = SpringText();
    const std::string broken = ReplaceOnce(text, "0.5278   0.0122", "0.5278   abc");
    EXPECT_EQ(CatchParseError(broken).Line(), FindLineNumber(text, "0.5278   0.0122"));
}

TEST(Dataset, TruncatedGrid) {
    const std::string text = SpringText();
    const std::size_t heading = text.find(kGridHeading);
    ASSERT_NE(heading, std::string::npos);
    constexpr int kRowsKept = 3;
    std::size_t end = heading;
    for (int line = 0; line <= kRowsKept; ++line) {
        end = text.find('\n', end + 1);
    }
    EXPECT_EQ(CatchParseError(text.substr(0, end)).Line(), std::nullopt);
}

TEST(Dataset, ShortGridRow) {
    const std::string text = SpringText();
    const std::string broken = ReplaceOnce(text, "0.29178  0.28101\n", "0.29178\n");
    EXPECT_EQ(CatchParseError(broken).Line(), FindLineNumber(text, "0.29178  0.28101\n"));
}

TEST(Dataset, BrokenGridSeam) {
    const std::string text = SpringText();
    const std::string broken = ReplaceOnce(text, "0.29178  0.28101\n", "0.29178  0.28100\n");
    EXPECT_EQ(CatchParseError(broken).Line(), FindLineNumber(text, "0.29178  0.28101\n"));
}

TEST(Dataset, LandFractionAboveOne) {
    const std::string text = SpringText();
    const std::string broken = ReplaceOnce(text, "0.28101  0.26825", "1.28101  0.26825");
    EXPECT_EQ(CatchParseError(broken).Line(), FindLineNumber(text, "0.28101  0.26825"));
}

TEST(Dataset, WrongColumns) {
    const std::string text = SpringText();
    const std::string broken = ReplaceOnce(text, "dAL   dIbar/Ibar   BL", "dAL   dIbarIbar   BL");
    EXPECT_EQ(CatchParseError(broken).Line(), FindLineNumber(text, "dAL   dIbar/Ibar   BL"));
}

TEST(Dataset, ShortCoefficientRow) {
    const std::string text = SpringText();
    const std::string broken = ReplaceOnce(text, "0.2396   0.0054   0.1860", "0.2396   0.1860");
    EXPECT_EQ(CatchParseError(broken).Line(), FindLineNumber(text, "0.2396   0.0054   0.1860"));
}

TEST(Dataset, MissingChannel) {
    const std::string text = SpringText();
    const std::size_t last = text.rfind(" 2.487562");
    ASSERT_NE(last, std::string::npos);
    EXPECT_EQ(CatchParseError(text.substr(0, last)).Line(), std::nullopt);
}

TEST(Dataset, WavelengthsOutOfOrder) {
    const std::string broken = ReplaceOnce(SpringText(), "\n 0.300661 ", "\n 0.300200 ");
    EXPECT_EQ(CatchParseError(broken).Line(), std::nullopt);
}

TEST(Dataset, BroadeningOutsideRange) {
    const std::string broken =
        ReplaceOnce(SpringText(), "0.5278   0.0122   0.3215", "0.5278   0.0122   1.3215");
    EXPECT_EQ(CatchParseError(broken).Line(), std::nullopt);
}

} // namespace
