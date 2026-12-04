#pragma once

namespace earthshine {

constexpr double kPi = 3.14159265358979323846;
constexpr double kDegToRad = kPi / 180.0;
constexpr double kRadToDeg = 180.0 / kPi;

constexpr double kMaxPhaseDeg = 60.0;        // Sec. 5
constexpr double kMinSubLatitudeDeg = -30.0; // Sec. 7
constexpr double kMaxSubLatitudeDeg = 30.0;  // Sec. 7

constexpr double kChannelSpacingPerUm = 0.004; // data file, Sec. 3

constexpr double kDefaultEarthRadiusKm = 6371.0;

} // namespace earthshine
