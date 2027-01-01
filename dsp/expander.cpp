// expander: a downward expander: the sliding maximum of the level over the hold time, an attack and release
// one-pole, a gain computer with a 6 dB knee and a 40 dB range. Source: co.expander_N_chan of Faust's
// compressors.lib, one channel.
struct Expander
{
    static constexpr int numInputs = 1, numOutputs = 1;

    float threshold = -4.0f;
    float strength = 2.0f;
    float attack = 0.005f;
    float hold = 0.01f;
    float release = 0.1f;
    float sampleRate;
    float pa, pr, env;
    float buf[4096];
    int used[12], off[12];
    int w;

    void update()
    {
        const float sr = sampleRate;
        pa = std::exp (-1.0f / (attack * sr));
        pr = std::exp (-1.0f / (release * sr));
        const int len = int (hold * sr);
        int sum = 0;
        for (int i = 0; i < 12; ++i)
        {
            used[i] = (len >> i) & 1;
            off[i] = sum;
            sum += used[i] << i;
        }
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
        const float th = threshold, st = strength, ka = pa, kr = pr;
        float e = env;
        int c = w;
        for (int n0 = 0; n0 < n; ++n0)
        {
            const float x = in1[n0];
            float m = std::fabs (x), top = 0.0f;
            for (int i = 0; i < 12; ++i)
            {
                const int size = 1 << i;
                const int p = size + (c & (size - 1));
                const float old = buf[p];
                buf[p] = m;
                if (used[i])
                    top = std::max (top, buf[size + ((c - off[i]) & (size - 1))]);
                m = std::max (m, old);
            }
            c = (c + 1) & 4095;
            const float k = top > e ? ka : kr;
            e = e + (1.0f - k) * (top - e);
            const float lev = 20.0f * std::log10 (std::max (1.175494351e-38f, e));
            float g = 0.0f;
            if (lev <= th - 3.0f)
                g = lev - th;
            else if (lev <= th + 3.0f)
            {
                const float d = lev - th - 3.0f;
                g = d * d * -0.083333333f;
            }
            out1[n0] = x * std::pow (10.0f, 0.05f * std::max (-40.0f, g * st));
        }
        env = e; w = c;
    }
};
using Dsp = Expander;
