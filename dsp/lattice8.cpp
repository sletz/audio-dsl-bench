// lattice8: an eighth-order lattice-ladder filter: the forward wave runs down the eight reflection
// coefficients, the backward wave comes back up one sample late, and the output is a weighted sum of the
// backward waves.
struct Lattice8
{
    static constexpr int numInputs = 1, numOutputs = 1;

    float depth = 0.9f;
    float gain = 0.5f;
    float sampleRate;
    static constexpr float K[8] = { 0.92f, -0.85f, 0.7f, -0.62f, 0.48f, -0.35f, 0.22f, -0.12f };
    static constexpr float V[9] = { 0.05f, 0.1f, 0.18f, 0.25f, 0.3f, 0.25f, 0.18f, 0.1f, 0.05f };
    float k[8];
    float b[9];

    void update()
    {
        const float sr = sampleRate;
        for (int i = 0; i < 8; ++i)
            k[i] = depth * K[i];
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
        const float g = gain;
        for (int i = 0; i < n; ++i)
        {
            float f = in1[i], acc = 0.0f;
            for (int j = 7; j >= 0; --j)
            {
                f = f - k[j] * b[j];
                b[j + 1] = k[j] * f + b[j];
                acc += V[j + 1] * b[j + 1];
            }
            b[0] = f;
            out1[i] = (acc + V[0] * f) * g;
        }
    }
};
using Dsp = Lattice8;
