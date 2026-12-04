#pragma once

#include <utility>
#include <vector>

#include <nanobind/nanobind.h>
#include <nanobind/ndarray.h>

namespace earthshine::python {

using ReadOnlyArray = nanobind::ndarray<nanobind::numpy, const double, nanobind::ndim<1>>;
using OwnedArray = nanobind::ndarray<nanobind::numpy, double, nanobind::ndim<1>>;

inline ReadOnlyArray ViewArray(const std::vector<double>& values) {
    return ReadOnlyArray(values.data(), {values.size()});
}

inline OwnedArray MoveArray(std::vector<double> values) {
    auto* owned = new std::vector<double>(std::move(values));
    nanobind::capsule owner(
        owned, [](void* pointer) noexcept { delete static_cast<std::vector<double>*>(pointer); });
    return OwnedArray(owned->data(), {owned->size()}, owner);
}

void BindConstants(nanobind::module_& module);
void BindValidity(nanobind::module_& module);
void BindSpectrum(nanobind::module_& module);
void BindDataset(nanobind::module_& module);
void BindLandFraction(nanobind::module_& module);
void BindPhase(nanobind::module_& module);
void BindGeometry(nanobind::module_& module);
void BindIntegrate(nanobind::module_& module);
void BindModel(nanobind::module_& module);

} // namespace earthshine::python
