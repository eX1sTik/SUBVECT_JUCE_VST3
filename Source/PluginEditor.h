#pragma once
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"

class SubvectAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit SubvectAudioProcessorEditor (SubvectAudioProcessor&);
    ~SubvectAudioProcessorEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using SliderAttach = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAttach  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    SubvectAudioProcessor& processor;

    juce::ComboBox modeBox;
    juce::Slider cutoffKnob, resKnob, subKnob, sensKnob, mixKnob, outKnob;
    juce::Label cutoffLbl, resLbl, subLbl, sensLbl, mixLbl, outLbl;

    std::unique_ptr<ComboAttach> modeAttach;
    std::unique_ptr<SliderAttach> cutoffAttach, resAttach, subAttach, sensAttach, mixAttach, outAttach;

    void setupKnob (juce::Slider& s, juce::Label& l, const juce::String& name);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SubvectAudioProcessorEditor)
};
