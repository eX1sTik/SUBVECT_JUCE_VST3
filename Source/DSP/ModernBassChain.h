#pragma once
#include <juce_dsp/juce_dsp.h>
#include <cmath>
#include <algorithm>

namespace subvect
{
/**
 * Modern Fusion / Neo-Soul / R&B Parallel Bass Chain:
 *  - Linkwitz-Riley 24 dB/oct Crossover (100 - 200 Hz)
 *  - Low Band: Strictly Mono + Heavy Sub Compression (8:1)
 *  - High Band: Asymmetric Tanh Tube Preamp + Punch Comp (6:1 - 8:1)
 *  - Micro Stereo Chorus applied strictly above 200 Hz
 */
class ModernBassChain
{
public:
    void prepare (const juce::dsp::ProcessSpec& spec)
    {
        lowFilter.prepare (spec);
        highFilter.prepare (spec);
        chorusHp.prepare (spec);
        subComp.prepare (spec);
        highComp.prepare (spec);
        chorus.prepare (spec);

        lowFilter.setType (juce::dsp::LinkwitzRileyFilterType::lowpass);
        highFilter.setType (juce::dsp::LinkwitzRileyFilterType::highpass);
        chorusHp.setType (juce::dsp::StateVariableTPTFilterType::highpass);
        chorusHp.setCutoffFrequency (200.0f);

        subComp.setRatio (8.0f);
        subComp.setThreshold (-20.0f);
        subComp.setAttack (12.0f);
        subComp.setRelease (90.0f);

        highComp.setAttack (18.0f);  // let finger transient punch through
        highComp.setRelease (75.0f); // fast recovery

        chorus.setRate (0.8f);
        chorus.setCentreDelay (8.5f);
        chorus.setFeedback (0.08f);

        setCrossoverHz (135.0f);
    }

    void setCrossoverHz (float freqHz)
    {
        const float f = std::clamp (freqHz, 100.0f, 200.0f);
        lowFilter.setCutoffFrequency (f);
        highFilter.setCutoffFrequency (f);
    }

    void setParameters (float drive01, float compRatio, float tone01, float chorusDepth01)
    {
        drive = 1.0f + std::clamp (drive01, 0.0f, 1.0f) * 6.5f;
        highComp.setRatio (std::clamp (compRatio, 4.0f, 10.0f));
        highComp.setThreshold (-12.0f - drive01 * 14.0f);
        toneGainDb = (tone01 - 0.5f) * 14.0f;
        chorusMix = std::clamp (chorusDepth01, 0.0f, 1.0f) * 0.45f;
        chorus.setDepth (0.08f + chorusDepth01 * 0.35f);
        chorus.setMix (1.0f);
    }

    void process (juce::AudioBuffer<float>& buffer)
    {
        const int numChannels = buffer.getNumChannels();
        const int numSamples = buffer.getNumSamples();

        lowBuf.makeCopyOf (buffer, true);
        highBuf.makeCopyOf (buffer, true);

        juce::dsp::AudioBlock<float> lowBlock (lowBuf);
        juce::dsp::AudioBlock<float> highBlock (highBuf);
        lowFilter.process (juce::dsp::ProcessContextReplacing<float> (lowBlock));
        highFilter.process (juce::dsp::ProcessContextReplacing<float> (highBlock));

        // Force Low Band (< crossover) strictly to Mono before sub compression
        if (numChannels >= 2)
        {
            for (int i = 0; i < numSamples; ++i)
            {
                const float mono = 0.5f * (lowBuf.getSample (0, i) + lowBuf.getSample (1, i));
                lowBuf.setSample (0, i, mono);
                lowBuf.setSample (1, i, mono);
            }
        }
        subComp.process (juce::dsp::ProcessContextReplacing<float> (lowBlock));

        // Tube Preamp Waveshaper (tanh soft clip with subtle even harmonics)
        const float norm = std::tanh (drive);
        const float tiltGain = std::pow (10.0f, toneGainDb / 40.0f);
        for (int ch = 0; ch < numChannels; ++ch)
        {
            auto* data = highBuf.getWritePointer (ch);
            for (int i = 0; i < numSamples; ++i)
            {
                const float x = data[i];
                const float bias = 0.06f * x * x;
                data[i] = (std::tanh (drive * (x + bias)) / norm) * tiltGain;
            }
        }

        highComp.process (juce::dsp::ProcessContextReplacing<float> (highBlock));

        // Micro Stereo Chorus strictly > 200 Hz
        if (chorusMix > 0.001f)
        {
            chorusBuf.makeCopyOf (highBuf, true);
            juce::dsp::AudioBlock<float> cBlock (chorusBuf);
            chorusHp.process (juce::dsp::ProcessContextReplacing<float> (cBlock));
            chorus.process (juce::dsp::ProcessContextReplacing<float> (cBlock));
            for (int ch = 0; ch < numChannels; ++ch)
                highBuf.addFrom (ch, 0, chorusBuf, ch, 0, numSamples, chorusMix);
        }

        buffer.clear();
        for (int ch = 0; ch < numChannels; ++ch)
        {
            buffer.addFrom (ch, 0, lowBuf, ch, 0, numSamples, 1.1f);
            buffer.addFrom (ch, 0, highBuf, ch, 0, numSamples, 0.95f);
        }
    }

private:
    float drive = 3.2f;
    float toneGainDb = 0.0f;
    float chorusMix = 0.12f;

    juce::dsp::LinkwitzRileyFilter<float> lowFilter, highFilter;
    juce::dsp::StateVariableTPTFilter<float> chorusHp;
    juce::dsp::Compressor<float> subComp, highComp;
    juce::dsp::Chorus<float> chorus;
    juce::AudioBuffer<float> lowBuf, highBuf, chorusBuf;
};
} // namespace subvect
