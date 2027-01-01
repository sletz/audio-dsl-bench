// early24: early reflections of a room: a one-pole lowpass into one delay line read at 24 places, each with
// its own gain on the left and on the right. The first 18 times and gains are the table in Moorer 1979.
struct Early24
{
    static constexpr int numInputs = 1, numOutputs = 2;

    float size = 1.0f;
    float width = 0.8f;
    float tone = 8000.0f;
    float mix = 0.5f;
    float sampleRate;
    static constexpr float T[24] = { 0.0043f, 0.0215f, 0.0225f, 0.0268f, 0.027f, 0.0298f, 0.0458f, 0.0485f, 0.0572f, 0.0587f, 0.0595f, 0.0612f, 0.0707f, 0.0708f, 0.0726f, 0.0741f, 0.0753f, 0.0797f, 0.0846f, 0.0891f, 0.0923f, 0.0968f, 0.1012f, 0.1061f };
    static constexpr float G[24] = { 0.841f, 0.504f, 0.491f, 0.379f, 0.38f, 0.346f, 0.289f, 0.272f, 0.192f, 0.193f, 0.217f, 0.181f, 0.18f, 0.181f, 0.176f, 0.142f, 0.167f, 0.134f, 0.121f, 0.118f, 0.106f, 0.099f, 0.093f, 0.087f };
    static constexpr float P[24] = { -0.3f, 0.7f, -0.8f, 0.5f, -0.5f, 0.9f, -0.9f, 0.2f, -0.6f, 1.0f, -0.2f, 0.6f, -1.0f, 0.4f, -0.7f, 0.8f, -0.4f, 0.3f, -0.9f, 0.9f, -0.6f, 0.5f, -0.8f, 0.7f };
    float k;
    int d[24];
    float gl[24], gr[24];
    float buf[8192];
    float lp;
    int w;

    void update()
    {
        const float sr = sampleRate;
        k = 1.0f - std::exp (-6.2831853071795862f * tone / sr);
        for (int i = 0; i < 24; ++i)
        {
            d[i] = int (std::min (8191.0f, size * (T[i] * sr) + 0.5f));
            gl[i] = G[i] * (1.0f - width * std::max (0.0f, P[i]));
            gr[i] = G[i] * (1.0f - width * std::max (0.0f, 0.0f - P[i]));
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
        float* out2 = out[1];
        const float a = k, m = mix;
        float y = lp;
        int c = w;
        for (int s = 0; s < n; ++s)
        {
            const float x = in1[s];
            y = a * x + (1.0f - a) * y;
            buf[c] = y;
            float l = 0.0f, r = 0.0f;
            for (int i = 0; i < 24; ++i)
            {
                const float v = buf[(c - d[i]) & 8191];
                l += v * gl[i];
                r += v * gr[i];
            }
            c = (c + 1) & 8191;
            out1[s] = x * (1.0f - m) + m * l;
            out2[s] = x * (1.0f - m) + m * r;
        }
        lp = y; w = c;
    }
};
using Dsp = Early24;
