"""Bench tests of the delays (README.md "Controls"), run by `make test`
after the tests every pedal shares: flowerbox/docs/testing.md.

The limits are from runs on 2026-12-27, which hardly differed: only tape's
random wobble moved by more than a few percent, 15.8 to 22.5 cents.

Echoes are timed with a short burst that repeats once per capture. Filters
are measured with noise, compared over whole bands with bypass or with
another setting; it repeats every 81.92 ms, the length of one capture, so its
tones fall on FFT bins (scope.py, multitone)."""

import math
import time

import numpy as np
import pytest

import scope
from pedal_test import BYPASS_THD_PCT

FS = 48000.0
TYPES = ["analog", "standard", "tape"]


def db(power_ratio):
    return 10 * np.log10(power_ratio)


def knob_ms(knob):
    return 40.0 * 25 ** knob


def ms_knob(ms):
    return math.log(ms / 40.0) / math.log(25)


# ------------------------------------------------------------------ echoes

BURST_HZ, BURST_S = 300.0, 0.02


def envelope(dev, seconds, periods=1.5):
    """Envelope at J3 (V), as (values, sample rate), from the peak of a 20 ms
    burst played every `seconds`. The dry signal must be the loudest."""
    fs, n = dev.set_rate(8192 / seconds, 8192)
    t = np.arange(scope.AWG_N) * n / fs / scope.AWG_N
    wave = np.sin(2 * np.pi * BURST_HZ * t) * np.sin(np.pi * t / BURST_S) ** 2
    dev.custom(np.where(t < BURST_S, wave, 0), fs / n, 0.15)
    time.sleep(periods * seconds + 0.3)
    x = dev.acquire(n)[0]
    spectrum = np.fft.fft(x - x.mean())
    f = np.abs(np.fft.fftfreq(n, 1 / fs))
    spectrum[(f < 150) | (f > 450)] = 0
    spectrum[n // 2:] = 0
    env = 2 * np.abs(np.fft.ifft(spectrum))
    return np.roll(env, -int(np.argmax(env))), fs


def echo_at(env, fs, ms, width=0.3):
    """(time in ms, height in V) of the highest point within +-width of ms."""
    a, b = int(ms * (1 - width) * fs / 1000), int(ms * (1 + width) * fs / 1000)
    i = a + int(np.argmax(env[a:b]))
    return 1000 * i / fs, env[i]


@pytest.mark.parametrize("knob", [0.0, 0.5, 1.0])
@pytest.mark.parametrize("kind", TYPES)
def test_time(pedal, bench, check, kind, knob):
    """One echo, 40 ms to 1 s later. The filters add under 0.5 ms. Tape
    changes speed slowly: from 1 s to 40 ms it is still 8 ms off after 1 s."""
    pedal.set("type", kind)
    pedal.set("mix", 0.4)
    pedal.set("time", knob)
    want = knob_ms(knob)
    if kind == "tape":
        time.sleep(2)
    env, fs = envelope(bench.dev, max(0.25, 1.6 * want / 1000), periods=2.5)
    ms, _ = echo_at(env, fs, want)
    check("error_ms", ms - want, -2, 2)


def test_tap(pedal, bench, check):
    """Taps set the time until the knob moves by more than 2%. The gaps come
    from this computer, so they are measured."""
    pedal.set("mix", 0.4)
    at = []
    for value in "baba":
        pedal.set("tap", value)
        at.append(time.monotonic())
        time.sleep(0.6)
    gap = 1000 * (at[-1] - at[0]) / 3
    try:
        env, fs = envelope(bench.dev, 1.2, periods=2)
        check("tapped_error_ms", echo_at(env, fs, gap)[0] - gap, -8, 8)
        pedal.set("time", 0.51)
        env, fs = envelope(bench.dev, 1.2, periods=2)
        check("still_tapped_ms", echo_at(env, fs, gap)[0] - gap, -8, 8)
    finally:
        pedal.set("time", 0.6)
    env, fs = envelope(bench.dev, 1.2, periods=2)
    check("knob_error_ms", echo_at(env, fs, knob_ms(0.6))[0] - knob_ms(0.6), -2, 2)


# At the burst's 300 Hz tape's low cut takes a little more.
REPEAT_RATIO = {"analog": 0.492, "standard": 0.4275, "tape": 0.478}


@pytest.mark.parametrize("kind", TYPES)
def test_repeats(pedal, bench, check, kind):
    """The knob at 0.45: each echo is about half as high as the one before
    (0.95 of the knob in standard). At 0 there is only one."""
    pedal.set("type", kind)
    pedal.set("mix", 0.4)
    pedal.set("time", ms_knob(100))
    env, fs = envelope(bench.dev, 0.8, periods=2)
    one = [echo_at(env, fs, 100 * i, 0.3 / i)[1] for i in (1, 2)]
    check("one_echo", one[1] / one[0], 0, 0.03)
    pedal.set("repeats", 0.45)
    env, fs = envelope(bench.dev, 0.8, periods=3)
    h = [echo_at(env, fs, 100 * i, 0.3 / i)[1] for i in (1, 2, 3)]
    want = REPEAT_RATIO[kind]
    check("second", h[1] / h[0], want - 0.03, want + 0.03)
    check("third", h[2] / h[1], want - 0.03, want + 0.03)


def capture(dev, seconds):
    fs, n = dev.set_rate(8192 / seconds, 8192)
    x = dev.acquire(n)[0]
    return x - x.mean(), fs


RUNAWAY_V = {"analog": (0.2, 0.5), "tape": (0.25, 0.6)}


@pytest.mark.parametrize("kind", TYPES)
def test_full_repeats(pedal, bench, check, kind):
    """Analog and tape run away to a steady level, about twice normal
    playing's 0.15 V; standard dies away. Switching off stops them."""
    pedal.set("type", kind)
    pedal.set("time", 0.0)
    pedal.set("repeats", 1.0)
    bench.tone(freq=700)
    bench.dev.tone_off()
    time.sleep(5)  # 125 times round the loop
    if kind == "standard":
        # A loop gain of 0.95 makes the noise 3 times as high: 0.51 to 0.54
        check("left_mv", 1000 * bench.noise()["rms"], 0, 1.0)
        return
    peaks = []
    for _ in range(2):
        x, _ = capture(bench.dev, 0.5)
        peaks.append(np.max(np.abs(x)))
        time.sleep(1)
    check("peak_v", peaks[1], *RUNAWAY_V[kind])
    check("growth", peaks[1] / peaks[0], 0.7, 1.4)
    pedal.set("fx", "off")
    time.sleep(0.5)
    pedal.set("repeats", 0.8)  # at 1 it would start again from the noise
    pedal.set("fx", "on")
    check("after_off_mv", 1000 * bench.noise()["rms"], 0, 0.6)


def test_type_change_and_bypass(pedal, bench, check):
    """Changing type keeps the echoes; bypass cuts them, for good once the
    delay time has passed."""
    pedal.set("repeats", 0.9)
    bench.tone(settle=1.5)
    bench.dev.tone_off()
    time.sleep(0.05)
    levels = {}
    for kind in ("tape", "analog"):
        pedal.set("type", kind)
        time.sleep(0.05)
        x, _ = capture(bench.dev, 0.2)
        levels[kind] = 1000 * np.sqrt(np.mean(x ** 2))
    pedal.set("fx", "off")
    time.sleep(0.3)
    x, _ = capture(bench.dev, 0.2)
    check("tape_mv", levels["tape"], 15, 1000)
    check("analog_mv", levels["analog"], 15, 1000)
    check("bypass_mv", 1000 * np.sqrt(np.mean(x ** 2)), 0, 0.6)
    pedal.set("fx", "on")
    time.sleep(0.3)
    x, _ = capture(bench.dev, 0.2)
    check("on_again_mv", 1000 * np.sqrt(np.mean(x ** 2)), 0, 0.6)


# --------------------------------------------------------------- character

class Noise:
    """Noise with equal power in every octave, and its power at J3."""

    def __init__(self, dev):
        self.dev = dev

    def play(self, lo, hi, amp=0.3):
        f_rep = scope.MT_FS / scope.MT_N
        self.bins = np.arange(math.ceil(lo / f_rep), int(hi / f_rep) + 1)
        self.freqs = self.bins * f_rep
        phase = np.random.default_rng(1).uniform(0, 2 * np.pi, len(self.bins))
        i = np.arange(scope.AWG_N)[:, None]
        x = (np.cos(2 * np.pi * self.bins * i / scope.AWG_N + phase) / np.sqrt(self.bins)).sum(axis=1)
        self.dev.custom(x / np.max(np.abs(x)), f_rep, amp)

    def power(self, settle=0.8, captures=4):
        time.sleep(settle)
        fs, n = self.dev.set_rate(scope.MT_FS, scope.MT_N)
        assert (round(fs), n) == (scope.MT_FS, scope.MT_N), f"scope gave {fs} Hz, {n} samples"
        total = np.zeros(len(self.bins))
        for _ in range(captures):
            total += np.abs(np.fft.rfft(self.dev.acquire(n)[0])[self.bins]) ** 2
        return total / captures


@pytest.fixture
def noise(bench):
    return Noise(bench.dev)


def one_pole(f, hz):
    """OnePole in echo.cpp, low-pass."""
    a = 1 - math.exp(-2 * math.pi * hz / FS)
    return a / (1 - (1 - a) * np.exp(-2j * np.pi * f / FS))


def analog_power(f, hz=3000.0):
    return 1 / (1 + (f / hz) ** 4) * np.abs(1 - one_pole(f, 40)) ** 2


def tape_power(f):
    return np.abs(one_pole(f, 5000) * (1 - one_pole(f, 100))) ** 2


def band_errors(f, got, want):
    band = np.digitize(f, np.geomspace(f[0], f[-1], 7)[1:-1])
    return db(np.bincount(band, got) / np.bincount(band, want))


def test_character(pedal, noise, check):
    """One echo of each type against its filters, in six bands. Standard is
    as flat and as loud as bypass."""
    noise.play(60, 8000)
    standard = noise.power()
    pedal.set("fx", "off")
    dry = noise.power()
    pedal.set("fx", "on")
    f = noise.freqs
    err = band_errors(f, standard, dry * np.abs(one_pole(f, 12000) * (1 - one_pole(f, 20))) ** 2)
    check("standard_error_db", np.max(np.abs(err)), 0, 0.5)
    for kind, model in (("analog", analog_power), ("tape", tape_power)):
        pedal.set("type", kind)
        err = band_errors(f, noise.power(), standard * model(f))
        check(f"{kind}_error_db", np.max(np.abs(err)), 0, 1)
    pedal.set("type", "analog")
    pedal.set("time", 1.0)
    err = band_errors(f, noise.power(settle=3), standard * analog_power(f, 3000 * math.sqrt(0.4)))
    check("analog_1s_error_db", np.max(np.abs(err)), 0, 1)


def test_tone(pedal, noise, check):
    """Low-pass, 800 Hz to 12 kHz, against its design in six bands."""
    noise.play(60, 8000)
    open_power = noise.power()
    f = noise.freqs
    for knob in (0.0, 0.5):
        pedal.set("tone", knob)
        want = open_power * np.abs(one_pole(f, 800 * 15 ** knob) / one_pole(f, 12000)) ** 2
        check(f"{knob:g}_error_db", np.max(np.abs(band_errors(f, noise.power(), want))), 0, 0.5)


def cents(dev):
    """How far the pitch of a 1 kHz tone moves from its mean over 1.6 s:
    the largest deviation."""
    dev.tone(1000.0, 0.15)
    time.sleep(1.2)
    x, fs = capture(dev, 1.6)
    n = len(x)
    spectrum = np.fft.fft(x * np.hanning(n))
    f = np.fft.fftfreq(n, 1 / fs)
    spectrum[(f < 900) | (f > 1100)] = 0
    phase = np.unwrap(np.angle(np.fft.ifft(spectrum)))[n // 10:-n // 10]
    step = int(0.02 * fs)
    hz = (phase[step:] - phase[:-step]) / (2 * np.pi * step / fs)
    return 1200 * np.max(np.abs(np.log2(hz / hz.mean())))


WOBBLE_CENTS = {"analog": (14, 27), "standard": (0, 1), "tape": (10, 40)}


@pytest.mark.parametrize("kind", TYPES)
def test_wobble(pedal, bench, check, kind):
    pedal.set("type", kind)
    check("off_cents", cents(bench.dev), 0, 1)
    pedal.set("wobble", 1.0)
    check("full_cents", cents(bench.dev), *WOBBLE_CENTS[kind])


# ------------------------------------------------------- the other controls

def test_dry(pedal, bench, check):
    """With the mix fully down the effect sounds like bypass."""
    pedal.set("mix", 0.0)
    on = bench.tone()
    pedal.set("fx", "off")
    check("gain_db", on["gain_db"] - bench.tone()["gain_db"], -0.05, 0.05)
    check("thd_pct", on["thd"] * 100, *BYPASS_THD_PCT)


@pytest.mark.parametrize("kind,limit", [("analog", 0.5), ("standard", 0.15), ("tape", 2.5)])
def test_echo_distortion(pedal, bench, check, kind, limit):
    """At normal playing level the saturation is slight."""
    pedal.set("type", kind)
    check("thd_pct", bench.tone(settle=1)["thd"] * 100, 0, limit)


@pytest.mark.parametrize("mix,dry,echo", [(0.25, 1, 0.5), (0.5, 1, 1), (0.75, 0.5, 1)])
def test_mix(pedal, bench, check, mix, dry, echo):
    """Up to noon the dry signal stays as in bypass and the echo comes up;
    from there the dry signal fades out. Heights relative to bypass."""
    period = 0.8
    pedal.set("fx", "off")
    bypass = envelope(bench.dev, period)[0][0]
    pedal.set("fx", "on")
    pedal.set("mix", mix)
    env, fs = envelope(bench.dev, period, periods=2)
    # The envelope starts at the louder of the two. At noon that can be
    # either; the louder of the two other places is then the second one.
    after = echo_at(env, fs, 200, 0.1)[1] / bypass
    before = echo_at(env, fs, 1000 * period - 200, 0.03)[1] / bypass
    top = env[0] / bypass
    if mix < 0.5:
        got = top, after
    elif mix > 0.5:
        got = before, top
    else:
        got = top, max(after, before)
    check("dry", got[0], dry - 0.03, dry + 0.03)
    check("echo", got[1], echo - 0.03, echo + 0.03)


def test_tight(pedal, noise, check):
    """High-pass into the delays, 20 to 800 Hz, against its design in six
    bands. The dry signal doesn't go through it."""
    noise.play(60, 8000)
    full_bass = noise.power()
    f = noise.freqs
    for knob in (0.5, 1.0):
        pedal.set("tight", knob)
        want = full_bass * np.abs((1 - one_pole(f, 20 * 40 ** knob)) / (1 - one_pole(f, 20))) ** 2
        check(f"{knob:g}_error_db", np.max(np.abs(band_errors(f, noise.power(), want))), 0, 0.5)
    pedal.set("mix", 0.0)
    dry = noise.power()
    pedal.set("fx", "off")
    check("dry_error_db", np.max(np.abs(band_errors(f, dry, noise.power()))), 0, 0.1)


def test_gate(pedal, bench, check):
    """Quiet notes reach the delays unchanged down to 3 mV; below that they
    fade, 3 dB for each dB. The dry signal never does, and nothing does with
    the gate off."""
    def gain(amp):
        return bench.tone(amp=amp, settle=1.5)["gain_db"]
    amps = (0.01, 0.004, 0.0015)
    echo = [gain(a) for a in amps]
    pedal.set("gate", "off")
    ungated = gain(amps[-1])
    pedal.set("gate", "on")
    pedal.set("mix", 0.0)
    dry = gain(amps[-1])
    pedal.set("fx", "off")
    bypass = [gain(a) for a in amps]
    check("10_mv_db", echo[0] - bypass[0], -0.3, 0.3)
    check("4_mv_db", echo[1] - bypass[1], -0.5, 0.5)
    check("1.5_mv_db", echo[2] - bypass[2], -14, -5)
    check("off_1.5_mv_db", ungated - bypass[2], -0.5, 0.5)
    check("dry_1.5_mv_db", dry - bypass[2], -0.5, 0.5)


def test_output_is_limited(pedal, bench, check):
    """A 1.3 V input with the mix at noon and long repeats after 40 ms, which
    add up at 1 kHz: the limiter flattens the output at 1.5 V (1.53 at J3 with
    the leads' +0.2 dB), so its rms can't pass that. The codec's filter
    overshoots sharp edges, so the peak can."""
    pedal.set("time", 0.0)
    pedal.set("repeats", 0.8)
    pedal.set("mix", 0.5)
    r = bench.tone(amp=1.3, settle=2)
    check("peak_v", max(abs(r["pk_pos"]), abs(r["pk_neg"])), 1.4, 2.3)
    check("rms_v", r["rms_ac"], 1.1, 1.57)


# ----------------------------------------------------------- noise and load

@pytest.mark.parametrize("kind", TYPES)
def test_silence(pedal, bench, check, kind):
    """Nothing builds up without input at long repeats, short of the runaway."""
    pedal.set("type", kind)
    bench.dev.tone_off()
    time.sleep(0.5)
    pedal.set("repeats", 0.8)
    check("noise_mv", 1000 * bench.noise(settle=2)["rms"], 0, 0.6)
    pedal.set("mix", 0.0)
    dry = bench.noise()["rms"]
    pedal.set("mix", 0.5)
    check("noon_above_dry_db", 20 * math.log10(bench.noise()["rms"] / dry), -0.6, 0.6)


def test_cpu_load(pedal, check):
    """All three types run all the time, whichever is heard."""
    pedal.set("wobble", 1.0)
    time.sleep(2.1)  # a full averaging window
    check("load_pct", float(pedal.cpu()["load"].rstrip("%")), 0, 20)  # 11.8 to 11.9
