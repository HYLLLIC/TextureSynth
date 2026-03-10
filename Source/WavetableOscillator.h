#pragma once
#include <JuceHeader.h>

// Waveform types available for morphing
enum class WaveType { Sine = 0, Triangle, Sawtooth, Square, NumTypes };

class WavetableOscillator
{
public:
    static constexpr int tableSize = 2048;

    WavetableOscillator();

    void setSampleRate (double sr) { sampleRate = sr; }

    // Set the base frequency from a MIDI note + semitone offset + cents detune
    void setFrequency (float midiNote, float semitoneOffset, float centsDetune);

    // morph: 0.0 = waveA only, 1.0 = waveB only
    void setWaves (WaveType a, WaveType b) { waveA = a; waveB = b; }
    void setMorph (float m) { morph = juce::jlimit (0.0f, 1.0f, m); }

    // Returns next sample
    float getNextSample();

    void reset() { phase = 0.0f; }

private:
    float lookupWave (WaveType type, float p) const;

    double sampleRate = 44100.0;
    float phase       = 0.0f;
    float phaseDelta  = 0.0f;
    float morph       = 0.0f;

    WaveType waveA = WaveType::Sine;
    WaveType waveB = WaveType::Sawtooth;

    // Pre-computed tables
    std::array<float, tableSize> sineTable;
    std::array<float, tableSize> triTable;
    std::array<float, tableSize> sawTable;
    std::array<float, tableSize> sqTable;

    void buildTables();
};
