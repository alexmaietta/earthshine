#include <nanobind/nanobind.h>

#include "bindings.h"
#include "earthshine/constants.h"
#include "earthshine/validity.h"
#include "earthshine/version.h"

namespace nb = nanobind;

namespace earthshine::python {

void BindConstants(nb::module_& module) {
    module.attr("MAX_PHASE_DEG") = kMaxPhaseDeg;
    module.attr("MIN_SUB_LATITUDE_DEG") = kMinSubLatitudeDeg;
    module.attr("MAX_SUB_LATITUDE_DEG") = kMaxSubLatitudeDeg;
    module.attr("CHANNEL_SPACING_PER_UM") = kChannelSpacingPerUm;
    module.attr("DEFAULT_EARTH_RADIUS_KM") = kDefaultEarthRadiusKm;
}

void BindValidity(nb::module_& module) {
    nb::dict members;
    members["VALID"] = validity::kValid;
    members["PHASE_OUT_OF_RANGE"] = validity::kPhaseOutOfRange;
    members["SUB_LATITUDE_OUT_OF_RANGE"] = validity::kSubLatitudeOutOfRange;
    members["SUB_LATITUDE_CLAMPED_TO_GRID"] = validity::kSubLatitudeClampedToGrid;

    nb::object intFlag = nb::module_::import_("enum").attr("IntFlag");
    module.attr("Validity") =
        intFlag("Validity", members, nb::arg("module") = module.attr("__name__"));
}

} // namespace earthshine::python

NB_MODULE(_core, module) {
    module.attr("__version__") = EARTHSHINE_VERSION;

    earthshine::python::BindConstants(module);
    earthshine::python::BindValidity(module);
    earthshine::python::BindSpectrum(module);
    earthshine::python::BindDataset(module);
    earthshine::python::BindLandFraction(module);
    earthshine::python::BindPhase(module);
    earthshine::python::BindGeometry(module);
    earthshine::python::BindIntegrate(module);
    earthshine::python::BindModel(module);
}
