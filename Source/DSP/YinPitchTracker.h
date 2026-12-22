#pragma once
#include <vector>
#include <cmath>
#include <algorithm>

namespace subvect
{
/**
 * Monophonic YIN Pitch Tracker optimized for electric bass fundamentals
 * down to low B0 (30.87 Hz) and low E1 (41.2 Hz) with minimal latency.
 */
class YinPitchTracker
{
public:
    void prepare (double sampleRate, int bufferSize = 1536)
    {
        fs = sampleRate;
        windowSize = bufferSize;
        ringBuffer.assign (static_cast<size_t> (windowSize), 0.0f);
        linearBuffer.assign (static_cast<size_t> (windowSize), 0.0f);
        minLag = std::max (2, static_cast<int> (fs / 420.0));
        maxLag = std::min (windowSize / 2, static_cast<int> (fs / 30.0));
        diff.assign (static_cast<size_t> (maxLag + 1), 0.0f);
        cmndf.assign (static_cast<size_t> (maxLag + 1), 1.0f);
        writePos = 0;
        hopCounter = 0;
        lastFreq = 82.41f;
        lastConfidence = 0.0f;
    }

    void pushSample (float x) noexcept
    {
        ringBuffer[static_cast<size_t> (writePos)] = x;
        writePos = (writePos + 1) % windowSize;

        if (++hopCounter >= 256)
        {
            hopCounter = 0;
            analyze();
        }
    }

    float getFrequency() const noexcept { return lastFreq; }
    float getConfidence() const noexcept { return lastConfidence; }

private:
    void analyze() noexcept
    {
        const int tail = windowSize - writePos;
        for (int i = 0; i < tail; ++i)
            linearBuffer[static_cast<size_t> (i)] = ringBuffer[static_cast<size_t> (writePos + i)];
        for (int i = 0; i < writePos; ++i)
            linearBuffer[static_cast<size_t> (tail + i)] = ringBuffer[static_cast<size_t> (i)];

        float energy = 0.0f;
        for (float s : linearBuffer) energy += s * s;
        const float rms = std::sqrt (energy / static_cast<float> (windowSize));
        if (rms < 0.006f)
        {
            lastConfidence *= 0.85f;
            return;
        }

        const int corrLen = windowSize - maxLag;
        for (int tau = 1; tau <= maxLag; ++tau)
        {
            float sum = 0.0f;
            for (int i = 0; i < corrLen; i += 2)
            {
                const float d = linearBuffer[static_cast<size_t> (i)]
                              - linearBuffer[static_cast<size_t> (i + tau)];
                sum += d * d;
            }
            diff[static_cast<size_t> (tau)] = sum;
        }

        cmndf[0] = 1.0f;
        float runningSum = 0.0f;
        int bestTau = -1;
        float minVal = 1.0f;
        int minTau = minLag;
        constexpr float threshold = 0.15f;

        for (int tau = 1; tau <= maxLag; ++tau)
        {
            runningSum += diff[static_cast<size_t> (tau)];
            const float val = runningSum > 0.0f
                ? (diff[static_cast<size_t> (tau)] * static_cast<float> (tau)) / runningSum
                : 1.0f;
            cmndf[static_cast<size_t> (tau)] = val;

            if (tau >= minLag)
            {
                if (val < minVal) { minVal = val; minTau = tau; }
                if (bestTau == -1 && val < threshold)
                {
                    while (tau + 1 <= maxLag && cmndf[static_cast<size_t> (tau + 1)] < val)
                    {
                        ++tau;
                        runningSum += diff[static_cast<size_t> (tau)];
                        cmndf[static_cast<size_t> (tau)] = runningSum > 0.0f
                            ? (diff[static_cast<size_t> (tau)] * static_cast<float> (tau)) / runningSum
                            : 1.0f;
                    }
                    bestTau = tau;
                    break;
                }
            }
        }

        const int tau = (bestTau != -1) ? bestTau : (minVal < 0.35f ? minTau : -1);
        if (tau <= 0) return;

        // Parabolic interpolation for sub-sample frequency precision
        const float s0 = cmndf[static_cast<size_t> (std::max (0, tau - 1))];
        const float s1 = cmndf[static_cast<size_t> (tau)];
        const float s2 = cmndf[static_cast<size_t> (std::min (maxLag, tau + 1))];
        const float denom = 2.0f * (2.0f * s1 - s2 - s0);
        const float betterTau = std::abs (denom) > 1e-6f ? tau + (s2 - s0) / denom : static_cast<float> (tau);

        if (betterTau > 0.0f)
        {
            lastFreq = static_cast<float> (fs) / betterTau;
            lastConfidence = std::clamp (1.0f - s1, 0.0f, 1.0f);
        }
    }

    double fs = 44100.0;
    int windowSize = 1536;
    int minLag = 100;
    int maxLag = 768;
    int writePos = 0;
    int hopCounter = 0;
    float lastFreq = 82.41f;
    float lastConfidence = 0.0f;

    std::vector<float> ringBuffer, linearBuffer, diff, cmndf;
};
} // namespace subvect
