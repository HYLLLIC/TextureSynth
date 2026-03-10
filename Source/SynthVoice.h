#pragma once
#include <JuceHeader.h>
#include "WavetableOscillator.h"

class TextureSynthVoice : public juce::SynthesiserVoice
{
public:
    TextureSynthVoice();

    // Called by the host processor each block to push parameter values in
    void setParameters (float osc1Level, float osc1Morph, WaveType osc1A, WaveType osc1B,
                        float osc1Tune, float osc1Detune,
                        float osc2Level, float osc2Morph, WaveType osc2A, WaveType osc2B,
                        float osc2Tune, float osc2Detune,
                        float attack, float decay, float sustain, float release,
                        float filterCutoff, float filterRes,
                        float lfoRate, float lfoDepth, int lfoTarget,
                        float masterGain);

    bool canPlaySound (juce::SynthesiserSound* s) override;
    void startNote (int midiNote, float velocity, juce::SynthesiserSound*, int pitchWheelPos) override;
    void stopNote  (float velocity, bool allowTailOff) override;
    void pitchWheelMoved (int) override {}
    void controllerMoved (int, int) override {}
    void renderNextBlock (juce::AudioBuffer<float>& buffer, int startSample, int numSamples) override;
    void prepareToPlay (double sampleRate, int samplesPerBlock, int numChannels);

private:
    WavetableOscillator osc1, osc2;
    juce::ADSR           envelope;
    juce::ADSR::Parameters adsrParams;

    // Simple one-pole low-pass filter state
    float filterState = 0.0f;

    // LFO
    float lfoPhase     = 0.0f;
    float lfoRate_     = 0.5f;
    float lfoDepth_    = 0.0f;
    int   lfoTarget_   = 0;  // 0=none, 1=pitch, 2=filter, 3=volume

    // Cached params
    float osc1Level_ = 0.7f, osc2Level_ = 0.3f;
    float filterCutoff_ = 20000.0f, filterRes_ = 0.0f;
    float masterGain_   = 0.8f;
    float currentMidiNote_ = 60.0f;

    // Osc tuning
    float osc1Tune_ = 0.0f, osc1Detune_ = 0.0f;
    float osc2Tune_ = 0.0f, osc2Detune_ = 0.0f;
    float osc1Morph_ = 0.0f, osc2Morph_ = 0.0f;
    WaveType osc1A_ = WaveType::Sine, osc1B_ = WaveType::Sawtooth;
    WaveType osc2A_ = WaveType::Sine, osc2B_ = WaveType::Triangle;

    bool isPrepared = false;
};
