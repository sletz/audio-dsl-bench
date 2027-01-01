// lms32: a normalised LMS echo canceller: a 32-tap filter of the far signal, adapted every sample, is
// subtracted from the near signal, and the output is what remains (Widrow and Hoff 1960).
struct Lms32
{
    static constexpr int numInputs = 2, numOutputs = 1;

    float rate = 0.2f;
    float leak = 0.0001f;
    float sampleRate;
    float keep;
    float h[32], buf[64], power;
    int w;

    void update()
    {
        const float sr = sampleRate;
        (void) sr;
        keep = 1.0f - leak;
    }

    void prepare (float rate)
    {
        sampleRate = rate;

        update();
    }

    void process (float* const* in, float* const* out, int n)
    {
        const float* in1 = in[0];
        const float* in2 = in[1];
        float* out1 = out[0];
        const float a = keep, mu = rate;
        float pw = power;
        int p = w;
        for (int i = 0; i < n; ++i)
        {
            const float x = in1[i];
            buf[p] = x;
            float y = 0.0f;
            for (int k = 0; k < 32; ++k)
                y += h[k] * buf[(p - k) & 63];
            const float o = buf[(p - 32) & 63];
            pw += x * x - o * o;
            const float e = in2[i] - y;
            const float g = mu * e / (0.01f + pw);
            for (int k = 0; k < 32; ++k)
                h[k] = a * h[k] + g * buf[(p - k) & 63];
            p = (p + 1) & 63;
            out1[i] = e;
        }
        power = pw; w = p;
    }
};
using Dsp = Lms32;
