// foa_rotate: a first-order ambisonic encoder, a rotation of the sound field about its three axes, the
// vertical one turning at a steady speed, and a decoder to four speakers at the corners of a tetrahedron
// (Gerzon 1973).
struct FoaRotate
{
    static constexpr int numInputs = 1, numOutputs = 4;

    float azimuth = 30.0f;
    float elevation = 20.0f;
    float spin = 0.5f;
    float pitch = 15.0f;
    float roll = 10.0f;
    float sampleRate;
    float gx, gy, gz, cr, sr1, cp, sp, inc;
    float ph;

    void update()
    {
        const float sr = sampleRate;
        const float rad = 3.14159265358979f / 180.0f;
        gx = std::cos (azimuth * rad) * std::cos (elevation * rad);
        gy = std::sin (azimuth * rad) * std::cos (elevation * rad);
        gz = std::sin (elevation * rad);
        cr = std::cos (roll * rad);
        sr1 = std::sin (roll * rad);
        cp = std::cos (pitch * rad);
        sp = std::sin (pitch * rad);
        inc = spin / sr;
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
        float* out2 = out[1];
        float* out3 = out[2];
        float* out4 = out[3];
        const float ax = gx, ay = gy, az = gz, c1 = cr, s1 = sr1, c2 = cp, s2 = sp, d = inc;
        float p = ph;
        for (int i = 0; i < n; ++i)
        {
            const float in = in1[i];
            const float x0 = in * ax, y0 = in * ay, z0 = in * az;
            const float y1 = c1 * y0 - s1 * z0;
            const float z1 = s1 * y0 + c1 * z0;
            const float x2 = s2 * z1 + c2 * x0;
            const float z2 = c2 * z1 - s2 * x0;
            p += d;
            p -= std::floor (p);
            const float cy = std::cos (6.2831853071795862f * p);
            const float sy = std::sin (6.2831853071795862f * p);
            const float x3 = cy * x2 - sy * y1;
            const float y3 = sy * x2 + cy * y1;
            const float a = 0.35355339f * (in * 0.70710678f);
            out1[i] = a + 0.4330127f * (x3 + y3 + z2);
            out2[i] = a + 0.4330127f * (x3 - y3 - z2);
            out3[i] = a + 0.4330127f * (y3 - x3 - z2);
            out4[i] = a + 0.4330127f * (z2 - x3 - y3);
        }
        ph = p;
    }
};
using Dsp = FoaRotate;
