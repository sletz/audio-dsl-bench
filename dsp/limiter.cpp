// limiter: a stereo lookahead limiter: a peak follower on the louder channel, a smoothed gain, and both
// channels delayed by 64 samples.
struct Limiter
{
    static constexpr int numInputs = 2, numOutputs = 2;

    float threshold = 0.2f;
    float attack = 0.0005f;
    float release = 0.1f;
    float sampleRate;
    float rel, att;
    float env, g;
    float dl[64], dr[64];
    int w;

    void update()
    {
        const float sr = sampleRate;
        rel = std::exp (-1.0f / (release * sr));
        att = 1.0f - std::exp (-1.0f / (attack * sr));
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
        const float th = threshold, kr = rel, ka = att;
        float e = env, y = g;
        int p = w;
        for (int i = 0; i < n; ++i)
        {
            const float l = in1[i], r = in2[i];
            e = std::max (std::max (std::fabs (l), std::fabs (r)), e * kr);
            y = ka * std::min (1.0f, th / std::max (1.0e-9f, e)) + (1.0f - ka) * y;
            const float xl = dl[p], xr = dr[p];
            dl[p] = l;
            dr[p] = r;
            p = (p + 1) & 63;
            out1[i] = xl * y;
            out2[i] = xr * y;
        }
        env = e; g = y; w = p;
    }
};
using Dsp = Limiter;
