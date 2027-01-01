// cubic_os2: a cubic soft clipper at twice the sample rate: an eight-tap half-band interpolator, the clipper
// on both phases, and the same half-band filter back down.
struct CubicOs2
{
    static constexpr int numInputs = 1, numOutputs = 1;

    float drive = 3.0f;
    float level = 0.7f;
    float sampleRate;
    static constexpr float H[8] = { -0.01f, 0.045f, -0.15f, 0.615f, 0.615f, -0.15f, 0.045f, -0.01f };
    float x[8], e[8], o[5];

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
        const float* in1 = in[0];
        float* out1 = out[0];
        const float g = 0.5f * level, d = drive;
        for (int i = 0; i < n; ++i)
        {
            for (int j = 7; j > 0; --j)
            {
                x[j] = x[j - 1];
                e[j] = e[j - 1];
            }
            for (int j = 4; j > 0; --j)
                o[j] = o[j - 1];
            x[0] = in1[i];
            float up = 0.0f;
            for (int j = 0; j < 8; ++j)
                up += H[j] * x[j];
            const float u = std::max (-1.0f, std::min (1.0f, d * x[3]));
            e[0] = u - u * u * u * (1.0f / 3.0f);
            const float v = std::max (-1.0f, std::min (1.0f, d * up));
            o[0] = v - v * v * v * (1.0f / 3.0f);
            float down = 0.0f;
            for (int j = 0; j < 8; ++j)
                down += H[j] * e[j];
            out1[i] = (o[4] + down) * g;
        }
    }
};
using Dsp = CubicOs2;
