#include "echo.h"
#include <cmath>

namespace echo
{
namespace
{
constexpr float kPi = 3.14159265f;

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
} // namespace echo
