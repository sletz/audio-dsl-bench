// lufs: a stereo loudness meter: the K-weighting filter on each channel, the mean square over a sliding
// window, and the level of their sum in units of 100 LUFS (an.loudness_meansquare and an.meansquare2lufs of
// Faust's analyzers.lib, after ITU-R BS.1770).
struct Lufs
{
    static constexpr int numInputs = 2, numOutputs = 1;

    float trim = 0.0f;
    float window = 0.4f;
    float sampleRate;
    float gain, scale, g1, d1, g2, d2;
    int size, w;
    float a1[2], a0[2], b1[2], b0[2], total[2];
    float ring[2][131072];

    void update()
    {
        const float sr = sampleRate;
        gain = std::pow (10.0f, trim / 20.0f);
        const float len = std::floor (window * sr + 0.5f);
        size = int (len);
        scale = 0.86000987f / len;
    }

    void prepare (float rate)
    {
        sampleRate = rate;
        const float pi = 3.14159265358979f;
        g1 = 1.4142135f * std::tan (pi * 1681.7632251f / rate);
        d1 = 1.0f / (1.0f + g1 * (1.0f + 0.5f * g1));
        g2 = 1.998692740f * std::tan (pi * 38.135470876f / rate);
        d2 = 1.0f / (1.0f + g2 * (1.0f + 0.2503271443f * g2));
        update();
    }

    void process (float* const* in, float* const* out, int n)
    {
        const float* in1 = in[0];
        const float* in2 = in[1];
        float* out1 = out[0];
        int p = w;
        for (int i = 0; i < n; ++i)
        {
            const float x[2] = { in1[i] * gain, in2[i] * gain };
            float acc = 0.0f;
            for (int c = 0; c < 2; ++c)
            {
                const float u = (x[c] - a1[c] - 0.5f * (g1 * a1[c] + a0[c])) * d1;
                const float v1 = g1 * u + a1[c];
                const float v0 = g1 * v1 + a0[c];
                const float y = 1.5848931925f * u + 1.2589254118f * v1 + 0.5f * v0;
                a1[c] = 2.0f * v1 - a1[c];
                a0[c] = 2.0f * v0 - a0[c];
                const float z = (y - b1[c] - 0.2503271443f * (g2 * b1[c] + b0[c])) * d2;
                const float q1 = g2 * z + b1[c];
                const float q0 = g2 * q1 + b0[c];
                b1[c] = 2.0f * q1 - b1[c];
                b0[c] = 2.0f * q0 - b0[c];
                const float t = total[c] + z * z;
                total[c] = t;
                ring[c][p] = t;
                acc += t - ring[c][(p - size) & 131071];
            }
            p = (p + 1) & 131071;
            out1[i] = 0.1f * std::log10 (std::max (1.0e-10f, acc * scale));
        }
        w = p;
    }
};
using Dsp = Lufs;
