// pink_noise: white noise from a linear congruential generator through the third-order 1/f filter of
// no.pink_noise. color fades from the white noise to the pink.
struct PinkNoise
{
    static constexpr int numInputs = 0, numOutputs = 1;

    float color = 1.0f;
    float gain = 1.0f;
    float sampleRate;
    uint32_t seed;
    float k1, k2, k3;

    void update()
    {
        const float sr = sampleRate;
        (void) sr;
    }

    void prepare (float rate)
    {
        sampleRate = rate;

        update();
    }

    void process (float* const* in, float* const* out, int n)
    {
        float* out1 = out[0];
        const float pink = color, white = 1.0f - color, g = gain;
        uint32_t s = seed;
        float a = k1, b = k2, c = k3;
        for (int i = 0; i < n; ++i)
        {
            s = s * 1103515245u + 12345u;
            const float x = float (int32_t (s)) * (1.0f / 2147483647.0f);
            const float k0 = x + 2.494956002f * a - 2.017265875f * b + 0.5221894f * c;
            const float y = 0.049922035f * k0 - 0.095993537f * a + 0.050612699f * b - 0.004408786f * c;
            c = b;
            b = a;
            a = k0;
            out1[i] = (y * pink + x * white) * g;
        }
        seed = s; k1 = a; k2 = b; k3 = c;
    }
};
using Dsp = PinkNoise;
