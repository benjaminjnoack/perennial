// perennial: a mono delay with three types on SW1: analog (bucket brigade),
// standard (digital) and tape. The interface is flowerbox/core/effect.h. The
// knobs are in the order of the signal chain, VR1 to VR6: tight, time,
// repeats, wobble, tone, mix. LED2 shows SW1's position in daisy-driver's
// colours.
//
// Signal chain:
//   guitar -> tight -> noise gate -> analog | standard | tape -> tone
//   -> mix with dry -> limiter
// All three delays (echo.h) run all the time on the same input; SW1 chooses
// which one is heard, with a 20 ms crossfade, so changing type keeps the
// echoes of what was just played and doesn't click.
//
// While the effect is off, nothing goes into the delays and their feedback
// is off, so they empty within one delay time: switching on starts clean,
// and switching off stops a runaway.
#include "effect.h"
#include "daisysp.h"
#include "pedal_devkit.h"
#include "echo.h"
#include <cmath>

using namespace daisysp;

namespace effect
{
const char* const kKnobNames[kNumKnobs]
    = {"tight", "time", "repeats", "wobble", "tone", "mix"};

enum Knob
{
    KNOB_TIGHT,   // VR1, pot[0]
    KNOB_TIME,    // VR2, pot[1]
    KNOB_REPEATS, // VR3, pot[2]
    KNOB_WOBBLE,  // VR4, pot[3]
    KNOB_TONE,    // VR5, pot[4]
    KNOB_MIX,     // VR6, pot[5]
};

// Settings (flowerbox/core/effect.h), in Params::setting order:
//   type: SW1. Index 0 (analog) with the lever towards the USB-C ports, 1
//         (standard) centre, 2 (tape) away from them
//         (flowerbox/docs/pedal-kit.md "Controls in firmware").
//   tap:  FSW2, tap tempo. The values mean nothing: every change is a tap.
//   gate: SW4, whether the noise gate works. On after reset; each press
//         toggles it. For comparing by ear.
enum SettingIndex
{
    SET_TYPE,
    SET_TAP,
    SET_GATE,
};
const char* const kTypeNames[] = {"analog", "standard", "tape", nullptr};
const char* const kTapNames[]  = {"a", "b", nullptr};
const char* const kOffOn[]     = {"off", "on", nullptr};
const Setting     kSettings[]  = {
    {"type", Source::kSw1, kTypeNames, 1},
    {"tap", Source::kFsw2, kTapNames, 0},
    {"gate", Source::kSw4, kOffOn, 1},
    {},
};

namespace
{
constexpr int kNumTypes = 3;

// 3 x 388 KB, in the SDRAM: too long for the memory inside the chip. SDRAM
// works only after hw.Init(); the delays' Init clears it.
float DSY_SDRAM_BSS line_memory[kNumTypes][echo::kLineSamples];
echo::Analog        analog;
echo::Standard      standard;
echo::Tape          tape;

// Type crossfade: each type's gain moves towards 1 (selected) or 0 at
// this rate per sample: 20 ms at 48 kHz.
constexpr float kTypeFadeStep        = 1.0f / 960.0f;
int             type                 = 1;
float           type_gain[kNumTypes] = {0.0f, 1.0f, 0.0f};

// Whether the effect is on, from UpdateUi (main loop) for the audio code,
// and the gate it opens and closes in 5 ms.
volatile bool   effect_on = false;
constexpr float kGateStep = 1.0f / 240.0f;
float           gate      = 0.0f;

// Output levels, as fractions of full scale, which is about 2.94 V peak at J3
// (flowerbox/docs/pedal-kit.md "Measured full scale"). verb-garden's values:
//   kLevelKnee: the limiter leaves everything below this alone.
//   kLevelMax:  it rounds off the rest and never passes this.
constexpr float kFullScaleVolts = 2.94f;
constexpr float kLevelKnee      = 1.0f / kFullScaleVolts;
constexpr float kLevelMax       = 1.5f / kFullScaleVolts;

float         dry_gain = 1.0f; // mix (VR6)
float         wet_gain = 0.0f;
echo::OnePole tight;           // high-pass into the delays (VR1)
echo::OnePole tone;            // low-pass on the echoes (VR5)

// Keeps the input's hiss out of the delays between notes: with the mix at
// noon it would otherwise be heard twice, dry and as echoes (STATUS.md,
// 2027-01-01). Not a switch but an expander: below the threshold every dB
// less in is 3 dB less out, so notes fade and nothing chatters. It follows
// the guitar before the tight knob, so that one doesn't move the threshold.
// The dry signal and the echoes already repeating don't go through it.
class NoiseGate
{
  public:
    void Init() { low_cut_.SetFreq(60.0f); }

    void Switch(bool on) { on_ = on; }

    // The gain for what goes into the delays; 1 while switched off
    float Gain(float guitar)
    {
        const float a = fabsf(low_cut_.High(guitar));
        peak_         = a > peak_ ? a : peak_ + kRelease * (a - peak_);
        const float r = fminf(peak_ / kThreshold, 1.0f);
        gain_ += kSmooth * ((on_ ? r * r : 1.0f) - gain_);
        return gain_;
    }

  private:
    // 3 mV peak: 34 dB below normal playing (150 mV) and about 4 times the
    // peaks of the input's own noise, 0.16 mV rms
    static constexpr float kThreshold = 0.003f / kFullScaleVolts;
    static constexpr float kRelease   = 1.0f / (0.1f * echo::kSampleRate);   // 100 ms
    static constexpr float kSmooth    = 1.0f / (0.001f * echo::kSampleRate); // 1 ms

    echo::OnePole low_cut_;
    bool          on_   = true;
    float         peak_ = 0.0f;
    float         gain_ = 0.0f;
};
NoiseGate noise_gate;

// Knob 0..1 -> value on a logarithmic scale from lo to hi
float KnobToLog(float knob, float lo, float hi)
{
    return lo * powf(hi / lo, knob);
}

// Straight up to kLevelKnee, then bends over to kLevelMax. SoftClip starts
// with a slope of 1 and stays within +-1 (DaisySP Source/Utility/dsp.h:242).
float Limit(float x)
{
    const float a = fabsf(x);
    if(a <= kLevelKnee)
        return x;
    constexpr float range = kLevelMax - kLevelKnee;
    return copysignf(kLevelKnee + range * SoftClip((a - kLevelKnee) / range), x);
}

// ------------------------------------------------------------- delay time

// VR2 or taps on FSW2, whichever was used last. Update() runs once per
// audio block, which is 1 ms, and so counts milliseconds.
class DelayTime
{
  public:
    // Returns the delay in ms.
    float Update(float knob, int tap)
    {
        now_++;
        if(tap != last_tap_)
        {
            // The first reading isn't a tap
            if(last_tap_ >= 0)
                Tap(knob);
            last_tap_ = tap;
        }
        // VR2 takes over from the taps once it is really turned; otherwise
        // it only has to move by more than its noise. That noise would
        // restart Standard's crossfade all the time.
        if(fabsf(knob - held_knob_) > (tapped_ ? 0.02f : 0.003f))
        {
            held_knob_ = knob;
            tapped_    = false;
            ms_        = KnobToLog(knob, 40.0f, 1000.0f);
        }
        return ms_;
    }

  private:
    static constexpr uint32_t kMinMs = 40; // closer together is no tap
    static constexpr uint32_t kMaxMs = 2000;

    void Tap(float knob)
    {
        const uint32_t gap = now_ - tap_at_;
        if(tap_at_ != 0 && gap < kMinMs)
            return;
        tap_at_ = now_;
        if(gap > kMaxMs || gap == now_)
        {
            count_ = 0; // the first tap of a new tempo
            return;
        }
        // The mean of the gaps so far, unless this one is a new tempo; after
        // four, the older ones fade out.
        const float g = static_cast<float>(gap);
        if(count_ == 0 || fabsf(g - mean_) > 0.25f * mean_)
        {
            count_ = 1;
            mean_  = g;
        }
        else
        {
            if(count_ < 4)
                count_++;
            mean_ += (g - mean_) / static_cast<float>(count_);
        }
        ms_        = mean_;
        tapped_    = true;
        held_knob_ = knob;
    }

    uint32_t now_       = 0;
    uint32_t tap_at_    = 0; // 0: never
    int      last_tap_  = -1;
    int      count_     = 0; // gaps in mean_
    float    mean_      = 0.0f;
    bool     tapped_    = false;
    float    held_knob_ = -1.0f;
    float    ms_        = 200.0f;
};
DelayTime      delay_time;
volatile float delay_ms = 200.0f; // for LED2
} // namespace

void Init(float sample_rate)
{
    (void)sample_rate; // echo::kSampleRate; core runs at 48 kHz
    analog.Init(line_memory[0]);
    standard.Init(line_memory[1]);
    tape.Init(line_memory[2]);
    noise_gate.Init();
}

void SetParams(const Params& p)
{
    const float* k = p.knob;

    // VR1: tight. Fully down = full bass (20 Hz, which also keeps DC out of
    // the delays), fully clockwise = 800 Hz. daisy-driver's range.
    tight.SetFreq(KnobToLog(k[KNOB_TIGHT], 20.0f, 800.0f));

    // VR2: time, 40 ms to 1 s; or FSW2, up to 2 s
    const float ms = delay_time.Update(k[KNOB_TIME], p.setting[SET_TAP]);
    delay_ms       = ms;
    const float samples
        = fclamp(ms * 0.001f * echo::kSampleRate, echo::kMinDelay, echo::kMaxDelay);
    analog.SetTime(samples);
    standard.SetTime(samples);
    tape.SetTime(samples);

    // VR3: repeats
    analog.SetRepeats(k[KNOB_REPEATS]);
    standard.SetRepeats(k[KNOB_REPEATS]);
    tape.SetRepeats(k[KNOB_REPEATS]);

    // VR4: wobble; Standard has none
    analog.SetWobble(k[KNOB_WOBBLE]);
    tape.SetWobble(k[KNOB_WOBBLE]);

    // VR5: tone. Fully down = dark (800 Hz), fully clockwise = bright (12 kHz).
    tone.SetFreq(KnobToLog(k[KNOB_TONE], 800.0f, 12000.0f));

    // VR6: mix, the volume of the echoes. Up to noon the dry signal stays at
    // 0 dB and the echoes come up to 0 dB; from there the dry signal fades
    // out. Linear, which keeps the balance of the two within about 2 dB of
    // the equal-power mix this had before (from 0.1 to 0.9 on the knob).
    const float m = 2.0f * k[KNOB_MIX];
    dry_gain      = fminf(2.0f - m, 1.0f);
    wet_gain      = fminf(m, 1.0f);

    type = p.setting[SET_TYPE];

    noise_gate.Switch(p.setting[SET_GATE] == 1);
}

float Process(float in)
{
    gate = effect_on ? fminf(gate + kGateStep, 1.0f) : fmaxf(gate - kGateStep, 0.0f);

    const float x = gate * noise_gate.Gain(in) * tight.High(in);
    const float out[kNumTypes]
        = {analog.Process(x, gate), standard.Process(x, gate), tape.Process(x, gate)};

    float wet = 0.0f;
    for(int i = 0; i < kNumTypes; i++)
    {
        float& g = type_gain[i];
        g        = i == type ? fminf(g + kTypeFadeStep, 1.0f) : fmaxf(g - kTypeFadeStep, 0.0f);
        wet += g * out[i];
    }
    wet = tone.Low(wet);

    return Limit(dry_gain * in + wet_gain * wet);
}

// The delays work on the SDRAM, and one burst of that per audio block repeats
// at 1 kHz, which can be heard in an amp's FX loop, in bypass too
// (flowerbox/docs/fx-loop-tone.md). So spread it out.
bool SpreadWork()
{
    return true;
}

// LED2 shows the delay type, in daisy-driver's colours for the same
// positions of SW1: blue analog, green standard, red tape. It dips once per
// delay time, down to 100 ms; below that it would only flicker.
//
// The Seed3's user LED blinks once a second while the noise gate is on (SW4)
// and stays off while it is off. core/ lights the same LED for remote-control
// traffic (flowerbox/core/remote_commands.cpp), so it is only written when the
// blinking changes it, which leaves the traffic visible while the gate is off.
void UpdateUi(daisy::pedal_devkit::Hardware& hw, const Params& p, bool on)
{
    effect_on = on;

    static uint32_t beat_at  = 0;
    static int      last_tap = 0;
    const uint32_t  now      = daisy::System::GetNow(); // ms since start
    const uint32_t  period   = static_cast<uint32_t>(delay_ms + 0.5f);
    if(p.setting[SET_TAP] != last_tap || now - beat_at >= 2 * period)
        beat_at = now; // in step with the taps
    else if(now - beat_at >= period)
        beat_at += period;
    last_tap = p.setting[SET_TAP];

    const bool  dip        = period >= 100 && now - beat_at < 50;
    const float brightness = dip ? 0.3f : 1.0f; // Led::Set cubes it
                                                // (libDaisy src/hid/led.cpp:32)
    const int t = p.setting[SET_TYPE];
    hw.led2.Set(t == 2 ? brightness : 0.0f,
                t == 1 ? brightness : 0.0f,
                t == 0 ? brightness : 0.0f); // red, green, blue
    hw.led2.Update();

    static bool gate_lit = false;
    const bool  lit      = p.setting[SET_GATE] == 1 && now % 1000 < 500;
    if(lit != gate_lit)
    {
        hw.seed.SetLed(lit);
        gate_lit = lit;
    }
}
} // namespace effect
