// supersaw: seven sawtooths a little apart in pitch, each with its step rounded by PolyBLEP, mixed to one
// output.
struct Supersaw
{
    static constexpr int numInputs = 0, numOutputs = 1;

    float freq = 110.0f;
    float detune = 0.01f;
    float sampleRate;
    float inc[7];
    float ph[7];

    void update()
    {
        const float sr = sampleRate;
        for (int k = 0; k < 7; ++k)
            inc[k] = freq * (1.0f + detune * ((float (k) - 3.0f) / 3.0f)) / sr;
    }

    void prepare (float rate)
    {
        sampleRate = rate;

        update();
    }

    void process (float* const* in, float* const* out, int n)
    {
        float* out1 = out[0];
        for (int i = 0; i < n; ++i)
        {
            float acc = 0.0f;
            for (int k = 0; k < 7; ++k)
            {
                const float d = inc[k];
                float p = ph[k] + d;
                p -= std::floor (p);
                ph[k] = p;
                float b = 0.0f;
                if (p < d)
                {
                    const float u = p / d;
                    b = 2.0f * u - u * u - 1.0f;
                }
                else if (p > 1.0f - d)
                {
                    const float u = (p - 1.0f) / d;
                    b = u * u + 2.0f * u + 1.0f;
                }
                acc += 2.0f * p - 1.0f - b;
            }
            out1[i] = acc * 0.125f;
        }
    }
};
using Dsp = Supersaw;
