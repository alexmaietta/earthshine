#include "earthshine/phase.h"

#include <cmath>
#include <stdexcept>
#include <string>

namespace earthshine {
namespace {

constexpr double kLobeWeight = 0.5;
constexpr double kLobeExponent = 1.5;

} // namespace

// Sec. 5.1
double EvaluateDoubleHenyeyGreenstein(double phaseRad, double broadening) {
    if (broadening < 0.0 || broadening >= 1.0) {
        throw std::invalid_argument("the broadening coefficient must lie in [0, 1), got " +
                                    std::to_string(broadening));
    }

    const double cosPhase = std::cos(phaseRad);
    const double squared = broadening * broadening;
    const double weight = kLobeWeight * (1.0 - squared);
    const double backscatter =
        weight / std::pow(1.0 - 2.0 * broadening * cosPhase + squared, kLobeExponent);
    const double forwardScatter =
        weight / std::pow(1.0 + 2.0 * broadening * cosPhase + squared, kLobeExponent);
    return backscatter + forwardScatter;
}

// Eq. 5
double EvaluatePhaseCurve(double phaseRad, double broadening) {
    const double normalized = EvaluateDoubleHenyeyGreenstein(phaseRad, broadening) /
                              EvaluateDoubleHenyeyGreenstein(0.0, broadening);
    const double illuminatedFraction = 0.5 * (1.0 + std::cos(phaseRad));
    return normalized * illuminatedFraction;
}

} // namespace earthshine
