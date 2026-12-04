#pragma once

#include <vector>

namespace earthshine {

double EvaluateDoubleHenyeyGreenstein(double phaseRad, double broadening);

double EvaluatePhaseCurve(double phaseRad, double broadening);

class SpectralPhaseCurve {
  public:
    explicit SpectralPhaseCurve(std::vector<double> broadening);

    std::vector<double> Evaluate(double phaseRad) const;

  private:
    std::vector<double> m_broadening;
    std::vector<double> m_zeroPhaseLobes;
};

} // namespace earthshine
