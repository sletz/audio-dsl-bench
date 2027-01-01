// elliptic6: a sixth-order elliptic low-pass filter: three second-order sections with trapezoidal integrators
// in series, then a gain. Faust's fi.lowpass6e.
struct Elliptic6
{
    static constexpr int numInputs = 1, numOutputs = 1;

    float freq = 2000.0f;
    float gain = 1.0f;
    float sampleRate;
    static constexpr float W[3] = { 0.7824130468f, 0.8304344432f, 1.0340978714f };
    static constexpr float A1[3] = { 1.0f, 0.6171211299f, 0.1628519657f };
    static constexpr float A0[3] = { 0.4006917004f, 1.0f, 1.0f };
    static constexpr float B2[3] = { 0.0001f, 1.0f, 1.0f };
    static constexpr float B0[3] = { 0.0007076908f, 11.0520521715f, 50.0638070162f };
    float g[3];
    float norm[3];
    float s1[3];
    float s0[3];

    void update()
    {
        const float sr = sampleRate;
        const float t = std::tan (std::max (0.0f, std::min (3.1415926535897932f * freq / sr, 0.499f * 3.1415926535897932f)));
        for (int k = 0; k < 3; ++k)
        {
            g[k] = W[k] * t;
            norm[k] = 1.0f / (1.0f + g[k] * (A1[k] + g[k] * A0[k]));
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
        const float gain = this->gain;
        for (int i = 0; i < n; ++i)
        {
            float x = in1[i];
            for (int k = 0; k < 3; ++k)
            {
                const float u = (x - A1[k] * s1[k] - A0[k] * (g[k] * s1[k] + s0[k])) * norm[k];
                const float v1 = g[k] * u + s1[k];
                const float v0 = g[k] * v1 + s0[k];
                s1[k] = 2.0f * v1 - s1[k];
                s0[k] = 2.0f * v0 - s0[k];
                x = B2[k] * u + B0[k] * v0;
            }
            out1[i] = x * gain;
        }
    }
};
using Dsp = Elliptic6;
