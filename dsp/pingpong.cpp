// pingpong: a stereo ping-pong delay: each channel's line is fed by its own input and by the other channel's
// echo, which passes a one-pole lowpass. Textbook form.
struct Pingpong
{
    static constexpr int numInputs = 2, numOutputs = 2;

    float time = 250.0f;
    float feedback = 0.5f;
    float tone = 4000.0f;
    float mix = 0.5f;
    float sampleRate;
    float k;
    int d;
    float yl, yr;
    float bl[65536], br[65536];
    int w;

    void update()
    {
        const float sr = sampleRate;
        k = 1.0f - std::exp (-6.2831853071795862f * tone / sr);
        d = int (std::max (1.0f, std::min (65535.0f, time * (0.001f * sr) + 0.5f)));
    }

    void prepare (float rate)
    {
        sampleRate = rate;

        update();
    }

    void process (float* const* in, float* const* out, int n)
    {
        const float* in1 = in[0];
        const float* in2 = in[1];
        float* out1 = out[0];
        float* out2 = out[1];
        const float a = k, fb = feedback, m = mix;
        const int dl = d;
        float l1 = yl, r1 = yr;
        int c = w;
        for (int i = 0; i < n; ++i)
        {
            const float l = in1[i], r = in2[i];
            l1 = a * bl[(c - dl) & 65535] + (1.0f - a) * l1;
            r1 = a * br[(c - dl) & 65535] + (1.0f - a) * r1;
            bl[c] = l + fb * r1;
            br[c] = r + fb * l1;
            c = (c + 1) & 65535;
            out1[i] = l * (1.0f - m) + m * l1;
            out2[i] = r * (1.0f - m) + m * r1;
        }
        yl = l1; yr = r1; w = c;
    }
};
using Dsp = Pingpong;
