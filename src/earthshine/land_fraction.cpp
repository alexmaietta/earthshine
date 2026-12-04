#include "earthshine/land_fraction.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <functional>
#include <numeric>
#include <stdexcept>
#include <utility>

namespace earthshine {
namespace {

constexpr double kFullTurnDeg = 360.0;

// data file, Fig. 10b
constexpr double kQuadraticConstant = 0.181;
constexpr double kQuadraticLinearPerDeg = 7.578e-4;
constexpr double kQuadraticSquarePerDeg2 = 1.1517e-5;

struct Bracket {
    std::size_t lower;
    double fraction;
};

bool IsStrictlyAscending(const std::vector<double>& axis) {
    return std::adjacent_find(axis.begin(), axis.end(), std::greater_equal<>()) == axis.end();
}

void CheckGrid(const LandFractionGrid& grid) {
    const std::size_t rows = grid.subLatitudeDeg.size();
    const std::size_t columns = grid.cmlWestDeg.size();
    const bool sized = rows >= 2 && columns >= 2 && grid.values.size() == rows * columns;
    if (!sized) {
        throw std::invalid_argument(
            "a land fraction grid needs at least 2 x 2 nodes and one value per node");
    }

    const bool ascending =
        IsStrictlyAscending(grid.subLatitudeDeg) && IsStrictlyAscending(grid.cmlWestDeg);
    const bool fullTurn = grid.cmlWestDeg.front() == 0.0 && grid.cmlWestDeg.back() == kFullTurnDeg;
    if (!ascending || !fullTurn) {
        throw std::invalid_argument(
            "a land fraction grid needs ascending axes with CML running 0 to 360 W");
    }
}

std::vector<double> ComputeRowMeans(const LandFractionGrid& grid) {
    const std::size_t columns = grid.cmlWestDeg.size();
    const std::size_t distinctColumns = columns - 1;
    std::vector<double> means;
    for (std::size_t row = 0; row < grid.subLatitudeDeg.size(); ++row) {
        const auto first = grid.values.begin() + static_cast<std::ptrdiff_t>(row * columns);
        const auto last = first + static_cast<std::ptrdiff_t>(distinctColumns);
        means.push_back(std::accumulate(first, last, 0.0) / static_cast<double>(distinctColumns));
    }
    return means;
}

double WrapDegrees(double angleDeg) {
    const double wrappedDeg = std::fmod(angleDeg, kFullTurnDeg);
    return wrappedDeg < 0.0 ? wrappedDeg + kFullTurnDeg : wrappedDeg;
}

Bracket Locate(const std::vector<double>& axis, double value) {
    const double clamped = std::clamp(value, axis.front(), axis.back());
    const auto upper = std::upper_bound(axis.begin(), axis.end() - 1, clamped);
    const std::size_t lower = static_cast<std::size_t>(upper - axis.begin()) - 1;
    const double fraction = (clamped - axis[lower]) / (axis[lower + 1] - axis[lower]);
    return {lower, fraction};
}

} // namespace

LandFraction::LandFraction(LandFractionGrid grid) : m_grid(std::move(grid)) {
    CheckGrid(m_grid);
    m_rowMeans = ComputeRowMeans(m_grid);
}

// data file
double LandFraction::Interpolate(double cmlWestDeg, double subLatitudeDeg) const {
    const Bracket cml = Locate(m_grid.cmlWestDeg, WrapDegrees(cmlWestDeg));
    const Bracket latitude = Locate(m_grid.subLatitudeDeg, subLatitudeDeg);

    const std::vector<double>& values = m_grid.values;
    const std::size_t south = latitude.lower * m_grid.cmlWestDeg.size() + cml.lower;
    const std::size_t north = south + m_grid.cmlWestDeg.size();
    const double southValue = values[south] + cml.fraction * (values[south + 1] - values[south]);
    const double northValue = values[north] + cml.fraction * (values[north + 1] - values[north]);
    return southValue + latitude.fraction * (northValue - southValue);
}

double LandFraction::ComputeDiurnalMean(double subLatitudeDeg, DiurnalMeanSource source) const {
    if (source == DiurnalMeanSource::GridRowMean) {
        const Bracket latitude = Locate(m_grid.subLatitudeDeg, subLatitudeDeg);
        const double south = m_rowMeans[latitude.lower];
        return south + latitude.fraction * (m_rowMeans[latitude.lower + 1] - south);
    }

    return kQuadraticConstant + kQuadraticLinearPerDeg * subLatitudeDeg +
           kQuadraticSquarePerDeg2 * subLatitudeDeg * subLatitudeDeg;
}

bool LandFraction::Covers(double subLatitudeDeg) const {
    return subLatitudeDeg >= m_grid.subLatitudeDeg.front() &&
           subLatitudeDeg <= m_grid.subLatitudeDeg.back();
}

} // namespace earthshine
