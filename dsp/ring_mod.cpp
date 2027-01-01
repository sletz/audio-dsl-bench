// ring_mod: a ring modulator: the input times a sine carrier, mixed with the input. Textbook form.
struct RingMod
{
    static constexpr int numInputs = 1, numOutputs = 1;

    float freq = 440.0f;
    float mix = 0.8f;
    float sampleRate;
    float inc;
    float ph;

    void update()
    {
        const float sr = sampleRate;
        inc = freq * (1.0f / sr);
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
        const float d = inc, m = mix;
        float p = ph;
        for (int i = 0; i < n; ++i)
        {
            const float x = in1[i];
            p += d;
            p -= std::floor (p);
            out1[i] = x * (1.0f - m) + m * (x * std::sin (6.2831853071795862f * p));
        }
        ph = p;
    }
};
using Dsp = RingMod;
