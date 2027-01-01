// allpass64: 64 equal first-order allpass filters in series, which delay low and high frequencies by different
// times (Abel and Smith 2006), mixed with the dry signal. freq is where one section turns the phase by a
// quarter cycle.
struct Allpass64
{
    static constexpr int numInputs = 1, numOutputs = 1;

    float freq = 1000.0f;
    float mix = 0.5f;
    float sampleRate;
    float a;
    float z[64];

    void update()
    {
        const float sr = sampleRate;
        const float t = std::tan (3.1415926535897932f * freq / sr);
        a = (t - 1.0f) / (t + 1.0f);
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
        const float mix = this->mix;
        const float a = this->a;
        for (int i = 0; i < n; ++i)
        {
            const float x = in1[i];
            float y = x;
            for (int k = 0; k < 64; ++k)
            {
                const float v = a * y + z[k];
                z[k] = y - a * v;
                y = v;
            }
            out1[i] = x * (1.0f - mix) + mix * y;
        }
    }
};
using Dsp = Allpass64;
