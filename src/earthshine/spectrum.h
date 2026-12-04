#pragma once

#include <vector>

#include "earthshine/validity.h"

namespace earthshine {

struct Spectrum {
    std::vector<double> wavelengthUm;
    std::vector<double> widthUm;
    std::vector<double> value;
    std::vector<double> uncertainty;
    ValidityFlags flags = validity::kValid;
};

} // namespace earthshine
