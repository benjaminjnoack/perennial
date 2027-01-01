# Changelog

What changed in each version, newest first, in the format of
[Keep a Changelog](https://keepachangelog.com/). Each section becomes that
version's release notes: write it for people who play the pedal
([flowerbox/docs/releasing.md](https://github.com/benjaminjnoack/flowerbox/blob/main/docs/releasing.md)).

## [Unreleased]

### Changed

- **The knobs are in the order of the signal chain**, 1 to 6: tight, time,
  repeats, wobble, tone, mix. Only repeats and wobble are where they were.
- **Mix is now the volume of the echoes.** Up to noon the dry guitar stays as
  loud as in bypass; from there it fades out, to echoes only. Before, it got
  quieter as soon as the mix went up. At noon, dry and echoes are both 3 dB
  louder than before with the level at noon.

### Added

- **Tight** on knob 1: cuts the bass going into the echoes, not the dry
  guitar's.
- **A noise gate into the echoes**, so that the pedal's own hiss isn't heard
  twice with the mix at noon. It only fades what is far quieter than playing,
  and leaves the dry guitar and ringing echoes alone. A runaway with nothing
  plugged in takes longer to build up. Button SW4 switches it off and on; the
  Seed3's user LED blinks while it is on.

### Removed

- **The level knob.** Everything is at the volume it had with the level at
  noon, apart from the mix. Knob 1 no longer silences the pedal or boosts it.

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
