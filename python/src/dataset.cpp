#include "earthshine/dataset.h"

#include <exception>

#include <nanobind/nanobind.h>
#include <nanobind/ndarray.h>
#include <nanobind/stl/filesystem.h>
#include <nanobind/stl/string_view.h>

#include "bindings.h"

namespace nb = nanobind;
using namespace nb::literals;

namespace earthshine::python {
namespace {

using ReadOnlyGrid = nb::ndarray<nb::numpy, const double, nb::ndim<2>>;

void RegisterParseError() {
    nb::register_exception_translator([](const std::exception_ptr& exception, void*) {
        try {
            std::rethrow_exception(exception);
        } catch (const ParseError& error) {
            nb::object errorType = nb::module_::import_("earthshine._errors").attr("ParseError");
            nb::object line = error.Line() ? nb::cast(*error.Line()) : nb::none();
            PyErr_SetObject(errorType.ptr(), errorType(error.what(), line).ptr());
        }
    });
}

void BindLandFractionGrid(nb::module_& module) {
    nb::class_<LandFractionGrid>(module, "LandFractionGrid")
        .def_prop_ro(
            "sub_latitude_deg",
            [](const LandFractionGrid& grid) { return ViewArray(grid.subLatitudeDeg); },
            nb::rv_policy::reference_internal)
        .def_prop_ro(
            "cml_west_deg", [](const LandFractionGrid& grid) { return ViewArray(grid.cmlWestDeg); },
            nb::rv_policy::reference_internal)
        .def_prop_ro(
            "values",
            [](const LandFractionGrid& grid) {
                return ReadOnlyGrid(grid.values.data(),
                                    {grid.subLatitudeDeg.size(), grid.cmlWestDeg.size()});
            },
            nb::rv_policy::reference_internal);
}

} // namespace

void BindDataset(nb::module_& module) {
    RegisterParseError();
    BindLandFractionGrid(module);

    nb::class_<Dataset>(module, "Dataset")
        .def_static("spring2008", &Dataset::Spring2008, nb::rv_policy::reference)
        .def_static("load", &Dataset::Load, "path"_a)
        .def_static("parse", &Dataset::Parse, "text"_a)
        .def("__len__", &Dataset::size)
        .def_prop_ro(
            "wavelength_um",
            [](const Dataset& dataset) { return ViewArray(dataset.WavelengthUm()); },
            nb::rv_policy::reference_internal)
        .def_prop_ro(
            "channel_width_um",
            [](const Dataset& dataset) { return ViewArray(dataset.ChannelWidthUm()); },
            nb::rv_policy::reference_internal)
        .def_prop_ro(
            "zero_phase_radiance",
            [](const Dataset& dataset) { return ViewArray(dataset.ZeroPhaseRadiance()); },
            nb::rv_policy::reference_internal)
        .def_prop_ro(
            "zero_phase_radiance_uncertainty",
            [](const Dataset& dataset) {
                return ViewArray(dataset.ZeroPhaseRadianceUncertainty());
            },
            nb::rv_policy::reference_internal)
        .def_prop_ro(
            "broadening", [](const Dataset& dataset) { return ViewArray(dataset.Broadening()); },
            nb::rv_policy::reference_internal)
        .def_prop_ro(
            "broadening_uncertainty",
            [](const Dataset& dataset) { return ViewArray(dataset.BroadeningUncertainty()); },
            nb::rv_policy::reference_internal)
        .def_prop_ro(
            "asymmetry", [](const Dataset& dataset) { return ViewArray(dataset.Asymmetry()); },
            nb::rv_policy::reference_internal)
        .def_prop_ro(
            "asymmetry_uncertainty",
            [](const Dataset& dataset) { return ViewArray(dataset.AsymmetryUncertainty()); },
            nb::rv_policy::reference_internal)
        .def_prop_ro(
            "diurnal_mean_relative_uncertainty",
            [](const Dataset& dataset) {
                return ViewArray(dataset.DiurnalMeanRelativeUncertainty());
            },
            nb::rv_policy::reference_internal)
        .def_prop_ro(
            "modulation", [](const Dataset& dataset) { return ViewArray(dataset.Modulation()); },
            nb::rv_policy::reference_internal)
        .def_prop_ro(
            "modulation_uncertainty",
            [](const Dataset& dataset) { return ViewArray(dataset.ModulationUncertainty()); },
            nb::rv_policy::reference_internal)
        .def_prop_ro(
            "relative_uncertainty",
            [](const Dataset& dataset) { return ViewArray(dataset.RelativeUncertainty()); },
            nb::rv_policy::reference_internal)
        .def_prop_ro("land_fractions", &Dataset::LandFractions, nb::rv_policy::reference_internal);
}

} // namespace earthshine::python
