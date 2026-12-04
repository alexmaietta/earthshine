#pragma once

#include <vector>

#include "earthshine/dataset.h"

namespace earthshine {

enum class DiurnalMeanSource { Quadratic, GridRowMean };

class LandFraction {
  public:
    static constexpr double kZeroPhaseDiurnalMean = 0.190; // data file, Eq. 4

    explicit LandFraction(LandFractionGrid grid);

    double Interpolate(double cmlWestDeg, double subLatitudeDeg) const;
    double ComputeDiurnalMean(double subLatitudeDeg, DiurnalMeanSource source) const;
    bool Covers(double subLatitudeDeg) const;

  private:
    LandFractionGrid m_grid;
    std::vector<double> m_rowMeans;
};

} // namespace earthshine
