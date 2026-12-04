#include "earthshine/geometry.h"

#include <cmath>
#include <stdexcept>
#include <string>

namespace earthshine {
namespace {

constexpr double kFullTurnDeg = 360.0;

double Dot(const Vec3& a, const Vec3& b) {
    return a.x * b.x + a.y * b.y + a.z * b.z;
}

Vec3 Cross(const Vec3& a, const Vec3& b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

double Length(const Vec3& v) {
    return std::sqrt(Dot(v, v));
}

} // namespace

// Table 1, Fig. 3a
ObserverGeometry ComputeObserverGeometry(const Vec3& sunFromEarthKm,
                                         const Vec3& observerFromEarthKm) {
    const double distanceKm = Length(observerFromEarthKm);
    if (Length(sunFromEarthKm) == 0.0 || distanceKm == 0.0) {
        throw std::invalid_argument("the Sun and observer must both be away from Earth's centre");
    }

    const double phaseDeg =
        kRadToDeg * std::atan2(Length(Cross(sunFromEarthKm, observerFromEarthKm)),
                               Dot(sunFromEarthKm, observerFromEarthKm));
    const double eastLongitudeDeg =
        kRadToDeg * std::atan2(observerFromEarthKm.y, observerFromEarthKm.x);
    const double cmlWestDeg = std::fmod(kFullTurnDeg - eastLongitudeDeg, kFullTurnDeg);
    const double subLatitudeDeg =
        kRadToDeg *
        std::atan2(observerFromEarthKm.z, std::hypot(observerFromEarthKm.x, observerFromEarthKm.y));

    return {{phaseDeg, cmlWestDeg, subLatitudeDeg}, distanceKm};
}

// Eq. 2
double ComputeEarthSolidAngle(double distanceKm, double radiusKm) {
    if (radiusKm <= 0.0 || distanceKm < radiusKm) {
        throw std::invalid_argument("the observer must be outside Earth, got distance " +
                                    std::to_string(distanceKm) + " km and radius " +
                                    std::to_string(radiusKm) + " km");
    }

    const double sinHalfAngle = radiusKm / distanceKm;
    return 2.0 * kPi * (1.0 - std::sqrt(1.0 - sinHalfAngle * sinHalfAngle));
}

} // namespace earthshine
