#include "earthshine/phase.h"

#include <vector>

#include <nanobind/nanobind.h>
#include <nanobind/stl/vector.h>

#include "bindings.h"

namespace nb = nanobind;
using namespace nb::literals;

namespace earthshine::python {

void BindPhase(nb::module_& module) {
    module.def("evaluate_double_henyey_greenstein", &EvaluateDoubleHenyeyGreenstein, "phase_rad"_a,
               "broadening"_a);
    module.def("evaluate_phase_curve", &EvaluatePhaseCurve, "phase_rad"_a, "broadening"_a);

    nb::class_<SpectralPhaseCurve>(module, "SpectralPhaseCurve")
        .def(nb::init<std::vector<double>>(), "broadening"_a)
        .def(
            "evaluate",
            [](const SpectralPhaseCurve& phaseCurve, double phaseRad) {
                return MoveArray(phaseCurve.Evaluate(phaseRad));
            },
            "phase_rad"_a);
}

} // namespace earthshine::python
