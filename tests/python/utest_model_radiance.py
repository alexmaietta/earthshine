from pathlib import Path

import numpy as np
import pytest

import earthshine as es

DATA_FILE = Path(__file__).resolve().parents[2] / "data" / "earthshine_spring.txt"
ZERO_PHASE_LATITUDE_DEG = 10.272677632167495


def test_matches_the_python_port():
    spectrum = es.Model().compute_radiance(es.Geometry(15.3, 38.2, 7.9))
    assert spectrum.value[[0, 378, 582, 732]] == pytest.approx(
        [0.48764522744173994, 106.61985183028921, 50.445160026651905, 0.23088849119068733],
        rel=1e-12,
    )
    assert es.integrate_band(spectrum) == pytest.approx(73.378244706139881, rel=1e-12)


def test_light_curve_option():
    options = es.Options(light_curve=es.LightCurve.DIURNAL_AVERAGE)
    geometry = es.Geometry(sub_latitude_deg=ZERO_PHASE_LATITUDE_DEG)
    spectrum = es.Model().compute_radiance(geometry, options)
    np.testing.assert_allclose(
        spectrum.value, es.Dataset.spring2008().zero_phase_radiance, rtol=1e-12
    )


def test_uncertainty_is_read_only_and_matches_value():
    spectrum = es.Model().compute_radiance(es.Geometry(30.0, 300.0, 0.0))
    assert len(spectrum) == spectrum.uncertainty.size == 733
    assert not spectrum.uncertainty.flags.writeable
    np.testing.assert_allclose(
        spectrum.uncertainty,
        spectrum.value * es.Dataset.spring2008().relative_uncertainty,
        rtol=1e-15,
    )


def test_validity_flags():
    model = es.Model()
    geometry = es.Geometry(phase_deg=75.0, sub_latitude_deg=-25.0)
    expected = es.Validity.PHASE_OUT_OF_RANGE | es.Validity.SUB_LATITUDE_CLAMPED_TO_GRID
    assert model.check_validity(geometry) == expected
    assert model.compute_radiance(geometry).flags == expected
    assert model.check_validity(es.Geometry(10.0, 0.0, 5.0)) == es.Validity.VALID


def test_table1_irradiance_on_8_march_2008():
    irradiance = es.Model().compute_irradiance(es.Geometry(4.1, 174.6, -1.7), 9.25e-4)
    assert es.integrate_band(irradiance) * 1e3 == pytest.approx(64.016972, abs=5e-7)


def test_model_from_a_loaded_dataset():
    model = es.Model(es.Dataset.load(DATA_FILE))
    geometry = es.Geometry(20.0, 100.0, 5.0)
    np.testing.assert_array_equal(
        model.compute_radiance(geometry).value, es.Model().compute_radiance(geometry).value
    )


def test_rejects_non_positive_solid_angle():
    with pytest.raises(ValueError):
        es.Model().compute_irradiance(es.Geometry(), 0.0)

