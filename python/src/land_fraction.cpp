#include "earthshine/land_fraction.h"

#include <nanobind/nanobind.h>

#include "bindings.h"

namespace nb = nanobind;
using namespace nb::literals;

namespace earthshine::python {

void BindLandFraction(nb::module_& module) {
    nb::enum_<DiurnalMeanSource>(module, "DiurnalMeanSource")
        .value("QUADRATIC", DiurnalMeanSource::Quadratic)
        .value("GRID_ROW_MEAN", DiurnalMeanSource::GridRowMean);

    nb::class_<LandFraction>(module, "LandFraction")
        .def(nb::init<LandFractionGrid>(), "grid"_a)
        .def("interpolate", &LandFraction::Interpolate, "cml_west_deg"_a, "sub_latitude_deg"_a)
        .def("compute_diurnal_mean", &LandFraction::ComputeDiurnalMean, "sub_latitude_deg"_a,
             "source"_a)
        .def("covers", &LandFraction::Covers, "sub_latitude_deg"_a)
        .attr("ZERO_PHASE_DIURNAL_MEAN") = LandFraction::kZeroPhaseDiurnalMean;
}

} // namespace earthshine::python
