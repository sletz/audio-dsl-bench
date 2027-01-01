// hum_notch8: eight notch filters in series at the mains frequency and its harmonics. Each has the transfer
// function of the RBJ cookbook's notch and is built as a state-variable section, which stays accurate in
// single precision at 50 Hz. Faust's fi.svf.notch.
struct HumNotch8
{
    static constexpr int numInputs = 1, numOutputs = 1;

    float freq = 50.0f;
    float q = 20.0f;
    float sampleRate;
    float r;
    float g[8];
    float c[8];
    float norm[8];
    float s1[8];
    float s2[8];

    void update()
    {
        const float sr = sampleRate;
        r = 1.0f / q;
        for (int k = 0; k < 8; ++k)
        {
            const float t = std::tan (std::max (0.0f, std::min (3.1415926535897932f * freq * (float (k) + 1.0f) / sr, 0.499f * 3.1415926535897932f)));
            g[k] = t;
            c[k] = t + r;
            norm[k] = 1.0f / (1.0f + t * (t + r));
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
        const float r = this->r;
        for (int i = 0; i < n; ++i)
        {
            float x = in1[i];
            for (int k = 0; k < 8; ++k)
            {
                const float d1 = g[k] * ((x - c[k] * s1[k] - s2[k]) * norm[k]);
                const float v1 = d1 + s1[k];
                const float d2 = g[k] * v1;
                s1[k] = v1 + d1;
                s2[k] = s2[k] + 2.0f * d2;
                x = x - r * v1;
            }
            out1[i] = x;
        }
    }
};
using Dsp = HumNotch8;
