// wavetable: a wavetable oscillator: two tables of 2048 points, read with linear interpolation and crossfaded
// by morph.
struct Wavetable
{
    static constexpr int numInputs = 0, numOutputs = 1;

    float freq = 220.0f;
    float morph = 0.5f;
    float sampleRate;
    float inc;
    float ph;
    float ta[2048], tb[2048];

    void update()
    {
        const float sr = sampleRate;
        inc = freq / sr;
    }

    void prepare (float rate)
    {
        sampleRate = rate;
        for (int i = 0; i < 2048; ++i)
        {
            float a = 0.0f, b = 0.0f;
            for (int h = 0; h < 8; ++h)
                a += std::sin (6.2831853071795862f * float (((h + 1) * i) & 2047) / 2048.0f) / float (h + 1);
            for (int h = 0; h < 4; ++h)
                b += std::sin (6.2831853071795862f * float (((2 * h + 1) * i) & 2047) / 2048.0f) / float (2 * h + 1);
            ta[i] = a;
            tb[i] = b;
        }
        update();
    }

    void process (float* const* in, float* const* out, int n)
    {
        float* out1 = out[0];
        const float d = inc, m = morph;
        float p = ph;
        for (int i = 0; i < n; ++i)
        {
            p += d;
            p -= std::floor (p);
            const float pos = p * 2048.0f;
            const int i0 = int (pos) & 2047;
            const int i1 = (i0 + 1) & 2047;
            const float fr = pos - std::floor (pos);
            const float a = ta[i0] + fr * (ta[i1] - ta[i0]);
            const float b = tb[i0] + fr * (tb[i1] - tb[i0]);
            out1[i] = (a * (1.0f - m) + b * m) * 0.5f;
        }
        ph = p;
    }
};
using Dsp = Wavetable;
