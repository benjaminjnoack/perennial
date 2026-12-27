// The three delays behind SW1. Each is a delay line with its own way of
// reading it, its own filters and saturation in the loop, and the same
// interface:
//   Init        the line's memory, kLineSamples long; clears everything
//   SetRepeats  VR3, 0..1: the loop gain
//   SetWobble   VR4, 0..1: movement of the delay time
//   SetTime     samples, kMinDelay..kMaxDelay
//   Process     one sample. `gate` (0..1) scales the feedback: 0 empties the
//               loop within one delay time.
// The setters are called once per audio block.
#pragma once
#include "daisysp.h"
#include "delay.h"

namespace echo
{
constexpr float kSampleRate = 48000.0f;
constexpr float kMinDelay   = 0.040f * kSampleRate;
constexpr float kMaxDelay   = 2.0f * kSampleRate;
// Room for the wobble on top of the longest delay (under 200 samples).
constexpr int kLineSamples = static_cast<int>(kMaxDelay) + 1000;

// First-order low-pass, -3 dB at `hz` well below half the sample rate.
class OnePole
{
  public:
    void  SetFreq(float hz);
    float Low(float in)
    {
        y_ += a_ * (in - y_);
        return y_;
    }
    float High(float in) { return in - Low(in); }

  private:
    float a_ = 1.0f;
    float y_ = 0.0f;
};

// A sine from 0, `hz` cycles a second.
class Lfo
{
  public:
    void  SetFreq(float hz) { step_ = hz / kSampleRate; }
    float Process();

  private:
    float step_  = 0.0f;
    float phase_ = 0.0f;
};

// Digital: every repeat is the same but quieter. A new time fades in, so
// turning the knob never bends the pitch.
class Standard
{
  public:
    void  Init(float* buf);
    void  SetRepeats(float knob);
    void  SetWobble(float) {}
    void  SetTime(float samples) { target_ = static_cast<int>(samples + 0.5f); }
    float Process(float in, float gate);

  private:
    Line  line_;
    float gain_   = 0.0f;
    int   target_ = 9600;
    int   now_    = 9600; // the tap being heard
    int   next_   = 9600; // the tap fading in
    float fade_   = 0.0f; // 0: only now_
};

// Bucket brigade: each repeat darker and softly saturated, the more so the
// longer the delay. Turning the time bends the pitch.
class Analog
{
  public:
    void  Init(float* buf);
    void  SetRepeats(float knob);
    void  SetWobble(float knob);
    void  SetTime(float samples);
    float Process(float in, float gate);

  private:
    Line          line_;
    daisysp::Svf  low_pass_;
    OnePole       low_cut_;
    Lfo           lfo_;
    float         gain_   = 0.0f;
    float         depth_  = 0.0f; // samples
    float         target_ = 9600.0f;
    float         pos_    = 9600.0f;
};

// Tape: a little darker and thinner each time, slightly asymmetric
// saturation, wow and flutter. Changes speed slowly, like a motor.
class Tape
{
  public:
    void  Init(float* buf);
    void  SetRepeats(float knob);
    void  SetWobble(float knob) { depth_ = knob * knob; }
    void  SetTime(float samples) { target_ = samples; }
    float Process(float in, float gate);

  private:
    float Wobble();

    Line     line_;
    OnePole  low_pass_;
    OnePole  low_cut_;
    Lfo      wow_;
    Lfo      flutter_;
    OnePole  drift_[2];
    uint32_t noise_  = 1;
    float    gain_   = 0.0f;
    float    depth_  = 0.0f; // 0..1
    float    target_ = 9600.0f;
    float    pos_    = 9600.0f;
};
} // namespace echo
