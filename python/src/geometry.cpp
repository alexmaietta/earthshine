#include "earthshine/geometry.h"

#include <array>

#include <nanobind/nanobind.h>
#include <nanobind/stl/array.h>

#include "bindings.h"

namespace nb = nanobind;
using namespace nb::literals;

namespace earthshine::python {

void BindGeometry(nb::module_& module) {
    nb::class_<Geometry>(module, "Geometry")
        .def(
            "__init__",
            [](Geometry* geometry, double phaseDeg, double cmlWestDeg, double subLatitudeDeg) {
                new (geometry) Geometry{phaseDeg, cmlWestDeg, subLatitudeDeg};
            },
            "phase_deg"_a = Geometry{}.phaseDeg, "cml_west_deg"_a = Geometry{}.cmlWestDeg,
            "sub_latitude_deg"_a = Geometry{}.subLatitudeDeg)
        .def_rw("phase_deg", &Geometry::phaseDeg)
        .def_rw("cml_west_deg", &Geometry::cmlWestDeg)
        .def_rw("sub_latitude_deg", &Geometry::subLatitudeDeg)
        .def("__repr__", [](const Geometry& geometry) {
            return nb::str("Geometry(phase_deg={!r}, cml_west_deg={!r}, sub_latitude_deg={!r})")
                .format(geometry.phaseDeg, geometry.cmlWestDeg, geometry.subLatitudeDeg);
        });

    nb::class_<ObserverGeometry>(module, "ObserverGeometry")
        .def_ro("geometry", &ObserverGeometry::geometry)
        .def_ro("distance_km", &ObserverGeometry::distanceKm)
        .def("__repr__", [](const ObserverGeometry& observer) {
            return nb::str("ObserverGeometry(geometry={!r}, distance_km={!r})")
                .format(observer.geometry, observer.distanceKm);
        });

    module.def(
        "compute_observer_geometry",
        [](const std::array<double, 3>& sunFromEarthKm,
           const std::array<double, 3>& observerFromEarthKm) {
            return ComputeObserverGeometry(
                {sunFromEarthKm[0], sunFromEarthKm[1], sunFromEarthKm[2]},
                {observerFromEarthKm[0], observerFromEarthKm[1], observerFromEarthKm[2]});
        },
        "sun_from_earth_km"_a, "observer_from_earth_km"_a);
    module.def("compute_earth_solid_angle", &ComputeEarthSolidAngle, "distance_km"_a,
               "radius_km"_a = kDefaultEarthRadiusKm);
}

} // namespace earthshine::python
