// tape_hysteresis: tape magnetisation by the Jiles-Atherton equation, integrated over each sample by one
// fourth-order Runge-Kutta step along a straight change of the field, then a DC blocker. Source: Chowdhury
// 2019, without the bias signal and the oversampling.
struct TapeHysteresis
{
    static constexpr int numInputs = 1, numOutputs = 1;

    float drive = 1.5f;
    float coercivity = 27.0f;
    float reversible = 0.17f;
    float level = 2.0f;
    float sampleRate;
    float c1, kp, p;
    float h1, m, x1, y;

    static float slope (float s, float h, float mm, float c, float k, float rev)
    {
        const float q = h + 0.025454545f * mm;
        const float q2 = q * q;
        const bool small = std::fabs (q) < 0.3f;
        const float u = std::max (0.3f, std::fabs (q));
        const float ct = 1.0f / std::tanh (u);
        const float big = ct - 1.0f / u;
        const float nearL = q * (1.0f / 3.0f - q2 * (1.0f / 45.0f - q2 * (2.0f / 945.0f)));
        const float nearP = 1.0f / 3.0f - q2 * (1.0f / 15.0f - q2 * (2.0f / 189.0f));
        const float farP = 1.0f / (u * u) - ct * ct + 1.0f;
        const float lang = small ? nearL : (q < 0.0f ? -big : big);
        const float lp = small ? nearP : farP;
        const float d = lang - mm;
        const float irr = s * d > 0.0f ? c * d / (k * s - d) : 0.0f;
        return (irr + rev * lp) / (1.0f - rev * 0.025454545f * lp);
    }

    void update()
    {
        const float sr = sampleRate;
        c1 = (1.0f - reversible) * 39.285714f;
        kp = (1.0f - reversible) * coercivity * 1.7857143f;
        p = std::pow (0.995f, 44100.0f / sr);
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
        const float dr = drive, c = c1, k = kp, rev = reversible, pd = p, gn = level;
        float hp = h1, mm = m, xp = x1, yy = y;
        for (int i = 0; i < n; ++i)
        {
            const float h = in1[i] * dr;
            const float dh = h - hp;
            const float s = dh < 0.0f ? -1.0f : 1.0f;
            const float hm = hp + 0.5f * dh;
            const float k1 = dh * slope (s, hp, mm, c, k, rev);
            const float k2 = dh * slope (s, hm, mm + 0.5f * k1, c, k, rev);
            const float k3 = dh * slope (s, hm, mm + 0.5f * k2, c, k, rev);
            const float k4 = dh * slope (s, h, mm + k3, c, k, rev);
            mm = std::max (-1.0f, std::min (1.0f, mm + (k1 + 2.0f * k2 + 2.0f * k3 + k4) * (1.0f / 6.0f)));
            hp = h;
            yy = mm - xp + pd * yy;
            xp = mm;
            out1[i] = yy * gn;
        }
        h1 = hp; m = mm; x1 = xp; y = yy;
    }
};
using Dsp = TapeHysteresis;
