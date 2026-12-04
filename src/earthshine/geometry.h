#pragma once

#include "earthshine/constants.h"

namespace earthshine {

// Table 1, Fig. 3a
struct Geometry {
    double phaseDeg = 0.0;
    double cmlWestDeg = 0.0;
    double subLatitudeDeg = 0.0;
};

struct Vec3 {
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
};

struct ObserverGeometry {
    Geometry geometry;
    double distanceKm = 0.0;
};

ObserverGeometry ComputeObserverGeometry(const Vec3& sunFromEarthKm,
                                         const Vec3& observerFromEarthKm);

// Eq. 2
double ComputeEarthSolidAngle(double distanceKm, double radiusKm = kDefaultEarthRadiusKm);

} // namespace earthshine
