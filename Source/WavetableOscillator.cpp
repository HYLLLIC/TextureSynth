#include "WavetableOscillator.h"

WavetableOscillator::WavetableOscillator()
{
    buildTables();
}

void WavetableOscillator::buildTables()
{
    for (int i = 0; i < tableSize; ++i)
    {
        float t = (float)i / (float)tableSize; // 0..1

        sineTable[i] = std::sin (juce::MathConstants<float>::twoPi * t);

        // Triangle: peak at 0.25, trough at 0.75
        triTable[i] = (t < 0.25f)  ?  4.0f * t
                    : (t < 0.75f)  ?  2.0f - 4.0f * t
                                   : -4.0f + 4.0f * t;

        // Sawtooth: ramp up then jump
        sawTable[i] = 2.0f * t - 1.0f;

        // Square
        sqTable[i] = (t < 0.5f) ? 1.0f : -1.0f;
    }
}

void WavetableOscillator::setFrequency (float midiNote, float semitoneOffset, float centsDetune)
{
    float totalMidi = midiNote + semitoneOffset + centsDetune / 100.0f;
    float freq = 440.0f * std::pow (2.0f, (totalMidi - 69.0f) / 12.0f);
    phaseDelta = freq / (float)sampleRate;
}

float WavetableOscillator::lookupWave (WaveType type, float p) const
{
    // p in [0, 1) — linear interpolation across table
    float idx   = p * (float)tableSize;
    int   i0    = (int)idx % tableSize;
    int   i1    = (i0 + 1) % tableSize;
    float frac  = idx - (float)(int)idx;

    switch (type)
    {
        case WaveType::Sine:      return sineTable[i0] + frac * (sineTable[i1] - sineTable[i0]);
        case WaveType::Triangle:  return triTable[i0]  + frac * (triTable[i1]  - triTable[i0]);
        case WaveType::Sawtooth:  return sawTable[i0]  + frac * (sawTable[i1]  - sawTable[i0]);
        case WaveType::Square:    return sqTable[i0]   + frac * (sqTable[i1]   - sqTable[i0]);
        default:                  return 0.0f;
    }
}

float WavetableOscillator::getNextSample()
{
    float sampleA = lookupWave (waveA, phase);
    float sampleB = lookupWave (waveB, phase);
    float out = sampleA + morph * (sampleB - sampleA);

    phase += phaseDelta;
    if (phase >= 1.0f) phase -= 1.0f;

    return out;
}
