// korg35: the low-pass filter of the Korg MS-10 and MS-20 in its linear form: three one-pole sections with
// zero-delay feedback. Faust's ve.korg35LPF.
struct Korg35
{
    static constexpr int numInputs = 1, numOutputs = 1;

    float cutoff = 0.5f;
    float q = 4.0f;
    float sampleRate;
    static constexpr float ROOT_HALF = 0.7071067812f;
    float k, a, a2, b2, b3, norm;
    float s1;
    float s2;
    float s3;

    void update()
    {
        const float sr = sampleRate;
        const float g = std::tan (3.1415926535897932f * 2.0f * std::pow (10.0f, 3.0f * cutoff + 1.0f) / sr);
        k = 2.0f * (q - ROOT_HALF) / (10.0f - ROOT_HALF);
        a = g / (1.0f + g);
        a2 = 2.0f * a;
        b2 = -1.0f / (1.0f + g);
        b3 = (k - k * a) / (1.0f + g);
        norm = 1.0f / (1.0f - k * a + k * a * a);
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
        const float k = this->k;
        const float a = this->a;
        const float a2 = this->a2;
        const float b2 = this->b2;
        const float b3 = this->b3;
        const float norm = this->norm;
        float s1 = this->s1;
        float s2 = this->s2;
        float s3 = this->s3;
        for (int i = 0; i < n; ++i)
        {
            const float d1 = in1[i] - s1;
            const float d3 = (d1 * a + s1 + s3 * b3 + s2 * b2) * norm - s3;
            const float y = d3 * a + s3;
            s1 = s1 + d1 * a2;
            s2 = s2 + (y * k - s2) * a2;
            s3 = s3 + d3 * a2;
            out1[i] = y;
        }
        this->s1 = s1;
        this->s2 = s2;
        this->s3 = s3;
    }
};
using Dsp = Korg35;
