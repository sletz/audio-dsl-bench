// tape_echo: a tape echo: a long delay whose length wavers with a slow sine, a one-pole lowpass and a tanh in
// the feedback path.
struct TapeEcho
{
    static constexpr int numInputs = 1, numOutputs = 1;

    float time = 300.0f;
    float feedback = 0.5f;
    float tone = 3000.0f;
    float wow = 0.5f;
    float mix = 0.5f;
    float sampleRate;
    float k, inc, ms;
    float ph, lp;
    float buf[65536];
    int w;

    void update()
    {
        const float sr = sampleRate;
        k = 1.0f - std::exp (-6.2831853071795862f * tone / sr);
        inc = 0.8f / sr;
        ms = 0.001f * sr;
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
        const float t = time, wo = wow, fb = feedback, m = mix, a = k, di = inc, scale = ms;
        float p = ph, y = lp;
        int c = w;
        for (int i = 0; i < n; ++i)
        {
            const float x = in1[i];
            p += di;
            p -= std::floor (p);
            const float d = (t + wo * std::sin (6.2831853071795862f * p)) * scale;
            const int id = int (std::max (1.0f, std::min (65000.0f, d)));
            const float fr = d - float (id);
            const float r = buf[(c - id) & 65535] * (1.0f - fr) + buf[(c - id - 1) & 65535] * fr;
            y = a * r + (1.0f - a) * y;
            buf[c] = std::tanh (x + fb * y);
            c = (c + 1) & 65535;
            out1[i] = x * (1.0f - m) + m * y;
        }
        ph = p; lp = y; w = c;
    }
};
using Dsp = TapeEcho;
