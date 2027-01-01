# perennial status

The dated log of what was tried on hardware, oldest first: the firmware
commit, what was tried and what happened, with links to the captures in
[bench/](bench/MANIFEST.md).

- 2026-12-27: started from flowerbox v0.1.0-4-gc345d7b (passthrough).
- 2026-12-27 09:11, ec858ca (the untouched passthrough), flashed over J7 in
  place of verb-garden 1.0.0, standard setup, no amp. `make test`: 22 passed;
  gain +0.20 dB, THD 0.07%, noise 0.21 mV rms
  ([results](bench/2026-12-27-0911-test-results.csv), [manifest](bench/MANIFEST.md)).
- 2026-12-27 09:15-09:41: **the three delays on the bench**, flashed over J7,
  standard setup, no amp. 43b22f9 first, then f2b64db (only the tests differ).
  - `make test` on f2b64db: 55 passed
    ([results](bench/2026-12-27-0939-test-results.csv)). Time within 0.6 ms
    at 40 ms, 200 ms and 1 s, taps within 0.2 ms, filters within 0.41 dB of
    their design. Wobble full up: analog ±20 cents, tape 16 to 23 (random),
    standard none. Load 11.8%, no late blocks.
  - Two failures on the way were the tests' fault: the tape hadn't reached
    its new time yet, and at full repeats the loop started a new runaway from
    the noise after switching on. A third run stopped because the computer went
    to sleep; later runs were under `systemd-inhibit`.
  - **The tests can fail:** a build with eleven deliberate errors failed 16
    of 34, and two more with only the analog or only the tape low-pass wrong
    failed on that filter (not committed). A wrong top of the tone knob (9
    instead of 12 kHz) is caught by `test_character`, not by `test_tone`.
  - **Peak output at J3**, time 40 ms, tone full up, 1 kHz. At 40 ms the 1 kHz
    tone's echoes all add up, so this is the worst case for a steady note:

    | State | Peak |
    |---|---|
    | Bypass, 150 mV in | 0.154 V |
    | Standard, level, mix and repeats at noon, 150 mV in | 0.31 V |
    | Runaway, no input, level at noon, mix full | analog 0.24 V, tape 0.37 V |
    | Runaway, no input, level full | analog 0.97 V, tape 1.40 V |
    | Level, mix and repeats full, 150 mV in | analog 0.91 V, standard 1.55 V, tape 1.50 V |
    | Standard, all full, no input | 8 mV |

    Captures: `bench/2026-12-27-0939-j3-*` and `bench/2026-12-27-0940-j3-*`,
    [manifest](bench/MANIFEST.md).
  Not checked: a guitar, an amp, the controls by hand, FSW1, SW1's direction,
  the LEDs, clicks when changing type or time, a cold start, the 1 kHz tone in
  an FX loop.
  Left on the board: 73f98d5, the same firmware source as f2b64db.
- 2026-12-27, by 10:24, user: **played for half an hour in the amp's FX loop: "No
  notes. Perfect."** Not in front of the amp: it belongs in the loop, and a
  BOSS NS-2 there was expected to cause the trouble it did with verb-garden.
  Build not stated; last flashed was 73f98d5. No tone or clicks were reported,
  but neither was mentioned by name. Powered as always in the guitar rig
  (`flowerbox/docs/bench.md`, "Guitar rig"). Types, settings and amp settings
  not recorded.
- 2026-12-27 10:43: **moved to flowerbox v0.1.0**, flashed over J7 (2b15be3).
  The effect is 73f98d5's, unchanged, and flowerbox differs only in documents
  and `tools/update.sh`. Standard setup, no amp. `make test`: 55 passed, load
  11.9%, no late blocks ([results](bench/2026-12-27-1043-test-results.csv),
  [manifest](bench/MANIFEST.md)). Not played on this build.
- 2026-12-27, by 10:48: **1.0.0 released** (flowerbox v0.1.0). The `.bin` from
  GitHub, flashed over J7: `id` reports `v1.0.0`, 55 passed
  (`make release-check`, results not saved). Standard setup, no amp. Not
  played; the effect is the one played earlier today. Left on the board.
- 2026-12-27, by 11:11: **1.0.0 flashed from the Community Garden** (user; browser
  and whether the bootloader was installed again not stated). `id`: `v1.0.0`,
  the release's build time. Standard setup, no amp. `make test-only ANY=1`: 54
  passed, 1 skipped (the start-up test), load 11.9%, no late blocks
  ([results](bench/2026-12-27-1111-test-results.csv),
  [manifest](bench/MANIFEST.md)). `ANY=1` because the checkout has the banner,
  which the release hasn't; no firmware file differs. Not played on this
  build. Left on the board: 1.0.0.
- 2026-12-30 13:48-14:01: **FSW1 switches the effect; tap tempo is on FSW2**
  (3b80cf9, flowerbox v0.1.0-10-gb1b6267, flashed over J7). Standard setup, no amp.
  `make test`: 55 passed, load 11.8%, no late blocks; results not saved. By hand in
  local mode (user, by 14:01): LED2's dips follow taps on FSW2 without LED1
  changing, and FSW1 switches LED1 without changing the dips. Not checked:
  stopping a runaway with FSW1, a guitar, an amp, how switching sounds.
- 2026-12-31 19:30, released 19:47: **2.0.0 released**. The `.bin` GitHub Actions
  built, downloaded (checksums OK) and flashed over J7 (`make release-check`):
  `id` reports `v2.0.0`, 55 passed, load 11.8%; results not
  saved. Standard setup, no amp. Not checked: a guitar, an amp, the controls by
  hand, flashing it from the Community Garden. Left on the board: lotus 2.0.0.
- 2027-01-01 08:32-08:39: **knobs in signal-chain order, tight instead of level,
  and the mix as the echoes' volume** (a15861e, flashed over J7; the last run on
  the next commit, which adds only captures). Standard setup, no amp.
  - `make test`: 56 passed, twice; the second run is saved
    ([results](bench/2027-01-01-0839-test-results.csv), [manifest](bench/MANIFEST.md)).
  - Mix at 0.25, 0.5 and 0.75, against bypass: dry 1.00, 1.00, 0.50; echo 0.50,
    1.00, 0.99. Tight within 0.02 dB of its design; the dry signal doesn't change.
  - **Peak output at J3**, mix at noon, time 40 ms, tight down, tone full up,
    1 kHz. Repeats at 40 ms add up or cancel depending on the frequency, so a
    type's worst frequency may be another one:

    | State | Peak |
    |---|---|
    | [Bypass](bench/2027-01-01-0835-j3-bypass-150mv.png), 150 mV in | 0.154 V |
    | [Standard, repeats at noon](bench/2027-01-01-0835-j3-standard-noon-150mv.png), 150 mV in | 0.43 V (0.31 V before, level at noon) |
    | Repeats full, 150 mV in | [analog](bench/2027-01-01-0835-j3-analog-loudest-150mv.png) 0.23 V, [standard](bench/2027-01-01-0835-j3-standard-loudest-150mv.png) 0.89 V, [tape](bench/2027-01-01-0835-j3-tape-loudest-150mv.png) 0.47 V |
    | Runaway, no input | [analog](bench/2027-01-01-0836-j3-analog-runaway-mix-noon-no-input.png) 0.24 V, [tape](bench/2027-01-01-0836-j3-tape-runaway-mix-noon-no-input.png) 0.37 V |
    | [Standard, repeats full](bench/2027-01-01-0836-j3-standard-loudest-no-input.png), no input | 2 mV |

  - **The tests can fail:** a build with the old equal-power mix, tight only to
    600 Hz and the limiter at 2.2 V failed all five new tests (not committed).
  Not checked: a guitar, an amp, the controls by hand, clicks when turning
  tight or mix. Left on the board: this build.
- 2027-01-01 10:07-10:10: **noise floor against 2.0.0**, J3, no input, 20 Hz to
  20 kHz. fe62d55, then the released v2.0.0 `.bin`, then fe62d55 again, flashed
  over J7. Standard setup, no amp. Time at noon, tone full up, no wobble; 2.0.0
  with the level at noon, fe62d55 with tight down. mV rms, fe62d55 as the mean
  of its two runs, which differ by up to 0.2 dB:

  | State | 2.0.0 | fe62d55 | Change |
  |---|---|---|---|
  | Bypass | 0.207 | 0.201 | -0.2 dB |
  | Mix fully down | 0.201 | 0.203 | +0.1 dB |
  | Mix and repeats at noon: analog, standard, tape | 0.195, 0.209, 0.197 | 0.237, 0.263, 0.246 | +1.7, +2.0, +1.9 dB |
  | Mix at noon, repeats 0.8 | 0.222, 0.237, 0.225 | 0.278, 0.305, 0.297 | +2.0, +2.2, +2.4 dB |
  | Mix full up, repeats 0.8 | 0.231, 0.263, 0.251 | 0.233, 0.262, 0.249 | none (within 0.1 dB) |

  The signal is 3 dB louder at noon than before, so signal to noise is slightly
  better. Results: [first run](bench/2027-01-01-1007-noise-new-run1.csv),
  [2.0.0](bench/2027-01-01-1008-noise-v2.0.0.csv),
  [second run](bench/2027-01-01-1009-noise-new-run2.csv),
  [manifest](bench/MANIFEST.md). Left on the board: fe62d55, effect off.
- 2027-01-01, before 10:07, user, in the amp's FX loop (build not stated; last
  flashed was fe62d55): **noisier with the mix at noon**, and about as with
  nothing in the loop with the mix fully down or fully up. The input's hiss is
  heard twice at noon, dry and as echoes, which add up in power; the
  bench figures above fit that.
- 2027-01-01 10:16-10:23: **noise gate into the delays** (da86299, flashed over
  J7). Standard setup, no amp. `make test`: 57 passed, load 12.4%, no late blocks
  ([results](bench/2027-01-01-1022-test-results.csv), [manifest](bench/MANIFEST.md)).
  - Noise, no input, settings as at 10:07
    ([results](bench/2027-01-01-1023-noise-gate.csv)): bypass and mix fully down
    0.21 mV rms; **mix at noon 0.21 in every type**, repeats at noon or 0.8 (0.24 to
    0.31 without the gate); mix full up 0.13 to 0.14 (0.23 to 0.26).
  - 1 kHz through the echoes against bypass: within 0.1 dB from 30 down to 3 mV
    peak, -4.5 dB at 2 mV, -9 at 1.5, -15 at 1 (the same gate before the commit,
    not saved). The dry signal doesn't change.
  - Runaway with no input, same build, not saved: at 40 ms analog and tape
    reach 0.13 and 0.18 V rms after 11.6 s; at 200 ms nothing had built up after
    11.6 s, and longer wasn't tried.
  - **The tests can fail:** without the gate, `test_gate` and all three of
    `test_silence` failed (not committed).
  Not checked: a guitar, an amp, whether the gate can be heard on fading notes,
  and whether the rig's own noise stays under its 3 mV. Left on the board: this.
- 2027-01-01, by 11:04, user, in the guitar rig (build not stated; last flashed
  was da86299): the noise gate appears to work. **Echoes of fading notes may be
  cut short**, like the pedals in the NS-2's loop; hard to tell. Settings and the
  level in the FX loop not recorded.
- 2027-01-01 11:04-11:07: **SW4 switches the gate, for comparing** (7dce53c,
  flashed over J7). Standard setup, no amp. `make test`: 57 passed, load 12.2%, no
  late blocks ([results](bench/2027-01-01-1107-test-results.csv),
  [manifest](bench/MANIFEST.md)). With the gate off a 1.5 mV tone reaches the
  echoes unchanged, with it on 10 dB down. Not checked: SW4 and LED2's quick
  blinking by hand, a guitar, an amp. Left on the board: this.
- 2027-01-01 12:11-12:14: **the Seed3's user LED shows the noise gate**, blinking while
  it is on; LED2 no longer does (edf9d4d, flashed over J7). Standard setup, no
  amp. `make test`: 57 passed, load 12.200%, no late blocks
  ([results](bench/2027-01-01-1214-test-results.csv), [manifest](bench/MANIFEST.md)).
  Not checked: the LED and SW4 by hand. Left on the board: this.
- 2027-01-01, after 12:14, user, in the amp's FX loop (build not stated; last
  flashed was edf9d4d): **the noise gate works on the noise but spoils the
  effect.** With it on, switching the effect on and off sounds the same; with it
  off, the noise gets a little louder with the effect on. But the effect suffers
  so badly and unpredictably that the gate isn't worth keeping. Settings not
  recorded.
- 2027-01-01: **the noise gate is taken out** (82aa466). The firmware source is
  fe62d55's again, which passed the bench tests at 08:39. Builds; **not flashed or
  tested**, the pedal wasn't connected. Last flashed: edf9d4d, with the gate.
- 2027-01-01 18:47-18:50: **the build without the noise gate, flashed and measured**
  (9dcbd05, over J7). Standard setup, no amp. `make test`: 56 passed, no late
  blocks ([results](bench/2027-01-01-1850-test-results.csv), [manifest](bench/MANIFEST.md)).
  Not checked: the controls by hand, a guitar, an amp on this build; its
  firmware source is fe62d55's. Left on the board: this.
- 2027-01-01, released 18:58: **3.0.0 released** (flowerbox v0.2.0). The `.bin` GitHub
  Actions built, downloaded (checksums OK) and flashed over J7 (`make
  release-check`): `id` reports `v3.0.0`, 56 passed, load 11.7%, no late blocks;
  results not saved. Standard setup, no amp. The same firmware source was
  played earlier the same day, and after that with the noise gate switched off.
  Not checked: this `.bin` with a guitar or an amp, flashing it from the
  Community Garden. Left on the board: 3.0.0.
