#pragma once

#include <cstdint>

namespace earthshine {

using ValidityFlags = std::uint8_t;

namespace validity {

constexpr ValidityFlags kValid = 0;
constexpr ValidityFlags kPhaseOutOfRange = 1u << 0;
constexpr ValidityFlags kSubLatitudeOutOfRange = 1u << 1;
constexpr ValidityFlags kSubLatitudeClampedToGrid = 1u << 2;

} // namespace validity

} // namespace earthshine
