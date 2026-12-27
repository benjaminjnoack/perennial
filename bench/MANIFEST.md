# Bench captures

Screenshots and instrument files from measurements of this pedal, one row
per file. Every capture is committed here with its row; see the policy in
[flowerbox/CLAUDE.md](../flowerbox/CLAUDE.md#bench-captures) and
[flowerbox/docs/bench.md](../flowerbox/docs/bench.md).

**File names:** `YYYY-MM-DD-HHMM-<what>-<condition>.<ext>`, using the time
the instrument shows on the capture (or the file time when there is none),
e.g. `2026-12-13-0920-j3-bypass-1khz-150mv-docked.png`.

**Each row says:** the firmware commit; the instrument and its settings;
what is connected where (probe tips and grounds, jumpers, ×1/×10); the
kit's and the laptop's power and USB state; the signal applied; what the
capture shows; and the user's or our reading of it, saying which. Mark
anything not recorded at the time as such.

`flowerbox/tools/bench/scope.py` appends its rows under "Script captures
(scope.py)" below. Add a hand-written section (date, common setup, then a
table) for screenshots and other instrument files.

## Script captures (scope.py)

Rows appended by the script. "Setup" refers to the standard setup in
docs/bench.md unless it says otherwise; the
firmware column is the repo HEAD at capture time, not a check of what
was flashed, unless it says "reported over J7". Add knob positions
and readings to "Note".

| File | Firmware | Mode / signal | Capture | Results | Setup | Note |
|------|----------|---------------|---------|---------|-------|------|
| `2026-12-27-0911-test-results.csv` | flashed: perennial ec858ca built Dec 27 2026 09:11:15 app=sram flowerbox=v0.1.0-4-gc345d7b (reported over J7) | make test (docs/testing.md) | measured values and limits, no waveforms | 22 passed | standard (docs/bench.md) | Pedal state and cpu read after the run, with the controls put back. Pedal state t=11291 mode=remote fx=on vr1=0.547 vr2=0.444 vr3=1.000 vr4=0.188 vr5=0.560 vr6=0.617 \| phys fx=on knobs=0.547,0.444,1.000,0.188,0.560,0.617 cpu block=2258 avg=2240 max=2456 fx=979 period=479810 load=0.467% peak=0.512% |
