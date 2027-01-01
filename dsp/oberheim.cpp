// oberheim: the state-variable filter of the Oberheim SEM with a cubic clipper on its band-pass integrator,
// and its band-stop, band-pass, high-pass and low-pass outputs. Faust's ve.oberheim.
struct Oberheim
{
    static constexpr int numInputs = 1, numOutputs = 4;

    float cutoff = 0.5f;
    float q = 2.0f;
    float sampleRate;
    static constexpr float THIRD = 0.3333333333f;
    float g, g2, fb, norm;
    float s1;
    float s2;

    void update()
    {
        const float sr = sampleRate;
        g = std::tan (3.1415926535897932f * 2.0f * std::pow (10.0f, 3.0f * cutoff + 1.0f) / sr);
        g2 = 2.0f * g;
        fb = 1.0f / q + g;
        norm = 1.0f / (1.0f + g / q + g * g);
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
        const float g = this->g;
        const float g2 = this->g2;
        const float fb = this->fb;
        const float norm = this->norm;
        float s1 = this->s1;
        float s2 = this->s2;
        for (int i = 0; i < n; ++i)
        {
            const float hp = (in1[i] - s2 - s1 * fb) * norm;
            const float v = hp * g;
            const float u = std::max (-1.0f, std::min (1.0f, v + s1));
            const float bp = u - u * u * u * THIRD;
            const float lp = bp * g + s2;
            s1 = v + bp;
            s2 = s2 + bp * g2;
            out1[i] = lp + hp;
            out2[i] = bp;
            out3[i] = hp;
            out4[i] = lp;
        }
        this->s1 = s1;
        this->s2 = s2;
    }
};
using Dsp = Oberheim;
