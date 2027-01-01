// autocorr64: a running autocorrelation at lags 1 to 64, each product averaged by a one-pole filter. The first
// output is the strongest lag over 64, or zero when its strength is under the threshold; the second is that
// strength, relative to the power.
struct Autocorr64
{
    static constexpr int numInputs = 1, numOutputs = 2;

    float time = 0.02f;
    float threshold = 0.05f;
    float sampleRate;
    float a;
    float r[65], buf[128];
    int w;

    void update()
    {
        const float sr = sampleRate;
        a = 1.0f - std::exp (-1.0f / (time * sr));
    }

    void prepare (float rate)
    {
        sampleRate = rate;

        update();
    }

    void process (float* const* in, float* const* out, int n)
    {
        const float* in1 = in[0];
        float* out1 = out[0];
        float* out2 = out[1];
        const float g = a, keep = 1.0f - a, th = threshold;
        int p = w;
        for (int i = 0; i < n; ++i)
        {
            const float x = in1[i];
            buf[p] = x;
            for (int k = 0; k < 65; ++k)
                r[k] = g * (x * buf[(p - k) & 127]) + keep * r[k];
            p = (p + 1) & 127;
            float best = r[1];
            int lag = 1;
            for (int k = 2; k < 65; ++k)
                if (r[k] > best)
                {
                    best = r[k];
                    lag = k;
                }
            const float strength = best / std::max (1.0e-9f, r[0]);
            out1[i] = strength > th ? float (lag) / 64.0f : 0.0f;
            out2[i] = strength;
        }
        w = p;
    }
};
using Dsp = Autocorr64;
