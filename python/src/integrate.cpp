#include "earthshine/integrate.h"

#include <utility>
#include <vector>

#include <nanobind/nanobind.h>
#include <nanobind/stl/vector.h>

#include "bindings.h"

namespace nb = nanobind;
using namespace nb::literals;

namespace earthshine::python {

void BindIntegrate(nb::module_& module) {
    nb::class_<ResponseCurve>(module, "ResponseCurve")
        .def(
            "__init__",
            [](ResponseCurve* curve, std::vector<double> wavelengthUm,
               std::vector<double> response) {
                new (curve) ResponseCurve{std::move(wavelengthUm), std::move(response)};
            },
            "wavelength_um"_a, "response"_a)
        .def_prop_ro(
            "wavelength_um",
            [](const ResponseCurve& curve) { return ViewArray(curve.wavelengthUm); },
            nb::rv_policy::reference_internal)
        .def_prop_ro(
            "response", [](const ResponseCurve& curve) { return ViewArray(curve.response); },
            nb::rv_policy::reference_internal);

    module.def("integrate_band", nb::overload_cast<const Spectrum&>(&IntegrateBand), "spectrum"_a);
    module.def("integrate_band",
               nb::overload_cast<const Spectrum&, const ResponseCurve&>(&IntegrateBand),
               "spectrum"_a, "response_curve"_a);
}

} // namespace earthshine::python
