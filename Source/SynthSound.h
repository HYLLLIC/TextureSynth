#pragma once
#include <JuceHeader.h>

// Minimal sound object — we handle all MIDI filtering in the voice
class TextureSynthSound : public juce::SynthesiserSound
{
public:
    bool appliesToNote    (int) override { return true; }
    bool appliesToChannel (int) override { return true; }
};
