// pwm_blamp: a pulse whose width is moved by a sine, both edges rounded by PolyBLEP, mixed with a triangle
// whose two corners are rounded by PolyBLAMP. After Esqueda, Valimaki and Bilbao 2016.
struct PwmBlamp
{
    static constexpr int numInputs = 0, numOutputs = 1;

    float freq = 220.0f;
    float width = 0.5f;
    float depth = 0.3f;
    float rate = 0.7f;
    float mix = 0.5f;
    float sampleRate;
    float inc, r, slow, corner;
    float ph, lfo;

    static float blep (float p, float inc, float r)
    {
        if (p < inc)
        {
            const float a = 1.0f - p * r;
            return -(a * a);
        }
        if (p > 1.0f - inc)
        {
            const float b = 1.0f + (p - 1.0f) * r;
            return b * b;
        }
        return 0.0f;
    }

    static float blamp (float p, float inc, float r)
    {
        if (p < inc)
        {
            const float a = 1.0f - p * r;
            return a * a * a;
        }
        if (p > 1.0f - inc)
        {
            const float b = 1.0f + (p - 1.0f) * r;
            return b * b * b;
        }
        return 0.0f;
    }

    void update()
    {
        const float sr = sampleRate;
        inc = freq / sr;
        r = 1.0f / inc;
        slow = rate / sr;
        corner = 4.0f / 3.0f * inc;
    }

    void prepare (float rate)
    {
        sampleRate = rate;

        update();
    }

    void process (float* const* in, float* const* out, int n)
    {
        float* out1 = out[0];
        const float d = inc, ri = r, dl = slow, cn = corner, wd = width, dp = depth, m = mix;
        float p = ph, l = lfo;
        for (int i = 0; i < n; ++i)
        {
            p += d;
            p -= std::floor (p);
            l += dl;
            l -= std::floor (l);
            const float w = std::max (0.05f, std::min (0.95f, wd + dp * std::sin (6.2831853071795862f * l)));
            float fall = p + 1.0f - w;
            fall -= std::floor (fall);
            float half = p + 0.5f;
            half -= std::floor (half);
            const float pulse = 2.0f * (fall - p) + 2.0f * w - 1.0f + blep (p, d, ri) - blep (fall, d, ri);
            const float tri = 1.0f - 4.0f * std::fabs (p - 0.5f) + cn * (blamp (p, d, ri) - blamp (half, d, ri));
            out1[i] = (pulse * (1.0f - m) + tri * m) * 0.5f;
        }
        ph = p; lfo = l;
    }
};
using Dsp = PwmBlamp;
