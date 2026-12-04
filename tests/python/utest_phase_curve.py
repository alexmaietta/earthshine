import math

import numpy as np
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


def test_spectral_phase_curve_matches_each_channel():
    broadening = es.Dataset.spring2008().broadening
    values = es.SpectralPhaseCurve(broadening).evaluate(math.radians(40.0))
    assert values.shape == broadening.shape
    np.testing.assert_allclose(
        values,
        [es.evaluate_phase_curve(math.radians(40.0), b) for b in broadening],
        rtol=1e-15,
    )


def test_spectral_phase_curve_rejects_broadening_outside_its_range():
    with pytest.raises(ValueError):
        es.SpectralPhaseCurve([0.2, 1.0])
