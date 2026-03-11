#include "PluginProcessor.h"
#include "PluginEditor.h"

static const juce::StringArray waveChoices { "Sine", "Triangle", "Sawtooth", "Square" };
static const juce::StringArray lfoTargets  { "None", "Pitch", "Filter", "Volume" };

//==============================================================================
TextureSynthAudioProcessorEditor::TextureSynthAudioProcessorEditor (TextureSynthAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p),
      // OSC 1
      osc1Level  ("Level",   p.apvts, "osc1Level"),
      osc1Morph  ("Morph",   p.apvts, "osc1Morph"),
      osc1Tune   ("Tune",    p.apvts, "osc1Tune"),
      osc1Detune ("Detune",  p.apvts, "osc1Detune"),
      osc1WaveA  ("Wave A",  p.apvts, "osc1WaveA", waveChoices),
      osc1WaveB  ("Wave B",  p.apvts, "osc1WaveB", waveChoices),
      // OSC 2
      osc2Level  ("Level",   p.apvts, "osc2Level"),
      osc2Morph  ("Morph",   p.apvts, "osc2Morph"),
      osc2Tune   ("Tune",    p.apvts, "osc2Tune"),
      osc2Detune ("Detune",  p.apvts, "osc2Detune"),
      osc2WaveA  ("Wave A",  p.apvts, "osc2WaveA", waveChoices),
      osc2WaveB  ("Wave B",  p.apvts, "osc2WaveB", waveChoices),
      // Envelope
      envAttack  ("Attack",  p.apvts, "attack"),
      envDecay   ("Decay",   p.apvts, "decay"),
      envSustain ("Sustain", p.apvts, "sustain"),
      envRelease ("Release", p.apvts, "release"),
      // Filter
      filterCutoff ("Cutoff", p.apvts, "filterCutoff"),
      filterRes    ("Res",    p.apvts, "filterRes"),
      // LFO
      lfoRate   ("Rate",   p.apvts, "lfoRate"),
      lfoDepth  ("Depth",  p.apvts, "lfoDepth"),
      lfoTarget ("Target", p.apvts, "lfoTarget", lfoTargets),
      // Reverb
      reverbRoom ("Room",  p.apvts, "reverbRoom"),
      reverbDamp ("Damp",  p.apvts, "reverbDamp"),
      reverbMix  ("Mix",   p.apvts, "reverbMix"),
      // Master
      masterGain ("Gain",  p.apvts, "masterGain")
{
    for (juce::Component* c : std::initializer_list<juce::Component*>{
                                       &osc1Level,  &osc1Morph,  &osc1Tune,  &osc1Detune,
                                       &osc1WaveA,  &osc1WaveB,
                                       &osc2Level,  &osc2Morph,  &osc2Tune,  &osc2Detune,
                                       &osc2WaveA,  &osc2WaveB,
                                       &envAttack,  &envDecay,   &envSustain, &envRelease,
                                       &filterCutoff, &filterRes,
                                       &lfoRate,    &lfoDepth,   &lfoTarget,
                                       &reverbRoom, &reverbDamp, &reverbMix,
                                       &masterGain })
        addAndMakeVisible (c);

    setSize (720, 480);
}

TextureSynthAudioProcessorEditor::~TextureSynthAudioProcessorEditor() {}

//==============================================================================
void TextureSynthAudioProcessorEditor::drawSectionBox (juce::Graphics& g,
                                                        juce::Rectangle<int> b,
                                                        const juce::String& title)
{
    g.setColour (juce::Colour (0xff2a2a3a));
    g.fillRoundedRectangle (b.toFloat(), 6.0f);
    g.setColour (juce::Colour (0xff6060a0));
    g.drawRoundedRectangle (b.toFloat(), 6.0f, 1.0f);
    g.setColour (juce::Colour (0xffaaaacc));
    g.setFont (juce::Font (11.0f, juce::Font::bold));
    g.drawText (title, b.removeFromTop (18), juce::Justification::centred);
}

void TextureSynthAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff14141e));

    auto area = getLocalBounds().reduced (6);
    int row1H = 130, row2H = 100, row3H = 100, pad = 6;

    // OSC 1 box
    drawSectionBox (g, area.withHeight (row1H).withWidth (area.getWidth() / 2 - pad / 2), "OSC 1");
    // OSC 2 box
    drawSectionBox (g, area.withHeight (row1H).withX (area.getX() + area.getWidth() / 2 + pad / 2)
                         .withWidth (area.getWidth() / 2 - pad / 2), "OSC 2");

    auto row2 = area.withY (area.getY() + row1H + pad).withHeight (row2H);
    int thirdW = area.getWidth() / 3;
    drawSectionBox (g, row2.withWidth (thirdW - pad / 2),                                "ENVELOPE");
    drawSectionBox (g, row2.withX (row2.getX() + thirdW).withWidth (thirdW - pad),       "FILTER");
    drawSectionBox (g, row2.withX (row2.getX() + 2 * thirdW + pad / 2).withWidth (thirdW - pad / 2), "LFO");

    auto row3 = area.withY (area.getY() + row1H + row2H + 2 * pad).withHeight (row3H);
    int halfW = area.getWidth() / 2;
    drawSectionBox (g, row3.withWidth (halfW - pad / 2),                                 "REVERB");
    drawSectionBox (g, row3.withX (row3.getX() + halfW + pad / 2).withWidth (halfW - pad / 2), "MASTER");
}

void TextureSynthAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (6);
    int knobH = 70, comboH = 36, titleH = 20;
    int row1H = 130, row2H = 100, row3H = 100, pad = 6;

    // ---- OSC 1 ----
    {
        auto osc1Box = area.withHeight (row1H).withWidth (area.getWidth() / 2 - pad / 2)
                           .withTrimmedTop (titleH).reduced (4);
        int knobW = osc1Box.getWidth() / 6;
        osc1Level.setBounds  (osc1Box.removeFromLeft (knobW).withHeight (knobH));
        osc1Morph.setBounds  (osc1Box.removeFromLeft (knobW).withHeight (knobH));
        osc1Tune.setBounds   (osc1Box.removeFromLeft (knobW).withHeight (knobH));
        osc1Detune.setBounds (osc1Box.removeFromLeft (knobW).withHeight (knobH));
        osc1WaveA.setBounds  (osc1Box.removeFromLeft (knobW).withHeight (comboH + 14));
        osc1WaveB.setBounds  (osc1Box.removeFromLeft (knobW).withHeight (comboH + 14));
    }

    // ---- OSC 2 ----
    {
        auto osc2Box = area.withHeight (row1H)
                           .withX (area.getX() + area.getWidth() / 2 + pad / 2)
                           .withWidth (area.getWidth() / 2 - pad / 2)
                           .withTrimmedTop (titleH).reduced (4);
        int knobW = osc2Box.getWidth() / 6;
        osc2Level.setBounds  (osc2Box.removeFromLeft (knobW).withHeight (knobH));
        osc2Morph.setBounds  (osc2Box.removeFromLeft (knobW).withHeight (knobH));
        osc2Tune.setBounds   (osc2Box.removeFromLeft (knobW).withHeight (knobH));
        osc2Detune.setBounds (osc2Box.removeFromLeft (knobW).withHeight (knobH));
        osc2WaveA.setBounds  (osc2Box.removeFromLeft (knobW).withHeight (comboH + 14));
        osc2WaveB.setBounds  (osc2Box.removeFromLeft (knobW).withHeight (comboH + 14));
    }

    // ---- Row 2 ----
    auto row2 = area.withY (area.getY() + row1H + pad).withHeight (row2H);
    int thirdW = area.getWidth() / 3;

    {
        auto envBox = row2.withWidth (thirdW - pad / 2).withTrimmedTop (titleH).reduced (4);
        int kw = envBox.getWidth() / 4;
        envAttack.setBounds  (envBox.removeFromLeft (kw).withHeight (knobH));
        envDecay.setBounds   (envBox.removeFromLeft (kw).withHeight (knobH));
        envSustain.setBounds (envBox.removeFromLeft (kw).withHeight (knobH));
        envRelease.setBounds (envBox.removeFromLeft (kw).withHeight (knobH));
    }

    {
        auto filtBox = row2.withX (row2.getX() + thirdW)
                           .withWidth (thirdW - pad)
                           .withTrimmedTop (titleH).reduced (4);
        int kw = filtBox.getWidth() / 2;
        filterCutoff.setBounds (filtBox.removeFromLeft (kw).withHeight (knobH));
        filterRes.setBounds    (filtBox.removeFromLeft (kw).withHeight (knobH));
    }

    {
        auto lfoBox = row2.withX (row2.getX() + 2 * thirdW + pad / 2)
                          .withWidth (thirdW - pad / 2)
                          .withTrimmedTop (titleH).reduced (4);
        int kw = lfoBox.getWidth() / 3;
        lfoRate.setBounds   (lfoBox.removeFromLeft (kw).withHeight (knobH));
        lfoDepth.setBounds  (lfoBox.removeFromLeft (kw).withHeight (knobH));
        lfoTarget.setBounds (lfoBox.removeFromLeft (kw).withHeight (comboH + 14));
    }

    // ---- Row 3 ----
    auto row3 = area.withY (area.getY() + row1H + row2H + 2 * pad).withHeight (row3H);
    int halfW = area.getWidth() / 2;

    {
        auto revBox = row3.withWidth (halfW - pad / 2).withTrimmedTop (titleH).reduced (4);
        int kw = revBox.getWidth() / 3;
        reverbRoom.setBounds (revBox.removeFromLeft (kw).withHeight (knobH));
        reverbDamp.setBounds (revBox.removeFromLeft (kw).withHeight (knobH));
        reverbMix.setBounds  (revBox.removeFromLeft (kw).withHeight (knobH));
    }

    {
        auto masterBox = row3.withX (row3.getX() + halfW + pad / 2)
                             .withWidth (halfW - pad / 2)
                             .withTrimmedTop (titleH).reduced (4);
        masterGain.setBounds (masterBox.removeFromLeft (masterBox.getWidth() / 3).withHeight (knobH));
    }
}
