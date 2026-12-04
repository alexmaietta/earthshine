#include "earthshine/integrate.h"

#include <algorithm>
#include <cstddef>
#include <functional>
#include <stdexcept>

namespace earthshine {
namespace {

void CheckSpectrum(const Spectrum& spectrum) {
    const bool sized = spectrum.widthUm.size() == spectrum.value.size() &&
                       spectrum.wavelengthUm.size() == spectrum.value.size();
    if (!sized) {
        throw std::invalid_argument("a spectrum needs one wavelength and width per value");
    }
}

void CheckResponseCurve(const ResponseCurve& curve) {
    const bool sized =
        curve.wavelengthUm.size() >= 2 && curve.wavelengthUm.size() == curve.response.size();
    const bool ascending = std::adjacent_find(curve.wavelengthUm.begin(), curve.wavelengthUm.end(),
                                              std::greater_equal<>()) == curve.wavelengthUm.end();
    if (!sized || !ascending) {
        throw std::invalid_argument(
            "a response curve needs at least two ascending wavelengths, one response each");
    }
}

double InterpolateResponse(const ResponseCurve& curve, double wavelengthUm) {
    const std::vector<double>& samplesUm = curve.wavelengthUm;
    const bool outside = wavelengthUm < samplesUm.front() || wavelengthUm > samplesUm.back();
    if (outside) {
        return 0.0;
    }

    const auto upper = std::upper_bound(samplesUm.begin(), samplesUm.end() - 1, wavelengthUm);
    const std::size_t lower = static_cast<std::size_t>(upper - samplesUm.begin()) - 1;
    const double fraction =
        (wavelengthUm - samplesUm[lower]) / (samplesUm[lower + 1] - samplesUm[lower]);
    return curve.response[lower] + fraction * (curve.response[lower + 1] - curve.response[lower]);
}

} // namespace

// Eq. 3
double IntegrateBand(const Spectrum& spectrum) {
    CheckSpectrum(spectrum);

    double sum = 0.0;
    for (std::size_t i = 0; i < spectrum.value.size(); ++i) {
        sum += spectrum.value[i] * spectrum.widthUm[i];
    }
    return sum;
}

// Sec. 5.3
double IntegrateBand(const Spectrum& spectrum, const ResponseCurve& responseCurve) {
    CheckSpectrum(spectrum);
    CheckResponseCurve(responseCurve);

    double sum = 0.0;
    for (std::size_t i = 0; i < spectrum.value.size(); ++i) {
        const double response = InterpolateResponse(responseCurve, spectrum.wavelengthUm[i]);
        sum += spectrum.value[i] * spectrum.widthUm[i] * response;
    }
    return sum;
}

} // namespace earthshine
