#include "earthshine/phase.h"

#include <nanobind/nanobind.h>

#include "bindings.h"

namespace nb = nanobind;
using namespace nb::literals;

namespace earthshine::python {

void BindPhase(nb::module_& module) {
    module.def("evaluate_double_henyey_greenstein", &EvaluateDoubleHenyeyGreenstein, "phase_rad"_a,
               "broadening"_a);
    module.def("evaluate_phase_curve", &EvaluatePhaseCurve, "phase_rad"_a, "broadening"_a);
}

} // namespace earthshine::python
