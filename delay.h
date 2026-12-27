// A delay line whose memory is handed to it, so that the samples can live
// in the external SDRAM and everything else in fast memory.
#pragma once

namespace echo
{
class Line
{
  public:
    // `buf` holds `size` samples and is cleared here: SDRAM isn't at startup.
    void Init(float* buf, int size)
    {
        buf_  = buf;
        size_ = size;
        w_    = 0;
        for(int i = 0; i < size; i++)
            buf_[i] = 0.0f;
    }

    // x[n - d] for d = 1..size, where x[n] is the next Write().
    float Tap(int d) const
    {
        const int i = w_ - d;
        return buf_[i < 0 ? i + size_ : i];
    }

    // Linearly interpolated tap, 1 <= d <= size - 1.
    float TapFrac(float d) const
    {
        const int   di = static_cast<int>(d);
        const float a  = Tap(di);
        return a + (Tap(di + 1) - a) * (d - static_cast<float>(di));
    }

    void Write(float x)
    {
        buf_[w_] = x;
        w_       = w_ + 1 == size_ ? 0 : w_ + 1;
    }

  private:
    float* buf_;
    int    size_;
    int    w_;
};
} // namespace echo
