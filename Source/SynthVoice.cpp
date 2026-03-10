#include "SynthVoice.h"
#include "SynthSound.h"

TextureSynthVoice::TextureSynthVoice() {}

bool TextureSynthVoice::canPlaySound (juce::SynthesiserSound* s)
{
    return dynamic_cast<TextureSynthSound*>(s) != nullptr;
}

void TextureSynthVoice::prepareToPlay (double sampleRate, int /*samplesPerBlock*/, int /*numChannels*/)
{
    osc1.setSampleRate (sampleRate);
    osc2.setSampleRate (sampleRate);
    envelope.setSampleRate (sampleRate);
    isPrepared = true;
}

void TextureSynthVoice::setParameters (
    float osc1Level, float osc1Morph, WaveType osc1A, WaveType osc1B,
    float osc1Tune,  float osc1Detune,
    float osc2Level, float osc2Morph, WaveType osc2A, WaveType osc2B,
    float osc2Tune,  float osc2Detune,
    float attack, float decay, float sustain, float release,
    float filterCutoff, float filterRes,
    float lfoRate, float lfoDepth, int lfoTarget,
    float masterGain)
{
    osc1Level_    = osc1Level;
    osc1Morph_    = osc1Morph;
    osc1A_        = osc1A;
    osc1B_        = osc1B;
    osc1Tune_     = osc1Tune;
    osc1Detune_   = osc1Detune;

    osc2Level_    = osc2Level;
    osc2Morph_    = osc2Morph;
    osc2A_        = osc2A;
    osc2B_        = osc2B;
    osc2Tune_     = osc2Tune;
    osc2Detune_   = osc2Detune;

    adsrParams.attack  = attack;
    adsrParams.decay   = decay;
    adsrParams.sustain = sustain;
    adsrParams.release = release;
    envelope.setParameters (adsrParams);

    filterCutoff_ = filterCutoff;
    filterRes_    = filterRes;

    lfoRate_   = lfoRate;
    lfoDepth_  = lfoDepth;
    lfoTarget_ = lfoTarget;

    masterGain_  = masterGain;

    // Push morph and wave type to oscillators
    osc1.setWaves (osc1A_, osc1B_);
    osc1.setMorph (osc1Morph_);
    osc2.setWaves (osc2A_, osc2B_);
    osc2.setMorph (osc2Morph_);
}

void TextureSynthVoice::startNote (int midiNote, float velocity,
                                   juce::SynthesiserSound*, int /*pitchWheel*/)
{
    currentMidiNote_ = (float)midiNote;
    osc1.setFrequency (currentMidiNote_, osc1Tune_, osc1Detune_);
    osc2.setFrequency (currentMidiNote_, osc2Tune_, osc2Detune_);
    osc1.reset();
    osc2.reset();
    envelope.reset();
    envelope.noteOn();
    (void)velocity;
}

void TextureSynthVoice::stopNote (float /*velocity*/, bool allowTailOff)
{
    if (allowTailOff)
        envelope.noteOff();
    else
    {
        envelope.reset();
        clearCurrentNote();
    }
}

void TextureSynthVoice::renderNextBlock (juce::AudioBuffer<float>& buffer,
                                         int startSample, int numSamples)
{
    if (! isVoiceActive()) return;

    const double sr = getSampleRate();
    const float  lfoPhaseInc = (sr > 0.0) ? (float)(lfoRate_ / sr) : 0.0f;

    for (int i = 0; i < numSamples; ++i)
    {
        // LFO (sine)
        float lfoVal = std::sin (juce::MathConstants<float>::twoPi * lfoPhase);
        lfoPhase += lfoPhaseInc;
        if (lfoPhase >= 1.0f) lfoPhase -= 1.0f;

        // Pitch modulation
        float pitchMod = (lfoTarget_ == 1) ? lfoVal * lfoDepth_ * 2.0f : 0.0f;
        osc1.setFrequency (currentMidiNote_ + pitchMod, osc1Tune_, osc1Detune_);
        osc2.setFrequency (currentMidiNote_ + pitchMod, osc2Tune_, osc2Detune_);

        float sample = osc1.getNextSample() * osc1Level_
                     + osc2.getNextSample() * osc2Level_;

        // Simple one-pole low-pass filter
        // Volume mod from LFO
        float volMod = (lfoTarget_ == 3) ? 1.0f + lfoVal * lfoDepth_ * 0.5f : 1.0f;

        // Filter cutoff mod
        float cutoff = filterCutoff_;
        if (lfoTarget_ == 2)
            cutoff = juce::jlimit (20.0f, 20000.0f, cutoff + lfoVal * lfoDepth_ * 8000.0f);

        // One-pole LP: coefficient from cutoff
        float omega  = juce::MathConstants<float>::twoPi * cutoff / (float)sr;
        float coeff  = std::exp (-omega);
        filterState  = filterState * coeff + sample * (1.0f - coeff);
        sample = filterState;

        // ADSR
        float envVal = envelope.getNextSample();
        sample *= envVal * volMod * masterGain_;

        // Write to all channels
        for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
            buffer.addSample (ch, startSample + i, sample);

        if (! envelope.isActive())
        {
            clearCurrentNote();
            break;
        }
    }
}
