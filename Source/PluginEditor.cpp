#include "PluginEditor.h"

SubvectAudioProcessorEditor::SubvectAudioProcessorEditor (SubvectAudioProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    modeBox.addItemList ({ "Synth (SYB)", "Blend", "Modern (Fusion)" }, 1);
    addAndMakeVisible (modeBox);
    modeAttach = std::make_unique<ComboAttach> (processor.apvts, "mode", modeBox);

    setupKnob (cutoffKnob, cutoffLbl, "Cutoff / Tone");
    setupKnob (resKnob,    resLbl,    "Res / Punch");
    setupKnob (subKnob,    subLbl,    "Sub / Octave");
    setupKnob (sensKnob,   sensLbl,   "Sens / Decay");
    setupKnob (mixKnob,    mixLbl,    "Direct / Effect");
    setupKnob (outKnob,    outLbl,    "Output");

    cutoffAttach = std::make_unique<SliderAttach> (processor.apvts, "cutoffTone", cutoffKnob);
    resAttach    = std::make_unique<SliderAttach> (processor.apvts, "resonancePunch", resKnob);
    subAttach    = std::make_unique<SliderAttach> (processor.apvts, "subLevel", subKnob);
    sensAttach   = std::make_unique<SliderAttach> (processor.apvts, "sensDecay", sensKnob);
    mixAttach    = std::make_unique<SliderAttach> (processor.apvts, "mix", mixKnob);
    outAttach    = std::make_unique<SliderAttach> (processor.apvts, "outputLevel", outKnob);

    setSize (640, 380);
}

void SubvectAudioProcessorEditor::setupKnob (juce::Slider& s, juce::Label& l, const juce::String& name)
{
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 64, 18);
    s.setColour (juce::Slider::rotarySliderFillColourId, juce::Colour (0xFFF59E0B));
    s.setColour (juce::Slider::thumbColourId, juce::Colour (0xFFF59E0B));
    addAndMakeVisible (s);

    l.setText (name, juce::dontSendNotification);
    l.setJustificationType (juce::Justification::centred);
    l.setColour (juce::Label::textColourId, juce::Colour (0xFFCBD3DF));
    addAndMakeVisible (l);
}

void SubvectAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xFF0F1218));
    g.setColour (juce::Colour (0xFF232833));
    g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (10.0f), 10.0f, 1.5f);

    g.setColour (juce::Colour (0xFFF2F4F8));
    g.setFont (juce::FontOptions (22.0f, juce::Font::bold));
    g.drawText ("SUBVECT SYB-M1", 28, 22, 260, 30, juce::Justification::left);

    g.setColour (juce::Colour (0xFF8C95A6));
    g.setFont (juce::FontOptions (12.0f));
    g.drawText ("Hybrid Bass Synth & Modern Fusion VST3", 28, 48, 300, 18, juce::Justification::left);
}

void SubvectAudioProcessorEditor::resized()
{
    modeBox.setBounds (getWidth() - 210, 28, 180, 32);

    const int cols = 3;
    const int knobW = 170;
    const int knobH = 115;
    const int startX = 60;
    const int startY = 92;

    juce::Slider* knobs[] = { &cutoffKnob, &resKnob, &subKnob, &sensKnob, &mixKnob, &outKnob };
    juce::Label* labels[] = { &cutoffLbl,  &resLbl,  &subLbl,  &sensLbl,  &mixLbl,  &outLbl };

    for (int i = 0; i < 6; ++i)
    {
        const int r = i / cols;
        const int c = i % cols;
        const int x = startX + c * (knobW + 15);
        const int y = startY + r * (knobH + 22);
        labels[i]->setBounds (x, y, knobW, 18);
        knobs[i]->setBounds (x + 25, y + 18, knobW - 50, knobH - 18);
    }
}
