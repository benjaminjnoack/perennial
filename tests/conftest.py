"""What perennial's tests start from (flowerbox/docs/testing.md)."""

import pytest


@pytest.fixture
def baseline():
    """Echoes only, standard, one echo after 200 ms, no wobble, full treble,
    level at noon (0 dB)."""
    return {"fx": "on", "type": "standard", "tap": "a",
            "level": 0.5, "mix": 1.0, "repeats": 0.0, "wobble": 0.0, "time": 0.5, "tone": 1.0}
