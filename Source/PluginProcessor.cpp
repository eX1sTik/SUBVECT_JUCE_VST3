#include "PluginProcessor.h"
#include "PluginEditor.h"

SubvectAudioProcessor::SubvectAudioProcessor()
    : AudioProcessor (BusesProperties()
        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMETERS", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout SubvectAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;

    // Embedded default patch exported from your SUBVECT web pedal session
    p.push_back (std::make_unique<juce::AudioParameterChoice> ("mode", "Mode", juce::StringArray { "Synth", "Blend", "Modern" }, 1));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  ("modeBlend", "Mode Blend", 0.0f, 1.0f, 0.45f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  ("cutoffTone", "Cutoff / Tone", 0.0f, 1.0f, 0.48f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  ("resonancePunch", "Resonance / Punch", 0.0f, 1.0f, 0.56f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  ("subLevel", "Sub / Octave", 0.0f, 1.0f, 0.42f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  ("sensDecay", "Sens / Decay", 0.0f, 1.0f, 0.52f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  ("mix", "Direct / Effect", 0.0f, 1.0f, 0.72f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  ("outputLevel", "Output Level", 0.0f, 1.4f, 0.85f));

    p.push_back (std::make_unique<juce::AudioParameterChoice> ("waveform", "Osc Waveform", juce::StringArray { "Saw", "Square", "Dual" }, 0));
    p.push_back (std::make_unique<juce::AudioParameterChoice> ("subOctave", "Sub Octave", juce::StringArray { "-1 Oct", "-2 Oct" }, 0));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  ("glide", "Glide (s)", 0.002f, 0.12f, 0.018f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  ("crossoverFreq", "Crossover (Hz)", 100.0f, 200.0f, 135.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  ("drive", "Tanh Drive", 0.0f, 1.0f, 0.36f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  ("compRatio", "Comp Ratio", 4.0f, 10.0f, 7.0f));
    p.push_back (std::make_unique<juce::AudioParameterFloat>  ("chorusDepth", "Chorus >200Hz", 0.0f, 1.0f, 0.28f));
    p.push_back (std::make_unique<juce::AudioParameterBool>   ("bypass", "Bypass", false));

    return { p.begin(), p.end() };
}

void SubvectAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    juce::dsp::ProcessSpec spec { sampleRate, static_cast<juce::uint32> (samplesPerBlock),
                                  static_cast<juce::uint32> (getTotalNumOutputChannels()) };

    pitchTracker.prepare (sampleRate, 1536);
    synthOsc.prepare (sampleRate);
    ladderFilter.prepare (sampleRate);
    modernChain.prepare (spec);

    const int maxCh = std::max (2, getTotalNumOutputChannels());
    dryBuffer.setSize (maxCh, samplesPerBlock);
    synthBuffer.setSize (maxCh, samplesPerBlock);
    modernBuffer.setSize (maxCh, samplesPerBlock);

    subPreFilter.prepare ({ sampleRate, static_cast<juce::uint32> (samplesPerBlock), 1 });
    subPreFilter.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
    subPreFilter.setCutoffFrequency (160.0f);
}

void SubvectAudioProcessor::releaseResources() {}

bool SubvectAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo()
        || layouts.getMainOutputChannelSet() == juce::AudioChannelSet::mono();
}

void SubvectAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    if (apvts.getRawParameterValue ("bypass")->load() > 0.5f)
        return;

    const int numChannels = buffer.getNumChannels();
    const int numSamples = buffer.getNumSamples();

    const int mode = static_cast<int> (apvts.getRawParameterValue ("mode")->load());
    const float modeBlend = apvts.getRawParameterValue ("modeBlend")->load();
    const float cutoffTone = apvts.getRawParameterValue ("cutoffTone")->load();
    const float resPunch = apvts.getRawParameterValue ("resonancePunch")->load();
    const float subLevel = apvts.getRawParameterValue ("subLevel")->load();
    const float sensDecay = apvts.getRawParameterValue ("sensDecay")->load();
    const float mix = apvts.getRawParameterValue ("mix")->load();
    const float outGain = apvts.getRawParameterValue ("outputLevel")->load();
    const auto wave = static_cast<subvect::PolyBlepOscillator::Waveform> (
        static_cast<int> (apvts.getRawParameterValue ("waveform")->load()));
    const int subOct = (apvts.getRawParameterValue ("subOctave")->load() > 0.5f) ? -2 : -1;

    synthOsc.setGlideSeconds (apvts.getRawParameterValue ("glide")->load());
    modernChain.setCrossoverHz (apvts.getRawParameterValue ("crossoverFreq")->load());
    modernChain.setParameters (
        apvts.getRawParameterValue ("drive")->load() * 0.7f + resPunch * 0.45f,
        apvts.getRawParameterValue ("compRatio")->load(),
        cutoffTone,
        apvts.getRawParameterValue ("chorusDepth")->load());

    dryBuffer.makeCopyOf (buffer, true);
    synthBuffer.setSize (numChannels, numSamples, false, true, true);
    modernBuffer.makeCopyOf (buffer, true);

    // Branch 1: Bass Synthesizer (Boss SYB-3/5)
    if (mode != 2)
    {
        const float baseCutoff = 75.0f * std::pow (36.0f, cutoffTone);
        for (int i = 0; i < numSamples; ++i)
        {
            const float inMono = (numChannels >= 2)
                ? 0.5f * (dryBuffer.getSample (0, i) + dryBuffer.getSample (1, i))
                : dryBuffer.getSample (0, i);

            pitchTracker.pushSample (inMono);
            const float env = ladderFilter.updateEnvelope (inMono, sensDecay);
            const float filteredFundamental = subPreFilter.processSample (0, inMono);

            const float rawOsc = synthOsc.processSample (
                pitchTracker.getFrequency(),
                filteredFundamental,
                wave,
                subLevel,
                subOct);

            const float modCutoff = baseCutoff + std::pow (env, 1.15f) * (900.0f + sensDecay * 3800.0f);
            const float synthOut = ladderFilter.processSample (rawOsc, modCutoff, resPunch)
                                 * std::min (1.0f, env * 1.45f) * 0.65f;

            for (int ch = 0; ch < numChannels; ++ch)
                synthBuffer.setSample (ch, i, synthOut);
        }
    }

    // Branch 2: Modern Fusion / Neo-Soul / R&B
    if (mode != 0)
    {
        modernChain.process (modernBuffer);
    }

    // Equal-power mode & Direct/Effect mixing
    float synthW = (mode == 0) ? 1.0f : (mode == 2 ? 0.0f : std::cos (modeBlend * 1.5707963f) * 1.1f);
    float modW   = (mode == 2) ? 1.0f : (mode == 0 ? 0.0f : std::sin (modeBlend * 1.5707963f) * 1.1f);
    const float dryW = std::cos (mix * 1.5707963f);
    const float wetW = std::sin (mix * 1.5707963f);

    for (int ch = 0; ch < numChannels; ++ch)
    {
        auto* out = buffer.getWritePointer (ch);
        const auto* dry = dryBuffer.getReadPointer (ch);
        const auto* syn = synthBuffer.getReadPointer (ch);
        const auto* mod = modernBuffer.getReadPointer (ch);

        for (int i = 0; i < numSamples; ++i)
        {
            const float wet = syn[i] * synthW + mod[i] * modW;
            out[i] = (dry[i] * dryW + wet * wetW) * outGain;
        }
    }
}

void SubvectAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void SubvectAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* SubvectAudioProcessor::createEditor()
{
    return new SubvectAudioProcessorEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SubvectAudioProcessor();
}
