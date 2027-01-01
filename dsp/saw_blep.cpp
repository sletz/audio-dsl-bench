// saw_blep: a sawtooth whose step is rounded by a two-sample polynomial (PolyBLEP), then a one-pole lowpass.
struct SawBlep
{
    static constexpr int numInputs = 0, numOutputs = 1;

    float freq = 220.0f;
    float cutoff = 4000.0f;
    float sampleRate;
    float inc, a;
    float ph, lp;

    void update()
    {
        const float sr = sampleRate;
        inc = freq / sr;
        a = 1.0f - std::exp (-6.2831853071795862f * cutoff / sr);
    }

    void prepare (float rate)
    {
        sampleRate = rate;

        update();
    }

    void process (float* const* in, float* const* out, int n)
    {
        float* out1 = out[0];
        const float d = inc, k = a;
        float p = ph, y = lp;
        for (int i = 0; i < n; ++i)
        {
            p += d;
            p -= std::floor (p);
            float b = 0.0f;
            if (p < d)
            {
                const float u = p / d;
                b = 2.0f * u - u * u - 1.0f;
            }
            else if (p > 1.0f - d)
            {
                const float u = (p - 1.0f) / d;
                b = u * u + 2.0f * u + 1.0f;
            }
            y = k * (2.0f * p - 1.0f - b) + (1.0f - k) * y;
            out1[i] = y * 0.5f;
        }
        ph = p; lp = y;
    }
};
using Dsp = SawBlep;
