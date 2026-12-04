#include "earthshine/dataset.h"

#include <algorithm>
#include <array>
#include <charconv>
#include <cmath>
#include <fstream>
#include <iterator>
#include <string>
#include <system_error>
#include <utility>

#include "earthshine/constants.h"
#include "earthshine/embedded_data.h"

namespace earthshine {
namespace {

// data file, Fig. 10a
constexpr std::string_view kGridHeading = "The 37 X 11 array of fL values:";
constexpr std::size_t kGridLatitudeCount = 11;
constexpr std::size_t kGridCmlCount = 37;
constexpr double kGridSouthernLatitudeDeg = -20.0;
constexpr double kGridLatitudeStepDeg = 5.0;
constexpr double kGridCmlStepDeg = 10.0;

// data file
constexpr std::string_view kChannelCountLabel = "Number of wavelengths=";
constexpr std::string_view kWavelengthRangeLabel = "Wavelength range (microns):";
constexpr double kWavelengthToleranceUm = 5e-7;

constexpr std::array<std::string_view, 11> kColumnNames = {
    "Wvl", "Ibar00", "dIbar00", "b", "db", "AL", "dAL", "dIbar/Ibar", "BL", "dBL", "dI/I"};

enum ColumnIndex : std::size_t {
    WavelengthColumn,
    ZeroPhaseRadianceColumn,
    ZeroPhaseRadianceUncertaintyColumn,
    BroadeningColumn,
    BroadeningUncertaintyColumn,
    AsymmetryColumn,
    AsymmetryUncertaintyColumn,
    DiurnalMeanRelativeUncertaintyColumn,
    ModulationColumn,
    ModulationUncertaintyColumn,
    RelativeUncertaintyColumn,
};

struct Line {
    std::size_t number;
    std::string_view text;
};

struct TableDeclaration {
    std::size_t channelCount;
    double firstWavelengthUm;
    double lastWavelengthUm;
};

std::string_view Trim(std::string_view text) {
    const std::size_t first = text.find_first_not_of(" \t");
    if (first == std::string_view::npos) {
        return {};
    }
    const std::size_t last = text.find_last_not_of(" \t");
    return text.substr(first, last - first + 1);
}

std::vector<Line> SplitLines(std::string_view text) {
    std::vector<Line> lines;
    std::size_t start = 0;
    while (start <= text.size()) {
        const std::size_t end = std::min(text.find('\n', start), text.size());
        std::string_view line = text.substr(start, end - start);
        if (!line.empty() && line.back() == '\r') {
            line.remove_suffix(1);
        }
        lines.push_back({lines.size() + 1, line});
        start = end + 1;
    }
    return lines;
}

std::vector<std::string_view> SplitWords(std::string_view text) {
    std::vector<std::string_view> words;
    for (std::string_view rest = Trim(text); !rest.empty();) {
        const std::size_t end = std::min(rest.find_first_of(" \t"), rest.size());
        words.push_back(rest.substr(0, end));
        rest = Trim(rest.substr(end));
    }
    return words;
}

double ParseNumber(std::string_view word, std::size_t lineNumber) {
    double value = 0.0;
    const char* end = word.data() + word.size();
    const auto [parsedEnd, error] = std::from_chars(word.data(), end, value);
    const bool valid = error == std::errc() && parsedEnd == end && std::isfinite(value);
    if (!valid) {
        throw ParseError(lineNumber, "\"" + std::string(word) + "\" is not a number");
    }
    return value;
}

std::size_t ParseCount(std::string_view word, std::size_t lineNumber) {
    std::size_t value = 0;
    const char* end = word.data() + word.size();
    const auto [parsedEnd, error] = std::from_chars(word.data(), end, value);
    if (error != std::errc() || parsedEnd != end) {
        throw ParseError(lineNumber, "\"" + std::string(word) + "\" is not a count");
    }
    return value;
}

std::vector<double> ParseNumbers(std::string_view text, std::size_t lineNumber) {
    std::vector<double> values;
    for (std::string_view word : SplitWords(text)) {
        values.push_back(ParseNumber(word, lineNumber));
    }
    return values;
}

std::size_t FindLine(const std::vector<Line>& lines, std::size_t from, std::string_view label) {
    for (std::size_t i = from; i < lines.size(); ++i) {
        if (Trim(lines[i].text).substr(0, label.size()) == label) {
            return i;
        }
    }
    throw ParseError("no line starts with \"" + std::string(label) + "\"");
}

std::vector<double> MakeAxis(double first, double step, std::size_t count) {
    std::vector<double> axis;
    for (std::size_t i = 0; i < count; ++i) {
        axis.push_back(first + step * static_cast<double>(i));
    }
    return axis;
}

void CheckGridRow(const Line& line, const std::vector<double>& values) {
    if (values.size() != kGridCmlCount) {
        throw ParseError(line.number, "expected " + std::to_string(kGridCmlCount) +
                                          " land fractions, found " +
                                          std::to_string(values.size()));
    }

    for (double value : values) {
        if (value < 0.0 || value > 1.0) {
            throw ParseError(line.number,
                             "land fraction " + std::to_string(value) + " is outside 0 to 1");
        }
    }

    if (values.front() != values.back()) {
        throw ParseError(line.number, "the 360 W land fraction differs from the 0 W one");
    }
}

LandFractionGrid ParseLandFractionGrid(const std::vector<Line>& lines, std::size_t firstRow) {
    LandFractionGrid grid;
    grid.subLatitudeDeg =
        MakeAxis(kGridSouthernLatitudeDeg, kGridLatitudeStepDeg, kGridLatitudeCount);
    grid.cmlWestDeg = MakeAxis(0.0, kGridCmlStepDeg, kGridCmlCount);

    for (std::size_t row = 0; row < kGridLatitudeCount; ++row) {
        if (firstRow + row >= lines.size()) {
            throw ParseError("the land fraction grid ends after " + std::to_string(row) + " rows");
        }
        const Line& line = lines[firstRow + row];
        const std::vector<double> values = ParseNumbers(line.text, line.number);
        CheckGridRow(line, values);
        grid.values.insert(grid.values.end(), values.begin(), values.end());
    }
    return grid;
}

TableDeclaration ParseTableDeclaration(const std::vector<Line>& lines, std::size_t countIndex) {
    const Line& countLine = lines[countIndex];
    const std::vector<std::string_view> countWords =
        SplitWords(Trim(countLine.text).substr(kChannelCountLabel.size()));
    if (countWords.size() != 1) {
        throw ParseError(countLine.number, "expected one wavelength count");
    }

    const Line& rangeLine = lines[FindLine(lines, countIndex, kWavelengthRangeLabel)];
    const std::vector<double> range =
        ParseNumbers(Trim(rangeLine.text).substr(kWavelengthRangeLabel.size()), rangeLine.number);
    if (range.size() != 2) {
        throw ParseError(rangeLine.number, "expected a first and last wavelength");
    }

    return {ParseCount(countWords.front(), countLine.number), range.front(), range.back()};
}

void CheckColumnNames(const Line& line) {
    const std::vector<std::string_view> words = SplitWords(line.text);
    const bool matches =
        std::equal(words.begin(), words.end(), kColumnNames.begin(), kColumnNames.end());
    if (!matches) {
        throw ParseError(line.number,
                         "expected columns Wvl Ibar00 dIbar00 b db AL dAL dIbar/Ibar BL dBL dI/I");
    }
}

std::vector<std::vector<double>> ParseCoefficientRows(const std::vector<Line>& lines,
                                                      std::size_t firstRow) {
    std::vector<std::vector<double>> columns(kColumnNames.size());
    for (std::size_t i = firstRow; i < lines.size(); ++i) {
        const Line& line = lines[i];
        if (Trim(line.text).empty()) {
            continue;
        }

        const std::vector<double> values = ParseNumbers(line.text, line.number);
        if (values.size() != kColumnNames.size()) {
            throw ParseError(line.number, "expected " + std::to_string(kColumnNames.size()) +
                                              " columns, found " + std::to_string(values.size()));
        }
        for (std::size_t column = 0; column < values.size(); ++column) {
            columns[column].push_back(values[column]);
        }
    }
    return columns;
}

void CheckCoefficients(const std::vector<std::vector<double>>& columns,
                       const TableDeclaration& declaration) {
    const std::vector<double>& wavelength = columns[WavelengthColumn];
    if (wavelength.empty() || wavelength.size() != declaration.channelCount) {
        throw ParseError("the header declares " + std::to_string(declaration.channelCount) +
                         " wavelengths, the table has " + std::to_string(wavelength.size()));
    }

    const bool spansRange =
        std::fabs(wavelength.front() - declaration.firstWavelengthUm) <= kWavelengthToleranceUm &&
        std::fabs(wavelength.back() - declaration.lastWavelengthUm) <= kWavelengthToleranceUm;
    if (!spansRange) {
        throw ParseError("the table does not span the declared wavelength range");
    }

    for (std::size_t i = 0; i < wavelength.size(); ++i) {
        const bool increasing =
            wavelength[i] > 0.0 && (i == 0 || wavelength[i] > wavelength[i - 1]);
        if (!increasing) {
            throw ParseError("wavelengths must be positive and increasing, channel " +
                             std::to_string(i) + " is not");
        }

        const double broadening = columns[BroadeningColumn][i];
        if (broadening < 0.0 || broadening >= 1.0) {
            throw ParseError("b must lie in [0, 1), channel " + std::to_string(i) + " has " +
                             std::to_string(broadening));
        }
    }
}

std::vector<double> ComputeChannelWidths(const std::vector<double>& wavelengthUm) {
    std::vector<double> widths;
    widths.reserve(wavelengthUm.size());
    for (double channelUm : wavelengthUm) {
        widths.push_back(kChannelSpacingPerUm * channelUm * channelUm);
    }
    return widths;
}

} // namespace

ParseError::ParseError(const std::string& message)
    : std::runtime_error("earthshine data: " + message) {}

ParseError::ParseError(std::size_t line, const std::string& message)
    : std::runtime_error("earthshine data line " + std::to_string(line) + ": " + message),
      m_line(line) {}

std::optional<std::size_t> ParseError::Line() const {
    return m_line;
}

const Dataset& Dataset::Spring2008() {
    static const Dataset dataset = Parse(detail::EmbeddedSpring2008Text());
    return dataset;
}

Dataset Dataset::Load(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    if (!file) {
        throw std::runtime_error("earthshine data: cannot open " + path.string());
    }
    return Parse(std::string(std::istreambuf_iterator<char>(file), {}));
}

Dataset Dataset::Parse(std::string_view text) {
    const std::vector<Line> lines = SplitLines(text);

    const std::size_t gridHeading = FindLine(lines, 0, kGridHeading);
    LandFractionGrid landFractions = ParseLandFractionGrid(lines, gridHeading + 1);

    const std::size_t countIndex = FindLine(lines, gridHeading, kChannelCountLabel);
    const TableDeclaration declaration = ParseTableDeclaration(lines, countIndex);

    const std::size_t columnHeading = FindLine(lines, countIndex, kColumnNames.front());
    CheckColumnNames(lines[columnHeading]);

    std::vector<std::vector<double>> columns = ParseCoefficientRows(lines, columnHeading + 1);
    CheckCoefficients(columns, declaration);

    return Dataset(std::move(columns), std::move(landFractions));
}

Dataset::Dataset(std::vector<std::vector<double>> columns, LandFractionGrid landFractions)
    : m_wavelengthUm(std::move(columns[WavelengthColumn])),
      m_channelWidthUm(ComputeChannelWidths(m_wavelengthUm)),
      m_zeroPhaseRadiance(std::move(columns[ZeroPhaseRadianceColumn])),
      m_zeroPhaseRadianceUncertainty(std::move(columns[ZeroPhaseRadianceUncertaintyColumn])),
      m_broadening(std::move(columns[BroadeningColumn])),
      m_broadeningUncertainty(std::move(columns[BroadeningUncertaintyColumn])),
      m_asymmetry(std::move(columns[AsymmetryColumn])),
      m_asymmetryUncertainty(std::move(columns[AsymmetryUncertaintyColumn])),
      m_diurnalMeanRelativeUncertainty(std::move(columns[DiurnalMeanRelativeUncertaintyColumn])),
      m_modulation(std::move(columns[ModulationColumn])),
      m_modulationUncertainty(std::move(columns[ModulationUncertaintyColumn])),
      m_relativeUncertainty(std::move(columns[RelativeUncertaintyColumn])),
      m_landFractions(std::move(landFractions)) {}

std::size_t Dataset::size() const {
    return m_wavelengthUm.size();
}

const std::vector<double>& Dataset::WavelengthUm() const {
    return m_wavelengthUm;
}

const std::vector<double>& Dataset::ChannelWidthUm() const {
    return m_channelWidthUm;
}

const std::vector<double>& Dataset::ZeroPhaseRadiance() const {
    return m_zeroPhaseRadiance;
}

const std::vector<double>& Dataset::ZeroPhaseRadianceUncertainty() const {
    return m_zeroPhaseRadianceUncertainty;
}

const std::vector<double>& Dataset::Broadening() const {
    return m_broadening;
}

const std::vector<double>& Dataset::BroadeningUncertainty() const {
    return m_broadeningUncertainty;
}

const std::vector<double>& Dataset::Asymmetry() const {
    return m_asymmetry;
}

const std::vector<double>& Dataset::AsymmetryUncertainty() const {
    return m_asymmetryUncertainty;
}

const std::vector<double>& Dataset::DiurnalMeanRelativeUncertainty() const {
    return m_diurnalMeanRelativeUncertainty;
}

const std::vector<double>& Dataset::Modulation() const {
    return m_modulation;
}

const std::vector<double>& Dataset::ModulationUncertainty() const {
    return m_modulationUncertainty;
}

const std::vector<double>& Dataset::RelativeUncertainty() const {
    return m_relativeUncertainty;
}

const LandFractionGrid& Dataset::LandFractions() const {
    return m_landFractions;
}

} // namespace earthshine
