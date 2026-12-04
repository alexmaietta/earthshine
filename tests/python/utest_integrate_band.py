import pytest

import earthshine as es


def three_channels():
    return es.Spectrum(wavelength_um=[0.4, 0.5, 0.6], width_um=[0.1, 0.2, 0.3], value=[1, 2, 3])


def test_sums_value_times_width():
    assert es.integrate_band(three_channels()) == pytest.approx(1.4)


def test_response_weighted_sum():
    ramp = es.ResponseCurve(wavelength_um=[0.4, 0.6], response=[0.0, 1.0])
    assert es.integrate_band(three_channels(), ramp) == pytest.approx(0.5 * 0.4 + 0.9)


def test_rejects_a_mismatched_spectrum():
    spectrum = es.Spectrum(wavelength_um=[0.4, 0.5], width_um=[0.1], value=[1.0, 2.0])
    with pytest.raises(ValueError):
        es.integrate_band(spectrum)
