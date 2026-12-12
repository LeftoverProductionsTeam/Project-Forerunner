"""The particle wind query must use valid weather data across a BSP change."""
import sys
from pathlib import Path

import pytest

sys.path.insert(0, str(Path(__file__).resolve().parents[2]))
from harness import build, function, read, run


@pytest.mark.parametrize('case', [
    'shorter-palette', 'weather-without-wind', 'no-weather', 'same-bsp',
    'stale-bsp', 'stale-bsp-same-wind', 'unloaded-bsp', 'updated-bsp',
])
def test_weather_wind(case):
    wind = function(read('source/scenario/wind.c'), 'scenario_get_current_from_weather_palette')
    status, output = run(build('weather_wind', (('weather_wind.inc', wind),)), case)
    assert status == 0, output
