#pragma once
#include <cmath>
#include <algorithm>

namespace subvect
{
/**
 * 24 dB/oct 4-pole resonant Moog-style ladder filter with soft tanh saturation
 * in the feedback loop and paired envelope follower for Boss SYB-3/5 sweeps.
 */
class MoogLadderFilter
{
public:
    void prepare (double sampleRate) noexcept
    {
        fs = sampleRate;
        reset();
    }

    void reset() noexcept
    {
        s1 = s2 = s3 = s4 = 0.0f;
        env = 0.0f;
    }

    float updateEnvelope (float inputSample, float sensDecay01) noexcept
    {
        const float sens = 0.4f + sensDecay01 * 2.4f;
        const float rect = std::min (1.0f, std::abs (inputSample) * sens);
        const float attackCoeff = std::exp (-1.0f / (0.004f * static_cast<float> (fs)));
        const float decaySec = 0.045f + sensDecay01 * 0.42f;
        const float releaseCoeff = std::exp (-1.0f / (decaySec * static_cast<float> (fs)));

        if (rect > env) env = attackCoeff * env + (1.0f - attackCoeff) * rect;
        else            env = releaseCoeff * env + (1.0f - releaseCoeff) * rect;
        return env;
    }

    float processSample (float x, float cutoffHz, float resonance01) noexcept
    {
        const float fc = std::clamp (cutoffHz, 55.0f, static_cast<float> (fs) * 0.42f);
        const float g = std::tan (3.14159265f * fc / static_cast<float> (fs));
        const float G = g / (1.0f + g);
        const float k = std::clamp (resonance01, 0.0f, 0.98f) * 3.85f;

        const float fb = k * s4;
        const float u = std::tanh (x - fb);

        const float v1 = (u - s1) * G; const float y1 = v1 + s1; s1 = y1 + v1;
        const float v2 = (y1 - s2) * G; const float y2 = v2 + s2; s2 = y2 + v2;
        const float v3 = (y2 - s3) * G; const float y3 = v3 + s3; s3 = y3 + v3;
        const float v4 = (y3 - s4) * G; const float y4 = v4 + s4; s4 = y4 + v4;
        return y4;
    }

private:
    double fs = 44100.0;
    float s1 = 0.0f, s2 = 0.0f, s3 = 0.0f, s4 = 0.0f;
    float env = 0.0f;
};
} // namespace subvect
