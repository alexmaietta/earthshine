#pragma once

#include <vector>

#include "earthshine/spectrum.h"

namespace earthshine {

struct ResponseCurve {
    std::vector<double> wavelengthUm;
    std::vector<double> response;
};

// Eq. 3
double IntegrateBand(const Spectrum& spectrum);

// Sec. 5.3
double IntegrateBand(const Spectrum& spectrum, const ResponseCurve& responseCurve);

} // namespace earthshine
