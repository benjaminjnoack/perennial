"""What perennial's tests start from (flowerbox/docs/testing.md)."""

import pytest


@pytest.fixture
def baseline():
    """Echoes only, standard, one echo after 200 ms, no wobble, full bass
    and treble."""
    return {"fx": "on", "type": "standard", "tap": "a", "gate": "on",
            "tight": 0.0, "time": 0.5, "repeats": 0.0, "wobble": 0.0, "tone": 1.0, "mix": 1.0}
