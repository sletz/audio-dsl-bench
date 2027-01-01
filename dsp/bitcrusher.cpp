// bitcrusher: a bit crusher: a counter in whole hertz holds the input at a lower sample rate, and the held
// value is clipped and rounded to a word length that may be fractional. Source: textbook.
struct Bitcrusher
{
    static constexpr int numInputs = 1, numOutputs = 1;

    float rate = 8000.0f;
    float bits = 6.0f;
    float drive = 1.0f;
    float mix = 1.0f;
    float sampleRate;
    float steps, unit, held;
    int hz, full, ph;

    void update()
    {
        const float sr = sampleRate;
        hz = int (rate);
        full = int (sr);
        steps = std::pow (2.0f, bits - 1.0f);
        unit = 1.0f / steps;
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
        const int d = hz, top = full;
        const float st = steps, un = unit, dr = drive, m = mix;
        int c = ph;
        float h = held;
        for (int i = 0; i < n; ++i)
        {
            const float x = in1[i];
            c += d;
            if (c >= top)
            {
                c -= top;
                h = x;
            }
            out1[i] = x * (1.0f - m) + m * (std::floor (std::max (-1.0f, std::min (1.0f, dr * h)) * st + 0.5f) * un);
        }
        ph = c; held = h;
    }
};
using Dsp = Bitcrusher;
