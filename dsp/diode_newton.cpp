// diode_newton: the diode clipper of a distortion pedal, a resistor into a capacitor and two diodes: backward
// Euler, with the implicit equation solved by eight Newton steps a sample. Source: Yeh, Abel and Smith 2007.
struct DiodeNewton
{
    static constexpr int numInputs = 1, numOutputs = 1;

    float drive = 8.0f;
    float cutoff = 7200.0f;
    float level = 1.0f;
    float sampleRate;
    float k, v1;

    void update()
    {
        const float sr = sampleRate;
        k = 6.2831853071795862f * cutoff / sr;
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
        const float dr = drive, kc = k, gn = level;
        float z = v1;
        for (int i = 0; i < n; ++i)
        {
            const float vi = in1[i] * dr;
            float v = z;
            for (int j = 0; j < 8; ++j)
            {
                const float e = std::exp (v * 22.075055f);
                const float r = 1.0f / e;
                const float f = v - z + kc * (v - vi + 5.544e-6f * (e - r));
                const float df = 1.0f + kc * (1.0f + 1.2238411e-4f * (e + r));
                v = std::max (-0.7f, std::min (0.7f, v - f / df));
            }
            z = v;
            out1[i] = v * gn;
        }
        v1 = z;
    }
};
using Dsp = DiodeNewton;
