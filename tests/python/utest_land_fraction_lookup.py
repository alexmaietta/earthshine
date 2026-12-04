import pytest

import earthshine as es

ZERO_PHASE_LATITUDE_DEG = 10.272677632167495


def land_fraction():
    return es.LandFraction(es.Dataset.spring2008().land_fractions)


def test_interpolate_at_a_grid_node():
    grid = es.Dataset.spring2008().land_fractions
    assert land_fraction().interpolate(100.0, 5.0) == grid.values[5, 10]


def test_quadratic_diurnal_mean_at_zero_phase_latitude():
    mean = land_fraction().compute_diurnal_mean(
        ZERO_PHASE_LATITUDE_DEG, es.DiurnalMeanSource.QUADRATIC
    )
    assert mean == pytest.approx(es.LandFraction.ZERO_PHASE_DIURNAL_MEAN, abs=1e-15)


def test_covers_the_grid_latitudes():
    assert land_fraction().covers(-20.0)
    assert not land_fraction().covers(-25.0)
