import math

import pytest

import earthshine as es


def test_phase_curve_spot_value():
    assert es.evaluate_phase_curve(math.radians(30.0), 0.3) == pytest.approx(
        0.77812699754161363, rel=1e-14
    )
    assert es.evaluate_double_henyey_greenstein(math.radians(30.0), 0.3) == pytest.approx(
        1.2790392259976551, rel=1e-14
    )


def test_rejects_broadening_outside_its_range():
    with pytest.raises(ValueError):
        es.evaluate_phase_curve(0.0, 1.0)
