#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

// Reusable labelled knob component
struct LabelledKnob : public juce::Component
{
    juce::Slider slider { juce::Slider::RotaryVerticalDrag, juce::Slider::NoTextBox };
    juce::Label  label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;

    LabelledKnob (const juce::String& labelText,
                  juce::AudioProcessorValueTreeState& apvts,
                  const juce::String& paramID)
    {
        label.setText (labelText, juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
        label.setFont (juce::Font (10.0f));
        addAndMakeVisible (slider);
        addAndMakeVisible (label);
        attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>
                        (apvts, paramID, slider);
    }

    void resized() override
    {
        auto b = getLocalBounds();
        label.setBounds  (b.removeFromBottom (14));
        slider.setBounds (b);
    }
};

// Reusable labelled combo box
struct LabelledCombo : public juce::Component
{
    juce::ComboBox combo;
    juce::Label    label;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> attachment;

    LabelledCombo (const juce::String& labelText,
                   juce::AudioProcessorValueTreeState& apvts,
                   const juce::String& paramID,
                   const juce::StringArray& choices)
    {
        label.setText (labelText, juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
        label.setFont (juce::Font (10.0f));
        combo.addItemList (choices, 1);
        addAndMakeVisible (combo);
        addAndMakeVisible (label);
        attachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>
                        (apvts, paramID, combo);
    }

    void resized() override
    {
        auto b = getLocalBounds();
        label.setBounds (b.removeFromBottom (14));
        combo.setBounds (b);
    }
};

//==============================================================================
class TextureSynthAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    TextureSynthAudioProcessorEditor (TextureSynthAudioProcessor&);
    ~TextureSynthAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    TextureSynthAudioProcessor& audioProcessor;

    // --- OSC 1 ---
    LabelledKnob osc1Level,  osc1Morph,  osc1Tune,  osc1Detune;
    LabelledCombo osc1WaveA, osc1WaveB;

    // --- OSC 2 ---
    LabelledKnob  osc2Level,  osc2Morph,  osc2Tune,  osc2Detune;
    LabelledCombo osc2WaveA,  osc2WaveB;

    // --- Envelope ---
    LabelledKnob envAttack, envDecay, envSustain, envRelease;

    // --- Filter ---
    LabelledKnob filterCutoff, filterRes;

    // --- LFO ---
    LabelledKnob   lfoRate, lfoDepth;
    LabelledCombo  lfoTarget;

    // --- Reverb ---
    LabelledKnob reverbRoom, reverbDamp, reverbMix;

    // --- Master ---
    LabelledKnob masterGain;

    void drawSectionBox (juce::Graphics& g, juce::Rectangle<int> bounds,
                         const juce::String& title);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TextureSynthAudioProcessorEditor)
};
