#pragma once
#include <cmath>
#include <algorithm>

namespace subvect
{
/**
 * Alias-free PolyBLEP Sawtooth/Square oscillator + Boss OC-2 inspired
 * Schmitt-trigger flip-flop sub-octave divider (-1 / -2 octaves).
 */
class PolyBlepOscillator
{
public:
    enum class Waveform { Saw = 0, Square = 1, Dual = 2 };

    void prepare (double sampleRate) noexcept
    {
        fs = sampleRate;
        phase = 0.0f;
        subPhase = 0.0f;
        currentFreq = 82.41f;
        schmittHigh = false;
        flipFlop1 = 1.0f;
        flipFlop2 = 1.0f;
    }

    void setGlideSeconds (float seconds) noexcept
    {
        const float s = std::max (0.002f, seconds);
        glideCoeff = std::exp (-1.0f / (s * static_cast<float> (fs)));
    }

    float processSample (float targetFreq,
                         float inputFundamental,
                         Waveform wave,
                         float subLevel,
                         int subOctaves) noexcept
    {
        currentFreq = glideCoeff * currentFreq + (1.0f - glideCoeff) * std::clamp (targetFreq, 28.0f, 500.0f);
        const float dt = std::clamp (currentFreq / static_cast<float> (fs), 0.0001f, 0.25f);

        phase += dt;
        if (phase >= 1.0f) phase -= 1.0f;

        float saw = (2.0f * phase - 1.0f) - polyBlep (phase, dt);

        float sq = phase < 0.5f ? 1.0f : -1.0f;
        sq += polyBlep (phase, dt);
        float p2 = phase + 0.5f;
        if (p2 >= 1.0f) p2 -= 1.0f;
        sq -= polyBlep (p2, dt);

        float mainOsc = saw;
        if (wave == Waveform::Square) mainOsc = sq * 0.85f;
        else if (wave == Waveform::Dual) mainOsc = 0.6f * saw + 0.4f * sq;

        // Analog-style Schmitt trigger sub-octave divider
        constexpr float hiThresh = 0.03f;
        constexpr float loThresh = -0.03f;
        if (!schmittHigh && inputFundamental > hiThresh)
        {
            schmittHigh = true;
            flipFlop1 = -flipFlop1;
            if (flipFlop1 > 0.0f) flipFlop2 = -flipFlop2;
        }
        else if (schmittHigh && inputFundamental < loThresh)
        {
            schmittHigh = false;
        }

        // Phase-locked fallback sub oscillator keeps notes solid on soft sustain
        const float subDiv = (subOctaves == -2) ? 4.0f : 2.0f;
        subPhase += dt / subDiv;
        if (subPhase >= 1.0f) subPhase -= 1.0f;
        const float synthSub = subPhase < 0.5f ? 1.0f : -1.0f;
        const float trigSub = (subOctaves == -2) ? flipFlop2 : flipFlop1;
        const float sub = 0.55f * synthSub + 0.45f * trigSub;

        return mainOsc * (1.0f - subLevel * 0.35f) + sub * subLevel * 0.8f;
    }

private:
    static float polyBlep (float t, float dt) noexcept
    {
        if (t < dt)
        {
            const float x = t / dt;
            return x + x - x * x - 1.0f;
        }
        if (t > 1.0f - dt)
        {
            const float x = (t - 1.0f) / dt;
            return x * x + x + x + 1.0f;
        }
        return 0.0f;
    }

    double fs = 44100.0;
    float phase = 0.0f;
    float subPhase = 0.0f;
    float currentFreq = 82.41f;
    float glideCoeff = 0.998f;
    bool schmittHigh = false;
    float flipFlop1 = 1.0f;
    float flipFlop2 = 1.0f;
};
} // namespace subvect
