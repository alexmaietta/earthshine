#include "earthshine/model.h"

#include <cstddef>
#include <stdexcept>
#include <string>

#include "earthshine/constants.h"
#include "earthshine/phase.h"

namespace earthshine {

Model::Model(const Dataset& dataset)
    : m_dataset(dataset), m_landFraction(m_dataset.LandFractions()) {}

ValidityFlags Model::CheckValidity(const Geometry& geometry, const Options& options) const {
    ValidityFlags flags = validity::kValid;
    if (geometry.phaseDeg >= kMaxPhaseDeg) {
        flags |= validity::kPhaseOutOfRange;
    }
    if (geometry.subLatitudeDeg < kMinSubLatitudeDeg ||
        geometry.subLatitudeDeg > kMaxSubLatitudeDeg) {
        flags |= validity::kSubLatitudeOutOfRange;
    }
    const bool usesLandFractionGrid = options.lightCurve == LightCurve::Full ||
                                      options.diurnalMean == DiurnalMeanSource::GridRowMean;
    if (usesLandFractionGrid && !m_landFraction.Covers(geometry.subLatitudeDeg)) {
        flags |= validity::kSubLatitudeClampedToGrid;
    }
    return flags;
}

// Eqs. 4 and 8
Spectrum Model::ComputeRadiance(const Geometry& geometry, const Options& options) const {
    const double diurnalMean =
        m_landFraction.ComputeDiurnalMean(geometry.subLatitudeDeg, options.diurnalMean);
    const double asymmetryShift = options.lightCurve == LightCurve::SymmetricDiurnalAverage
                                      ? 0.0
                                      : diurnalMean - LandFraction::kZeroPhaseDiurnalMean;
    const double modulationShift =
        options.lightCurve == LightCurve::Full
            ? m_landFraction.Interpolate(geometry.cmlWestDeg, geometry.subLatitudeDeg) - diurnalMean
            : 0.0;
    const std::vector<double>& relativeUncertainty =
        options.lightCurve == LightCurve::Full ? m_dataset.RelativeUncertainty()
                                               : m_dataset.DiurnalMeanRelativeUncertainty();

    Spectrum spectrum;
    spectrum.wavelengthUm = m_dataset.WavelengthUm();
    spectrum.widthUm = m_dataset.ChannelWidthUm();
    spectrum.flags = CheckValidity(geometry, options);

    const double phaseRad = geometry.phaseDeg * kDegToRad;
    for (std::size_t i = 0; i < m_dataset.size(); ++i) {
        const double radiance = m_dataset.ZeroPhaseRadiance()[i] *
                                EvaluatePhaseCurve(phaseRad, m_dataset.Broadening()[i]) *
                                (1.0 + m_dataset.Asymmetry()[i] * asymmetryShift) *
                                (1.0 + m_dataset.Modulation()[i] * modulationShift);
        spectrum.value.push_back(radiance);
        spectrum.uncertainty.push_back(radiance * relativeUncertainty[i]);
    }
    return spectrum;
}

// Eq. 2
Spectrum Model::ComputeIrradiance(const Geometry& geometry, double solidAngleSr,
                                  const Options& options) const {
    if (solidAngleSr <= 0.0) {
        throw std::invalid_argument("the solid angle must be positive, got " +
                                    std::to_string(solidAngleSr) + " sr");
    }

    Spectrum spectrum = ComputeRadiance(geometry, options);
    for (std::size_t i = 0; i < spectrum.value.size(); ++i) {
        spectrum.value[i] *= solidAngleSr;
        spectrum.uncertainty[i] *= solidAngleSr;
    }
    return spectrum;
}

} // namespace earthshine
