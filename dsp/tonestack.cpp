// tonestack: the treble, middle and bass network of the 1959 Fender Bassman as one third-order filter (Yeh and
// Smith 2006). Faust's bassman of tonestacks.lib.
struct Tonestack
{
    static constexpr int numInputs = 1, numOutputs = 1;

    float treble = 0.5f;
    float middle = 0.5f;
    float bass = 0.5f;
    float sampleRate;
    static constexpr float C1 = 0.00000000025f;
    static constexpr float C2 = 0.00000002f;
    static constexpr float C3 = 0.00000002f;
    static constexpr float R1 = 250000.0f;
    static constexpr float R2 = 1000000.0f;
    static constexpr float R3 = 25000.0f;
    static constexpr float R4 = 56000.0f;
    float g, al1, gal0, be1, be2, nx, norm;
    float s1;
    float s2;
    float s3;

    void update()
    {
        const float sr = sampleRate;
        const float t = treble;
        const float m = middle;
        const float l = std::exp ((bass - 1.0f) * 3.4f);
        const float b1 = t * C1 * R1 + m * C3 * R3 + l * (C1 * R2 + C2 * R2) + (C1 * R3 + C2 * R3);
        const float b2 = t * (C1 * C2 * R1 * R4 + C1 * C3 * R1 * R4) - m * m * (C1 * C3 * R3 * R3 + C2 * C3 * R3 * R3) + m * (C1 * C3 * R1 * R3 + C1 * C3 * R3 * R3 + C2 * C3 * R3 * R3) + l * (C1 * C2 * R1 * R2 + C1 * C2 * R2 * R4 + C1 * C3 * R2 * R4) + l * m * (C1 * C3 * R2 * R3 + C2 * C3 * R2 * R3) + (C1 * C2 * R1 * R3 + C1 * C2 * R3 * R4 + C1 * C3 * R3 * R4);
        const float b3 = l * m * (C1 * C2 * C3 * R1 * R2 * R3 + C1 * C2 * C3 * R2 * R3 * R4) - m * m * (C1 * C2 * C3 * R1 * R3 * R3 + C1 * C2 * C3 * R3 * R3 * R4) + m * (C1 * C2 * C3 * R1 * R3 * R3 + C1 * C2 * C3 * R3 * R3 * R4) + t * C1 * C2 * C3 * R1 * R3 * R4 - t * m * C1 * C2 * C3 * R1 * R3 * R4 + t * l * C1 * C2 * C3 * R1 * R2 * R4;
        const float a1 = (C1 * R1 + C1 * R3 + C2 * R3 + C2 * R4 + C3 * R4) + m * C3 * R3 + l * (C1 * R2 + C2 * R2);
        const float a2 = m * (C1 * C3 * R1 * R3 - C2 * C3 * R3 * R4 + C1 * C3 * R3 * R3 + C2 * C3 * R3 * R3) + l * m * (C1 * C3 * R2 * R3 + C2 * C3 * R2 * R3) - m * m * (C1 * C3 * R3 * R3 + C2 * C3 * R3 * R3) + l * (C1 * C2 * R2 * R4 + C1 * C2 * R1 * R2 + C1 * C3 * R2 * R4 + C2 * C3 * R2 * R4) + (C1 * C2 * R1 * R4 + C1 * C3 * R1 * R4 + C1 * C2 * R3 * R4 + C1 * C2 * R1 * R3 + C1 * C3 * R3 * R4 + C2 * C3 * R3 * R4);
        const float a3 = l * m * (C1 * C2 * C3 * R1 * R2 * R3 + C1 * C2 * C3 * R2 * R3 * R4) - m * m * (C1 * C2 * C3 * R1 * R3 * R3 + C1 * C2 * C3 * R3 * R3 * R4) + m * (C1 * C2 * C3 * R3 * R3 * R4 + C1 * C2 * C3 * R1 * R3 * R3 - C1 * C2 * C3 * R1 * R3 * R4) + l * C1 * C2 * C3 * R1 * R2 * R4 + C1 * C2 * C3 * R1 * R3 * R4;
        const float r2 = 1.0f / a2;
        const float r3 = 1.0f / a3;
        const float rw = a3 * r2;
        const float al0 = r2 * rw * rw;
        g = a2 * r3 * 0.5f / sr;
        al1 = a1 * r2 * rw;
        gal0 = g * al0;
        be2 = b2 * r2;
        be1 = b1 * r2 * rw;
        nx = b3 * r3 + g * (be2 + g * be1);
        norm = 1.0f / (1.0f + g * (1.0f + g * (al1 + g * al0)));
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
        const float g = this->g;
        const float al1 = this->al1;
        const float gal0 = this->gal0;
        const float be1 = this->be1;
        const float be2 = this->be2;
        const float nx = this->nx;
        const float norm = this->norm;
        float s1 = this->s1;
        float s2 = this->s2;
        float s3 = this->s3;
        for (int i = 0; i < n; ++i)
        {
            const float x = in1[i];
            const float y = (nx * x + s1 + g * (s2 + g * s3)) * norm;
            const float z3 = s3 - gal0 * y;
            const float z2 = g * (be1 * x - al1 * y + z3) + s2;
            const float z1 = g * (be2 * x - y + z2) + s1;
            s1 = 2.0f * z1 - s1;
            s2 = 2.0f * z2 - s2;
            s3 = 2.0f * z3 - s3;
            out1[i] = y;
        }
        this->s1 = s1;
        this->s2 = s2;
        this->s3 = s3;
    }
};
using Dsp = Tonestack;
