// jcrev: Chowning's reverberator: three allpasses in series, then four feedback combs in parallel, mixed to
// four outputs. re.jcrev of Faust's libraries with a gain and a dry and wet mix.
struct Jcrev
{
    static constexpr int numInputs = 1, numOutputs = 4;

    float gain = 1.0f;
    float mix = 0.5f;
    float sampleRate;
    static constexpr int N[4] = { 1601, 1867, 2053, 2251 };
    static constexpr float G[4] = { 0.802f, 0.773f, 0.753f, 0.733f };
    float wet;
    float a0[512], a1[128], a2[64];
    float c[4][4096];
    int w;

    void update()
    {
        const float sr = sampleRate;
        (void) sr;
        wet = mix * gain;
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
        float* out3 = out[2];
        float* out4 = out[3];
        const float we = wet, dr = 1.0f - mix;
        int t = w;
        for (int q = 0; q < n; ++q)
        {
            const float x = in1[q];
            const float o0 = a0[(t - 347) & 511];
            const float v0 = 0.06f * x + 0.7f * o0;
            a0[t & 511] = v0;
            const float o1 = a1[(t - 113) & 127];
            const float v1 = o0 - 0.7f * v0 + 0.7f * o1;
            a1[t & 127] = v1;
            const float o2 = a2[(t - 37) & 63];
            const float v2 = o1 - 0.7f * v1 + 0.7f * o2;
            a2[t & 63] = v2;
            const float s = o2 - 0.7f * v2;
            float y[4];
            for (int i = 0; i < 4; ++i)
            {
                y[i] = c[i][(t - 1) & 4095];
                c[i][t] = s + G[i] * c[i][(t - N[i]) & 4095];
            }
            t = (t + 1) & 4095;
            const float p = y[0] + y[1] + y[2] + y[3];
            const float a = y[1] - y[0] - y[2] + y[3];
            const float dry = x * dr;
            out1[q] = dry + we * p;
            out2[q] = dry - we * p;
            out3[q] = dry + we * a;
            out4[q] = dry - we * a;
        }
        w = t;
    }
};
using Dsp = Jcrev;
