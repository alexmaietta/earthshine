#include "earthshine/model.h"

#include <nanobind/nanobind.h>

#include "bindings.h"

namespace nb = nanobind;
using namespace nb::literals;

namespace earthshine::python {

void BindModel(nb::module_& module) {
    nb::enum_<LightCurve>(module, "LightCurve")
        .value("FULL", LightCurve::Full)
        .value("DIURNAL_AVERAGE", LightCurve::DiurnalAverage)
        .value("SYMMETRIC_DIURNAL_AVERAGE", LightCurve::SymmetricDiurnalAverage);

    nb::class_<Options>(module, "Options")
        .def(
            "__init__",
            [](Options* options, LightCurve lightCurve, DiurnalMeanSource diurnalMean) {
                new (options) Options{lightCurve, diurnalMean};
            },
            "light_curve"_a = Options{}.lightCurve, "diurnal_mean"_a = Options{}.diurnalMean)
        .def_rw("light_curve", &Options::lightCurve)
        .def_rw("diurnal_mean", &Options::diurnalMean)
        .def("__repr__", [](const Options& options) {
            return nb::str("Options(light_curve={}, diurnal_mean={})")
                .format(options.lightCurve, options.diurnalMean);
        });

    nb::class_<Model>(module, "Model")
        .def(nb::init<>())
        .def(nb::init<const Dataset&>(), "dataset"_a)
        .def("check_validity", &Model::CheckValidity, "geometry"_a, "options"_a = Options{})
        .def("compute_radiance", &Model::ComputeRadiance, "geometry"_a, "options"_a = Options{})
        .def("compute_irradiance", &Model::ComputeIrradiance, "geometry"_a, "solid_angle_sr"_a,
             "options"_a = Options{});
}

} // namespace earthshine::python
