#include "echo.h"
#include <cmath>

namespace echo
{
namespace
{
constexpr float kPi = 3.14159265f;

// The loop's saturation bends towards this level: 0.7 V peak, where full
// scale is about 2.94 V (flowerbox/docs/pedal-kit.md "Measured full scale").
// Normal playing, 0.15 V, passes almost clean.
constexpr float kSatLevel = 0.7f / 2.94f;

// VR3 on Analog and Tape: the loop gain is 1 at 90% of the knob and
// kMaxLoopGain at the top, so the last tenth runs away. SoftClip takes a
// sine of x times kSatLevel down by about 0.222 x^2, so a gain of 1.05
// settles where x = 0.46: 0.32 V peak.
constexpr float kUnityAt     = 0.9f;
constexpr float kMaxLoopGain = 1.05f;

float LoopGain(float knob)
{
    if(knob <= kUnityAt)
        return knob / kUnityAt;
    return 1.0f + (kMaxLoopGain - 1.0f) * (knob - kUnityAt) / (1.0f - kUnityAt);
}

float Saturate(float x)
{
    return kSatLevel * daisysp::SoftClip(x / kSatLevel);
}

// Moves a tape or bucket-brigade read position towards its target. The step
// per sample is what bends the pitch: the line plays at 1 - step times its
// speed.
float Glide(float pos, float target, float rate, float down, float up)
{
    return pos + daisysp::fclamp((target - pos) * rate, -down, up);
}

// Samples of delay movement that bend the pitch by `ratio` (peak) at `hz`.
constexpr float Depth(float ratio, float hz)
{
    return ratio * kSampleRate / (2.0f * kPi * hz);
}
} // namespace

void OnePole::SetFreq(float hz)
{
    a_ = 1.0f - expf(-2.0f * kPi * hz / kSampleRate);
}

float Lfo::Process()
{
    phase_ += step_;
    if(phase_ >= 1.0f)
        phase_ -= 1.0f;
    return sinf(2.0f * kPi * phase_);
}

// ---------------------------------------------------------------- Standard

namespace
{
constexpr float kStandardMaxGain = 0.95f;
constexpr float kFadeStep        = 1.0f / (0.030f * kSampleRate); // 30 ms
} // namespace

void Standard::Init(float* buf)
{
    line_.Init(buf, kLineSamples);
}

void Standard::SetRepeats(float knob)
{
    gain_ = kStandardMaxGain * knob;
}

float Standard::Process(float in, float gate)
{
    if(fade_ == 0.0f && target_ != now_)
    {
        next_ = target_;
        fade_ = kFadeStep;
    }
    float out = line_.Tap(now_);
    if(fade_ > 0.0f)
    {
        out += (line_.Tap(next_) - out) * fade_;
        fade_ += kFadeStep;
        if(fade_ >= 1.0f)
        {
            now_  = next_;
            fade_ = 0.0f;
        }
    }
    line_.Write(in + gate * gain_ * out);
    return out;
}

// ------------------------------------------------------------------ Analog

namespace
{
// Low-pass on each repeat: kAnalogHz up to kAnalogDarkAfter seconds, then
// falling with the square root of the time. A real bucket brigade has a
// fixed number of stages, so a longer delay means a slower clock and less
// treble; this is gentler, to keep long delays usable.
constexpr float kAnalogHz        = 3000.0f;
constexpr float kAnalogDarkAfter = 0.4f;
constexpr float kAnalogLowCutHz  = 40.0f;
// DaisySP's Svf damps with 2 (1 - res^0.25) (Source/Filters/svf.cpp:67), so
// this res gives Q 0.707, without a resonant peak.
constexpr float kButterworthRes = 0.00736f;

constexpr float kAnalogLfoHz = 0.8f;
constexpr float kAnalogDepth = Depth(0.0116f, kAnalogLfoHz); // 20 cents
constexpr float kAnalogGlide = 1.0f / (0.060f * kSampleRate);
} // namespace

void Analog::Init(float* buf)
{
    line_.Init(buf, kLineSamples);
    low_pass_.Init(kSampleRate);
    low_pass_.SetDrive(0.0f); // linear: svf.cpp:38
    low_pass_.SetRes(kButterworthRes);
    low_pass_.SetFreq(kAnalogHz);
    low_cut_.SetFreq(kAnalogLowCutHz);
    lfo_.SetFreq(kAnalogLfoHz);
}

void Analog::SetRepeats(float knob)
{
    gain_ = LoopGain(knob);
}

void Analog::SetWobble(float knob)
{
    depth_ = kAnalogDepth * knob * knob;
}

void Analog::SetTime(float samples)
{
    target_             = samples;
    const float seconds = pos_ / kSampleRate;
    low_pass_.SetFreq(seconds <= kAnalogDarkAfter
                          ? kAnalogHz
                          : kAnalogHz * sqrtf(kAnalogDarkAfter / seconds));
}

float Analog::Process(float in, float gate)
{
    pos_ = Glide(pos_, target_, kAnalogGlide, 3.0f, 0.8f);
    low_pass_.Process(line_.TapFrac(pos_ + depth_ * lfo_.Process()));
    const float out = low_cut_.High(low_pass_.Low());
    line_.Write(Saturate(in + gate * gain_ * out));
    return out;
}

// -------------------------------------------------------------------- Tape

namespace
{
constexpr float kTapeHz       = 5000.0f;
constexpr float kTapeLowCutHz = 100.0f;
// The two first-order filters never pass more than 1 / 1.02 (at 707 Hz):
// make up for it, so that the loop gain is what LoopGain() says.
constexpr float kTapeMakeup = 1.0f + kTapeLowCutHz / kTapeHz;

constexpr float kWowHz        = 0.7f;
constexpr float kWowDepth     = Depth(0.0058f, kWowHz); // 10 cents
constexpr float kFlutterHz    = 6.0f;
constexpr float kFlutterDepth = Depth(0.0035f, kFlutterHz); // 6 cents
// Drift: noise through two low-passes. They leave an rms of 0.0040 for
// noise between -1 and 1, so this makes 15 samples rms.
constexpr float kDriftHz    = 1.5f;
constexpr float kDriftDepth = 15.0f / 0.0040f;

constexpr float kTapeGlide = 1.0f / (0.250f * kSampleRate);

// The saturation's working point, in units of kSatLevel, off centre for a
// little second harmonic. kBiasSlope is SoftClip's slope there.
constexpr float kBias      = 0.2f;
constexpr float kBiasDen   = 27.0f + 9.0f * kBias * kBias;
constexpr float kBiasOut   = kBias * (27.0f + kBias * kBias) / kBiasDen;
constexpr float kBiasSlope = ((27.0f + 3.0f * kBias * kBias) * kBiasDen
                              - 18.0f * kBias * kBias * (27.0f + kBias * kBias))
                             / (kBiasDen * kBiasDen);

float SaturateTape(float x)
{
    const float y = daisysp::SoftClip(x / kSatLevel + kBias) - kBiasOut;
    return y * (kSatLevel / kBiasSlope);
}
} // namespace

void Tape::Init(float* buf)
{
    line_.Init(buf, kLineSamples);
    low_pass_.SetFreq(kTapeHz);
    low_cut_.SetFreq(kTapeLowCutHz);
    wow_.SetFreq(kWowHz);
    flutter_.SetFreq(kFlutterHz);
    drift_[0].SetFreq(kDriftHz);
    drift_[1].SetFreq(kDriftHz);
}

void Tape::SetRepeats(float knob)
{
    gain_ = kTapeMakeup * LoopGain(knob);
}

float Tape::Wobble()
{
    noise_            = noise_ * 1664525u + 1013904223u; // Numerical Recipes' LCG
    const float white = static_cast<float>(static_cast<int32_t>(noise_)) / 2147483648.0f;
    const float drift = drift_[1].Low(drift_[0].Low(white));
    return kWowDepth * wow_.Process() + kFlutterDepth * flutter_.Process()
           + kDriftDepth * drift;
}

float Tape::Process(float in, float gate)
{
    pos_            = Glide(pos_, target_, kTapeGlide, 1.0f, 0.5f);
    const float raw = line_.TapFrac(pos_ + depth_ * Wobble());
    const float out = low_cut_.High(low_pass_.Low(raw));
    line_.Write(SaturateTape(in + gate * gain_ * out));
    return out;
}
} // namespace echo
