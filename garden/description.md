# perennial

perennial is the daisy that comes back: a mono guitar delay for the Daisy Seed3 in the Seed3 Pedal dev kit. A three-way toggle picks **analog**, **standard** or **tape**.

All three run all the time on the same input, and the toggle crossfades between them over 20 ms. You can change type while echoes are ringing and they carry on in the new type.

## The three delays

- **Analog:** in the style of a bucket-brigade pedal. Each repeat is darker than the last and softly saturated, and delays longer than 0.4 s get darker still. Turning the time knob bends the pitch.
- **Standard:** a clean digital delay. Every repeat is the same, only quieter. A new time fades in, without bending the pitch.
- **Tape:** each repeat gets a little darker and thinner, with slightly asymmetric saturation. Turning the time knob bends the pitch slowly, like a motor changing speed.

The signal path is: tight → noise gate → analog, standard or tape → tone → mix with dry → limiter. The knobs are in the same order.

## Controls

| Control | What it does |
|---------|--------------|
| Knob 1 | Tight: cuts the bass going into the echoes, from 20 Hz (full bass) to 800 Hz. The dry guitar keeps its bass |
| Knob 2 | Time, 40 ms to 1 s, 200 ms at noon |
| Knob 3 | Repeats: a single echo fully down, more as you turn it up |
| Knob 4 | Wobble: a slow pitch sway in analog; wow, flutter and drift in tape. Does nothing in standard |
| Knob 5 | Tone: low-pass on the echoes, 800 Hz (dark) to 12 kHz (bright) |
| Knob 6 | Mix: the volume of the echoes. Up to noon the dry guitar stays at full volume; from there it fades out, to echoes only fully up |
| Footswitch 1 | Each press switches the effect on or off |
| Footswitch 2 | Tap tempo: tap twice or more to set the time, up to 2 s. Turning knob 2 takes over again |
| SW4 | Noise gate on or off, on after power-up. The USER LED on the Seed3 blinks while it is on |
| SW1 | Type: analog (lever towards the USB-C ports), standard (centre), tape (away from them) |
| SW2 | Local control (lever away from the USB-C ports) or remote control over USB (towards them) |
| SW3 | Moving it switches the effect on (lever away from the USB-C ports) or to bypass (towards them). Its position decides at power-up |
| LED1 | Lit while the effect is on |
| LED2 | Type: blue for analog, green for standard, red for tape. It dips once per delay time, from 100 ms up |

**Analog and tape run away in the last tenth of the repeats knob.** The echoes feed themselves, even with nothing plugged in, and keep sounding until you turn the knob down or switch the effect off. With the mix at noon or above that settles at roughly twice normal playing level, so turn the mix down before you try it. Standard always dies away.

A gentle noise gate keeps the hiss between notes out of the echoes. It leaves the dry guitar and ringing echoes alone.

The limiter leaves the output alone up to 1 V peak and holds it to about 1.5 V. Bypass cuts the echoes.

**Keep the amp off while powering, restarting or flashing the pedal:** flashing daisy-driver, which shares this pedal's base, was measured to send short bursts near full scale to the output, and powering up may do the same.

## Connections

- Guitar into IN LEFT. OUT LEFT and OUT RIGHT carry the same mono signal.
- 9 V centre-negative supply on the barrel jack.
- It belongs in the amp's FX loop, which is where it has been played.
- **Don't put it in the loop of a noise suppressor** such as the BOSS NS-2. The gate mutes the output while the echoes go on inside the pedal, so old echoes can come back with the next note. This was heard with verb-garden, a reverb on the same base. Put the delay after the suppressor.

## Flash it

The firmware here is ready to flash, with no toolchain needed. **Disconnect the amp first.**

**In Chrome or Edge:** use this page's flash button and follow its steps. They have been tried on the pedal kit. There are two USB ports:

1. **The Seed3's own USB-C**, only to install the bootloader: the Daisy Bootloader v6.4 for external USB pins. If your Daisy already has that one, skip this.
2. **The kit's own USB-C (J7)**, to flash the pedal. Tap RESET, then tap BOOT while the Seed3's USER LED pulses.

**With [dfu-util](https://dfu-util.sourceforge.net/):** with that bootloader installed, connect J7, tap RESET, then tap BOOT while the USER LED pulses, and run:

```sh
dfu-util -a 0 -s 0x90040000:leave -d ,0483:df11 -D perennial-v2.0.0-seed3-pedal.bin
```

An error after "File downloaded successfully" is normal.

Unplug the Seed3's own USB-C before playing. Every version, with checksums and licences, is on [GitHub](https://github.com/benjaminjnoack/perennial/releases).

## Build it yourself

The source is at [github.com/benjaminjnoack/perennial](https://github.com/benjaminjnoack/perennial).

```sh
git clone --recurse-submodules https://github.com/benjaminjnoack/perennial.git
cd perennial
flowerbox/tools/setup.sh   # once: libraries and Python tools
make
```

The default build runs from SRAM under the Daisy Bootloader. If a flowerbox-based pedal is already running on the kit, connect J7 and run `make flash`, which flashes over the kit's own USB port (J7) without any button presses.

If the pedal can't be reached that way, press and release RESET, tap BOOT while the Seed3's USER LED pulses, and run `make flash` again. This needs the Daisy Bootloader on the Seed3; `flowerbox/docs/flashing.md` in the repository has the details.

## Remote control

With SW2 on remote, every knob and setting can be driven over USB serial, which is handy for testing or for saving a sound as a script:

```text
set type tape
set time 0.7
set repeats 0.5
```

## Measured on the pedal

- Echoes arrive within 0.6 ms of the set time at 40 ms, 200 ms and 1 s, in all three types.
- With wobble fully up, the pitch moves by about 20 cents either way in analog and tape. In standard it doesn't move.
- With no input, mix at noon and repeats at 80%, the output noise is about 0.21 mV RMS, the same as in bypass.
- CPU load is about 12%, with all three delays running.

The repository includes the bench tests behind these numbers and a dated log of what was tried on hardware.

## Built on flowerbox

perennial is built on [flowerbox](https://github.com/benjaminjnoack/flowerbox), a shared base for Seed3 pedal programs that handles the hardware, audio and remote control. The effect itself is a few small C++ files. Its LED colours follow [daisy-driver](https://github.com/benjaminjnoack/daisy-driver), an overdrive on the same base.

## License

MIT. libDaisy and DaisySP keep their own licenses.
