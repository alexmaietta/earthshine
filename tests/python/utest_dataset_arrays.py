from pathlib import Path

import numpy as np
import pytest

import earthshine as es

DATA_FILE = Path(__file__).resolve().parents[2] / "data" / "earthshine_spring.txt"


def test_columns_are_read_only_float_arrays():
    dataset = es.Dataset.spring2008()
    assert len(dataset) == 733
    assert dataset.wavelength_um.shape == (733,)
    assert dataset.wavelength_um.dtype == np.float64
    assert not dataset.zero_phase_radiance.flags.writeable


def test_band_integrated_zero_phase_radiance():
    dataset = es.Dataset.spring2008()
    band = np.sum(dataset.zero_phase_radiance * dataset.channel_width_um)
    assert band == pytest.approx(74.72, abs=0.005)


def test_land_fraction_grid_is_latitude_by_longitude():
    grid = es.Dataset.spring2008().land_fractions
    assert grid.values.shape == (11, 37)
    assert grid.sub_latitude_deg[[0, -1]].tolist() == [-20.0, 30.0]
    assert grid.cml_west_deg[[0, -1]].tolist() == [0.0, 360.0]
    np.testing.assert_array_equal(grid.values[:, 0], grid.values[:, -1])


def test_arrays_keep_their_dataset_alive():
    radiance = es.Dataset.load(DATA_FILE).zero_phase_radiance
    np.testing.assert_array_equal(radiance, es.Dataset.spring2008().zero_phase_radiance)


def test_parse_matches_the_embedded_copy():
    parsed = es.Dataset.parse(DATA_FILE.read_text())
    np.testing.assert_array_equal(parsed.modulation, es.Dataset.spring2008().modulation)


def test_parse_error_carries_the_line():
    text = DATA_FILE.read_text()
    broken = text.replace("0.5278   0.0122", "0.5278   abc", 1)
    with pytest.raises(es.ParseError) as caught:
        es.Dataset.parse(broken)
    assert isinstance(caught.value, ValueError)
    assert caught.value.line == text[: text.index("0.5278   0.0122")].count("\n") + 1


def test_parse_error_without_a_line():
    with pytest.raises(es.ParseError) as caught:
        es.Dataset.parse("")
    assert caught.value.line is None


def test_load_reports_a_missing_file():
    with pytest.raises(RuntimeError):
        es.Dataset.load(DATA_FILE.with_name("missing.txt"))
