# Earthshine as an illumination source at the Moon

Custom reference implementation of the Glenar et al. 2019 ["Earthshine as an illumination source at the Moon"](https://doi.org/10.1016/j.icarus.2018.12.025) paper.

It's a semiempirical model of earthshine at the Moon, which gives Earth's disk-averaged radiance as a function of wavelength (0.3 to 2.5 µm), Earth phase angle and sub-observer latitude and longitude.

This repo is not associated with the authors. 

## Getting Started

### Build

C++17 and CMake 3.22 or newer.

```sh
cmake -S . -B build
cmake --build build -j
ctest --test-dir build
```

Add `-DEARTHSHINE_BUILD_PYTHON=ON` to also build the Python bindings, or install them with `pip install .`.

### C++

Link `earthshine::earthshine` after `add_subdirectory` or `FetchContent`.

```cpp
#include "earthshine/earthshine.h"

const earthshine::Model model;
const earthshine::Geometry geometry{4.1, 174.6, -1.7};  // phase, CML west, sub-observer latitude (deg)
const earthshine::Spectrum spectrum = model.ComputeIrradiance(geometry, 9.25e-4);  // Earth solid angle (sr)
const double irradiance = earthshine::IntegrateBand(spectrum);  // 0.064 W/m^2
```

### Python

```python
import earthshine

model = earthshine.Model()
geometry = earthshine.Geometry(phase_deg=4.1, cml_west_deg=174.6, sub_latitude_deg=-1.7)
spectrum = model.compute_irradiance(geometry, solid_angle_sr=9.25e-4)
spectrum.value                       # W m^-2 µm^-1 per channel, NumPy array
earthshine.integrate_band(spectrum)  # 0.064 W/m^2
```

Geometry from an ephemeris goes through `compute_observer_geometry` and `compute_earth_solid_angle`, and `spectrum.flags` reports when it falls outside the model's validity range.

## Examples

![Blue Moon MK1 lander at Connecting Ridge near the lunar south pole, lit only by a nearly full Earth low in the sky behind it](docs/images/earthshine_mk1_connecting_ridge.jpg)

*Blue Moon MK1 lander at Connecting Ridge near the lunar south pole on 12 April 2029, lit by earthshine alone.*

## References

1. Glenar, D. A., Stubbs, T. J., Schwieterman, E. W., Robinson, T. D., & Livengood, T. A. (2019). Earthshine as an illumination source at the Moon. *Icarus*, 321, 841–856. https://doi.org/10.1016/j.icarus.2018.12.025
2. Glenar, D., Stubbs, T., Schwieterman, E., Robinson, T., & Livengood, T. (2018). Spring Season Approximation for Earth's Solar-band Radiance at the Moon, Revised (Version 2). Mendeley Data. https://doi.org/10.17632/xfjm6nmh3m.2
