// fir256: a direct convolution with 256 fixed taps, a decaying cosine that stands for a short loudspeaker
// response, mixed with the dry signal.
struct Fir256
{
    static constexpr int numInputs = 1, numOutputs = 1;

    float gain = 1.0f;
    float mix = 0.8f;
    float sampleRate;
    int w;
    float c[256];
    float h[256];

    void update()
    {
        const float sr = sampleRate;
        (void) sr;
    }

    void prepare (float rate)
    {
        sampleRate = rate;
        for (int k = 0; k < 256; ++k)
        {
            c[k] = 0.2f * std::exp (-0.015f * float (k)) * std::cos (0.2f * float (k));
        }
        update();
    }

    void process (float* const* in, float* const* out, int n)
    {
        const float* in1 = in[0];
        float* out1 = out[0];
        const float gain = this->gain;
        const float mix = this->mix;
        int w = this->w;
        for (int i = 0; i < n; ++i)
        {
            const float x = in1[i];
            h[w] = x;
            float acc = 0.0f;
            for (int k = 0; k < 256; ++k)
            {
                acc += c[k] * h[(w - k) & 255];
            }
            w = (w + 1) & 255;
            out1[i] = x * (1.0f - mix) + mix * gain * acc;
        }
        this->w = w;
    }
};
using Dsp = Fir256;
