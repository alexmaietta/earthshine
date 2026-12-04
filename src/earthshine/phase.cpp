#include "earthshine/phase.h"

#include <cmath>
#include <cstddef>
#include <stdexcept>
#include <string>
#include <utility>

namespace earthshine {
namespace {

constexpr double kLobeWeight = 0.5;
constexpr double kLobeExponent = 1.5;

void CheckBroadening(double broadening) {
    if (broadening < 0.0 || broadening >= 1.0) {
        throw std::invalid_argument("the broadening coefficient must lie in [0, 1), got " +
                                    std::to_string(broadening));
    }
}

// Sec. 5.1
double SumLobes(double cosPhase, double broadening) {
    const double squared = broadening * broadening;
    const double weight = kLobeWeight * (1.0 - squared);
    const double backscatter =
        weight / std::pow(1.0 - 2.0 * broadening * cosPhase + squared, kLobeExponent);
    const double forwardScatter =
        weight / std::pow(1.0 + 2.0 * broadening * cosPhase + squared, kLobeExponent);
    return backscatter + forwardScatter;
}

} // namespace

double EvaluateDoubleHenyeyGreenstein(double phaseRad, double broadening) {
    CheckBroadening(broadening);
    return SumLobes(std::cos(phaseRad), broadening);
}

// Eq. 5
double EvaluatePhaseCurve(double phaseRad, double broadening) {
    const double normalized = EvaluateDoubleHenyeyGreenstein(phaseRad, broadening) /
                              EvaluateDoubleHenyeyGreenstein(0.0, broadening);
    const double illuminatedFraction = 0.5 * (1.0 + std::cos(phaseRad));
    return normalized * illuminatedFraction;
}

SpectralPhaseCurve::SpectralPhaseCurve(std::vector<double> broadening)
    : m_broadening(std::move(broadening)) {
    m_zeroPhaseLobes.reserve(m_broadening.size());
    for (double channelBroadening : m_broadening) {
        m_zeroPhaseLobes.push_back(EvaluateDoubleHenyeyGreenstein(0.0, channelBroadening));
    }
}

// Eq. 5
std::vector<double> SpectralPhaseCurve::Evaluate(double phaseRad) const {
    const double cosPhase = std::cos(phaseRad);
    const double illuminatedFraction = 0.5 * (1.0 + cosPhase);

    std::vector<double> values;
    values.reserve(m_broadening.size());
    for (std::size_t i = 0; i < m_broadening.size(); ++i) {
        const double normalized = SumLobes(cosPhase, m_broadening[i]) / m_zeroPhaseLobes[i];
        values.push_back(normalized * illuminatedFraction);
    }
    return values;
}

} // namespace earthshine
