#pragma once

#include "earthshine/dataset.h"
#include "earthshine/geometry.h"
#include "earthshine/land_fraction.h"
#include "earthshine/phase.h"
#include "earthshine/spectrum.h"
#include "earthshine/validity.h"

namespace earthshine {

enum class LightCurve {
    Full,                   // Eq. 8
    DiurnalAverage,         // Eq. 4
    SymmetricDiurnalAverage // Sec. 6.1
};

struct Options {
    LightCurve lightCurve = LightCurve::Full;
    DiurnalMeanSource diurnalMean = DiurnalMeanSource::Quadratic;
};

class Model {
  public:
    explicit Model(const Dataset& dataset = Dataset::Spring2008());

    ValidityFlags CheckValidity(const Geometry& geometry, const Options& options = {}) const;

    Spectrum ComputeRadiance(const Geometry& geometry, const Options& options = {}) const;

    Spectrum ComputeIrradiance(const Geometry& geometry, double solidAngleSr,
                               const Options& options = {}) const;

  private:
    Dataset m_dataset;
    LandFraction m_landFraction;
    SpectralPhaseCurve m_phaseCurve;
};

} // namespace earthshine
