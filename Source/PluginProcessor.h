#pragma once
#include <cmath>
#include <algorithm>
#include <juce_audio_processors/juce_audio_processors.h>
#include "DSP/YinPitchTracker.h"
#include "DSP/PolyBlepOscillator.h"
#include "DSP/MoogLadderFilter.h"
#include "DSP/ModernBassChain.h"

class SubvectAudioProcessor : public juce::AudioProcessor
{
public:
    SubvectAudioProcessor();
    ~SubvectAudioProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    juce::AudioProcessorValueTreeState apvts;

private:
    subvect::YinPitchTracker pitchTracker;
    subvect::PolyBlepOscillator synthOsc;
    subvect::MoogLadderFilter ladderFilter;
    subvect::ModernBassChain modernChain;
    juce::dsp::StateVariableTPTFilter<float> subPreFilter;

    juce::AudioBuffer<float> synthBuffer;
    juce::AudioBuffer<float> modernBuffer;
    juce::AudioBuffer<float> dryBuffer;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SubvectAudioProcessor)
};
