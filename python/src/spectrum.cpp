#include "earthshine/spectrum.h"

#include <utility>
#include <vector>

#include <nanobind/nanobind.h>
#include <nanobind/stl/vector.h>

#include "bindings.h"

namespace nb = nanobind;
using namespace nb::literals;

namespace earthshine::python {

void BindSpectrum(nb::module_& module) {
    nb::class_<Spectrum>(module, "Spectrum")
        .def(
            "__init__",
            [](Spectrum* spectrum, std::vector<double> wavelengthUm, std::vector<double> widthUm,
               std::vector<double> value, std::vector<double> uncertainty, ValidityFlags flags) {
                new (spectrum) Spectrum{std::move(wavelengthUm), std::move(widthUm),
                                        std::move(value), std::move(uncertainty), flags};
            },
            "wavelength_um"_a, "width_um"_a, "value"_a, "uncertainty"_a = std::vector<double>{},
            "flags"_a = validity::kValid)
        .def("__len__", [](const Spectrum& spectrum) { return spectrum.value.size(); })
        .def_prop_ro(
            "wavelength_um",
            [](const Spectrum& spectrum) { return ViewArray(spectrum.wavelengthUm); },
            nb::rv_policy::reference_internal)
        .def_prop_ro(
            "width_um", [](const Spectrum& spectrum) { return ViewArray(spectrum.widthUm); },
            nb::rv_policy::reference_internal)
        .def_prop_ro(
            "value", [](const Spectrum& spectrum) { return ViewArray(spectrum.value); },
            nb::rv_policy::reference_internal)
        .def_prop_ro(
            "uncertainty", [](const Spectrum& spectrum) { return ViewArray(spectrum.uncertainty); },
            nb::rv_policy::reference_internal)
        .def_ro("flags", &Spectrum::flags);
}

} // namespace earthshine::python
