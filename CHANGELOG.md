# Changelog

What changed in each version, newest first, in the format of
[Keep a Changelog](https://keepachangelog.com/). Each section becomes that
version's release notes: write it for people who play the pedal
([flowerbox/docs/releasing.md](https://github.com/benjaminjnoack/flowerbox/blob/main/docs/releasing.md)).

## [2.0.0] - 2026-12-30

### Changed

- **Footswitch FSW1 switches the effect on and off**, as well as SW3. Moving
  SW3 sets it to the lever's position, which also decides at power-up.
- **Tap tempo moved from FSW1 to FSW2.**

## [1.0.0] - 2026-12-27

The first numbered version: a mono guitar delay with three types.

- **Analog, standard and tape** on SW1. Changing type keeps the echoes.
- **Time:** 40 ms to 1 s on a knob, or up to 2 s by tapping FSW1.
- **Repeats:** from one echo to many. Analog and tape run away in the last
  tenth of the knob, even with nothing plugged in: turn the level down before
  trying it.
- **Wobble:** moves the pitch of the analog and tape echoes.
- **Tone, mix and level:** low-pass on the echoes; dry to echoes only; silent
  to +12 dB, with a limiter at about 1.5 V.
- Every control can also be set over USB.
