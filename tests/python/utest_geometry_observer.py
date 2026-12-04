import math

import numpy as np
import pytest

import earthshine as es

MOON_DISTANCE_KM = 384400.0
SUN_FROM_EARTH_KM = (1.496e8, 0.0, 0.0)


def test_accepts_tuples_and_numpy_vectors():
    observer = es.compute_observer_geometry(
        SUN_FROM_EARTH_KM, np.array([0.0, MOON_DISTANCE_KM, 0.0])
    )
    assert observer.geometry.phase_deg == pytest.approx(90.0, abs=1e-12)
    assert observer.geometry.cml_west_deg == pytest.approx(270.0, abs=1e-12)
    assert observer.distance_km == MOON_DISTANCE_KM


def test_rejects_vectors_of_the_wrong_length():
    with pytest.raises(TypeError):
        es.compute_observer_geometry(SUN_FROM_EARTH_KM, (1.0, 2.0))


def test_rejects_vectors_at_earths_centre():
    with pytest.raises(ValueError):
        es.compute_observer_geometry(SUN_FROM_EARTH_KM, (0.0, 0.0, 0.0))


def test_solid_angle_defaults_to_the_mean_earth_radius():
    assert es.compute_earth_solid_angle(MOON_DISTANCE_KM) == es.compute_earth_solid_angle(
        MOON_DISTANCE_KM, es.DEFAULT_EARTH_RADIUS_KM
    )
    assert es.compute_earth_solid_angle(es.DEFAULT_EARTH_RADIUS_KM) == pytest.approx(2 * math.pi)
    with pytest.raises(ValueError):
        es.compute_earth_solid_angle(1000.0)


def test_geometry_fields_and_repr():
    geometry = es.Geometry(cml_west_deg=174.6)
    geometry.sub_latitude_deg = -1.7
    assert (geometry.phase_deg, geometry.cml_west_deg, geometry.sub_latitude_deg) == (
        0.0,
        174.6,
        -1.7,
    )
    assert repr(geometry) == "Geometry(phase_deg=0.0, cml_west_deg=174.6, sub_latitude_deg=-1.7)"
