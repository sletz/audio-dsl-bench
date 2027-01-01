// fdn16: a feedback delay network after Jot and Chaigne 1991: sixteen lines of prime length, a gain and a one-
// pole lowpass on each that set the decay, and a Householder feedback matrix.
struct Fdn16
{
    static constexpr int numInputs = 1, numOutputs = 2;

    float decay = 2.0f;
    float damp = 0.3f;
    float mix = 0.4f;
    float sampleRate;
    static constexpr int L[16] = { 1013, 1103, 1193, 1291, 1399, 1499, 1601, 1709, 1823, 1931, 2053, 2179, 2309, 2447, 2591, 2741 };
    float g[16];
    float y[16], st[16];
    float buf[16][4096];
    int w;

    void update()
    {
        const float sr = sampleRate;
        for (int i = 0; i < 16; ++i)
            g[i] = std::pow (10.0f, -3.0f * float (L[i]) / (decay * sr)) * (1.0f - damp);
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
        const float dm = damp, m = mix;
        int c = w;
        for (int q = 0; q < n; ++q)
        {
            const float x = in1[q];
            float total = 0.0f;
            for (int i = 0; i < 16; ++i)
            {
                st[i] = g[i] * y[i] + dm * st[i];
                total += st[i];
            }
            const float back = x - 0.125f * total;
            for (int i = 0; i < 16; ++i)
            {
                y[i] = buf[i][(c - L[i] + 1) & 4095];
                buf[i][c] = st[i] + back;
            }
            c = (c + 1) & 4095;
            float l = 0.0f, r = 0.0f;
            for (int i = 0; i < 8; ++i)
            {
                l += y[2 * i];
                r += y[2 * i + 1];
            }
            out1[q] = x * (1.0f - m) + m * (0.25f * l);
            out2[q] = x * (1.0f - m) + m * (0.25f * r);
        }
        w = c;
    }
};
using Dsp = Fdn16;
