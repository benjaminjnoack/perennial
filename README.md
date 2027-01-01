<p align="center"><img src="images/perennial.svg" alt="A smiling daisy floating in space, with a line of smaller, fainter copies of itself in pale blue, green and red trailing back into a spiral galaxy" width="100%"></p>

# perennial

The daisy that comes back: a mono guitar delay for the Daisy
[Seed3](https://daisy.audio/products/seed3) in the
[Seed3 Pedal dev kit](https://daisy.audio/products/seed3-development-kit-pedal), with
three types on SW1: **analog** (bucket brigade), **standard** (digital) and
**tape**. Its knobs are in the order of the signal chain, and LED2 shows
SW1's position in
[daisy-driver](https://github.com/benjaminjnoack/daisy-driver)'s colours. Started from flowerbox
v0.1.0-4-gc345d7b on 2026-12-27.

Chain: tight → noise gate → analog | standard | tape → tone → mix with dry →
limiter. All three delays run all the time on the same input and SW1 picks which one is
heard, with a 20 ms crossfade, so switching type keeps the echoes and doesn't
click.

| | Analog | Standard | Tape |
|---|---|---|---|
| Each repeat | Darker: 3 kHz low-pass, 12 dB/octave, going down to 1.9 kHz at 1 s | The same, only quieter | A little darker and thinner: 5 kHz low-pass and 100 Hz high-pass, 6 dB/octave |
| Saturation | Soft | None | Soft, slightly asymmetric |
| Turning the time | Bends the pitch, quickly | Fades to the new time | Bends the pitch, slowly, like a motor changing speed |
| Wobble (VR4) | A slow sine, up to ±20 cents | None | Wow, flutter and random drift |

The analog type has no model of a bucket brigade's compander or clock noise.
No modules from DaisySP's LGPL part.

## Controls

| Control | Function |
|---------|----------|
| Knob 1 (VR1) | Tight: high-pass into the delays, 20 Hz (full bass) to 800 Hz. The dry guitar keeps its bass. It acts on what you play next: echoes already repeating, and a runaway, stay as they are |
| Knob 2 (VR2) | Time: 40 ms to 1 s, log scale, 200 ms at noon |
| Knob 3 (VR3) | Repeats: one echo fully down, more as it goes up. Standard always dies away. **Analog and tape run away in the last tenth:** they feed themselves, even from the noise, and sound until you turn VR3 down or switch the effect off |
| Knob 4 (VR4) | Wobble: movement of the pitch, for analog and tape. Does nothing in standard |
| Knob 5 (VR5) | Tone: low-pass on the echoes, 800 Hz (dark) to 12 kHz (bright) |
| Knob 6 (VR6) | Mix: the volume of the echoes. Fully down = dry. Up to noon the dry guitar stays as loud as in bypass while the echoes come up to the same; from noon on it fades out. Fully clockwise = echoes only |
| Footswitch FSW1 | Each press switches the effect on or off. Bypass cuts the echoes and stops a runaway |
| Footswitch FSW2 | Tap tempo: two or more taps, 40 ms to 2 s apart, set the time. VR2 takes over again when turned |
| Button SW4 | Noise gate on/off, for comparing: on after reset, each press toggles. The Seed3's user LED shows it |
| Toggle SW1 (3-position) | Type: analog (lever towards the USB-C ports) / standard (centre) / tape (away from them) |
| Toggle SW3 | Moving it switches the effect on (lever away from the USB-C ports) or to bypass (towards them), whatever FSW1 did before. Its position decides at power-up |
| Toggle SW2 | Local (lever away from the USB-C ports) / remote (towards them) |
| LED1 (red) | Lit while the effect is on |
| LED2 (RGB) | Type: blue analog, green standard, red tape. It dips once per delay time, if that is 100 ms or more |
| Seed3 user LED (on the module) | Blinks once a second while the noise gate is on, off while it is off. Remote-control traffic lights it too |

There is no level knob: the dry guitar is as loud as in bypass up to noon on
the mix, and the mix sets the volume of the echoes. The output is clean up to
1.0 V peak and limited to 1.5 V.

**Noise gate:** the input's hiss would be heard twice with the mix at noon,
dry and as echoes. So below 3 mV peak, 34 dB under normal playing, what goes
into the delays fades out, 3 dB for every dB. The dry guitar and the echoes
already repeating don't go through it. Noise above 3 mV at the input, such as
a loud hum, still gets through (`NoiseGate` in `effect.cpp`).

Connections: guitar into IN LEFT (J2); OUT LEFT (J3) and OUT RIGHT (J5)
carry the same signal. 9 V centre-negative supply on the barrel jack.
Seed3's own USB-C only to install the bootloader.

**Where to put it:** not in the loop of a noise suppressor such as the BOSS
NS-2. The gate mutes the pedal's output while the echoes go on inside it, so
they come back when the gate opens for the next note (heard on verb-garden).
Put the delay after the suppressor.

**Spread block processing:** the delay lines are in the SDRAM, and working on
it in one burst per audio block, 1000 times a second, can put a 1 kHz tone
into an amp's FX loop, even in bypass. So this pedal uses flowerbox's spread
block processing (`SpreadWork()` in `effect.cpp`): the same work in 48 slices,
evenly over each block, for 1 ms more delay from input to output. The tone was
found on verb-garden; this pedal has had the fix from the start. How it was
found and fixed:
[flowerbox/docs/fx-loop-tone.md](https://github.com/benjaminjnoack/flowerbox/blob/main/docs/fx-loop-tone.md).

Keep the amp off while powering, restarting or flashing the pedal
([flowerbox/docs/pedal-kit.md](https://github.com/benjaminjnoack/flowerbox/blob/main/docs/pedal-kit.md)).

## Remote control

Over USB serial on the kit's J7, SW2 on remote
([flowerbox/docs/remote-control.md](https://github.com/benjaminjnoack/flowerbox/blob/main/docs/remote-control.md)).

| Command | Effect |
|---------|--------|
| `id`, `mode`, `get`, `stream <hz>`, `cpu`, `help` | As in flowerbox |
| `set <knob> <0..1>` | `tight`, `time`, `repeats`, `wobble`, `tone` or `mix` |
| `set fx on\|off` | Effect on / bypass (FSW1's and SW3's job in local mode) |
| `set type analog\|standard\|tape` | Delay type (SW1's job in local mode) |
| `set gate on\|off` | Noise gate (SW4's job in local mode) |
| `set tap a\|b` | Each change is one tap (FSW2's job in local mode). After tapping, `time` counts again once it moves by more than 0.02 |

```sh
.venv/bin/python flowerbox/tools/bench/pedal_remote.py get
```

## Download

The latest version, ready to flash:
**[perennial releases](https://github.com/benjaminjnoack/perennial/releases/latest)** (the file ending in
`-seed3-pedal.bin`). No toolchain needed.

The easiest way to flash it is from its page in the
[Daisy Community Garden](https://bell.daisy.audio/garden), in Chrome or Edge:
it installs the bootloader too, if needed. By hand:

1. **Disconnect or switch off the amp:** flashing and restarting can send
   loud bursts to the output.
2. The Seed3 needs the Daisy Bootloader v6.4 in its "external" version, which
   takes programs over the kit's own USB-C port (J7). If yours is missing:
   [Install it once](https://github.com/benjaminjnoack/flowerbox/blob/main/docs/flashing.md#install-it-once).
3. Connect J7 to the computer. Press and release RESET, then tap BOOT while
   the Seed3's USER LED pulses.
4. With [dfu-util](https://dfu-util.sourceforge.net/):

```sh
dfu-util -a 0 -s 0x90040000:leave -d ,0483:df11 -D perennial-v2.0.0-seed3-pedal.bin
```

"File downloaded successfully" is what counts; an error after it is normal.
`id` over the remote control reports the version. What changed in each one:
[CHANGELOG.md](CHANGELOG.md).

## Build and flash

```sh
git clone --recurse-submodules <this repository>   # or, in a clone:
flowerbox/tools/setup.sh   # once: submodules, libDaisy + DaisySP, bench venv
make
make flash                 # over J7, no buttons
make test                  # the same, then the bench tests
```

The pedal runs from SRAM under the Daisy Bootloader. If `make flash` can't
reach it (another firmware, or a crash), press and release RESET, tap BOOT
while the Seed3's USER LED pulses, and run it again. See
[flowerbox/docs/flashing.md](https://github.com/benjaminjnoack/flowerbox/blob/main/docs/flashing.md). To move to a
newer flowerbox: `flowerbox/tools/update.sh`.

`make test` needs the bench setup and SW2 on remote
([flowerbox/docs/testing.md](https://github.com/benjaminjnoack/flowerbox/blob/main/docs/testing.md)) and takes under
three minutes. Besides the tests every pedal shares, it checks each type's
time, repeats, filters, wobble and runaway, tapping, that echoes survive a
type change and stop in bypass, mix, the limiter, tight and tone, the noise
gate, the noise and the CPU load.

## Layout

| Path | What |
|------|------|
| `effect.cpp` | Knob names, the `type`, `tap` and `gate` settings, tap tempo, the chain, LED2 in `UpdateUi` |
| `echo.cpp`, `echo.h` | The three delays |
| `delay.h` | The delay line they use |
| `Makefile` | `TARGET`, the extra source; includes `flowerbox/pedal.mk` |
| `flowerbox/` | flowerbox, pinned |
| `tests/` | Bench tests, run by `make test` |
| `CHANGELOG.md` | What changed in each version |
| `STATUS.md` | The dated log of what was tried on hardware |
| `bench/` | This pedal's captures and `MANIFEST.md` |
| `images/` | The README banner, `perennial.svg`, and a 640×360 crop of it, `perennial-640x360.png` |
| `garden/` | The texts for the Daisy Community Garden |

## Status

What was tried on hardware and what happened, dated: [STATUS.md](STATUS.md).

## License

MIT: [LICENSE](LICENSE). [flowerbox](https://github.com/benjaminjnoack/flowerbox/blob/main/LICENSE) is MIT too. The
libraries it brings keep their own licenses: libDaisy and DaisySP are MIT,
and libDaisy includes ST and Arm code under their own terms.
