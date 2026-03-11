#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout
TextureSynthAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // OSC 1
    params.push_back (std::make_unique<juce::AudioParameterFloat>  ("osc1Level",  "OSC1 Level",  0.0f, 1.0f, 0.8f));
    params.push_back (std::make_unique<juce::AudioParameterFloat>  ("osc1Morph",  "OSC1 Morph",  0.0f, 1.0f, 0.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat>  ("osc1Tune",   "OSC1 Tune",  -24.0f, 24.0f, 0.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat>  ("osc1Detune", "OSC1 Detune",-100.0f, 100.0f, 0.0f));
    params.push_back (std::make_unique<juce::AudioParameterChoice> ("osc1WaveA",  "OSC1 Wave A",
        juce::StringArray {"Sine", "Triangle", "Sawtooth", "Square"}, 0));
    params.push_back (std::make_unique<juce::AudioParameterChoice> ("osc1WaveB",  "OSC1 Wave B",
        juce::StringArray {"Sine", "Triangle", "Sawtooth", "Square"}, 2));

    // OSC 2
    params.push_back (std::make_unique<juce::AudioParameterFloat>  ("osc2Level",  "OSC2 Level",  0.0f, 1.0f, 0.4f));
    params.push_back (std::make_unique<juce::AudioParameterFloat>  ("osc2Morph",  "OSC2 Morph",  0.0f, 1.0f, 0.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat>  ("osc2Tune",   "OSC2 Tune",  -24.0f, 24.0f, 0.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat>  ("osc2Detune", "OSC2 Detune",-100.0f, 100.0f, 7.0f));
    params.push_back (std::make_unique<juce::AudioParameterChoice> ("osc2WaveA",  "OSC2 Wave A",
        juce::StringArray {"Sine", "Triangle", "Sawtooth", "Square"}, 0));
    params.push_back (std::make_unique<juce::AudioParameterChoice> ("osc2WaveB",  "OSC2 Wave B",
        juce::StringArray {"Sine", "Triangle", "Sawtooth", "Square"}, 1));

    // Envelope
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("attack",  "Attack",
        juce::NormalisableRange<float> (0.001f, 8.0f, 0.001f, 0.4f), 0.5f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("decay",   "Decay",
        juce::NormalisableRange<float> (0.001f, 4.0f, 0.001f, 0.4f), 0.3f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("sustain", "Sustain",  0.0f, 1.0f, 0.7f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("release", "Release",
        juce::NormalisableRange<float> (0.01f, 8.0f, 0.001f, 0.4f), 1.5f));

    // Filter
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("filterCutoff", "Filter Cutoff",
        juce::NormalisableRange<float> (20.0f, 20000.0f, 1.0f, 0.3f), 8000.0f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("filterRes", "Filter Resonance", 0.0f, 1.0f, 0.0f));

    // LFO
    params.push_back (std::make_unique<juce::AudioParameterFloat>  ("lfoRate",   "LFO Rate",
        juce::NormalisableRange<float> (0.01f, 10.0f, 0.01f, 0.5f), 0.3f));
    params.push_back (std::make_unique<juce::AudioParameterFloat>  ("lfoDepth",  "LFO Depth",  0.0f, 1.0f, 0.0f));
    params.push_back (std::make_unique<juce::AudioParameterChoice> ("lfoTarget", "LFO Target",
        juce::StringArray {"None", "Pitch", "Filter", "Volume"}, 0));

    // Reverb
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("reverbRoom",  "Reverb Room",   0.0f, 1.0f, 0.5f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("reverbDamp",  "Reverb Damping",0.0f, 1.0f, 0.5f));
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("reverbMix",   "Reverb Mix",    0.0f, 1.0f, 0.3f));

    // Master
    params.push_back (std::make_unique<juce::AudioParameterFloat> ("masterGain", "Master Gain",   0.0f, 1.0f, 0.8f));

    return { params.begin(), params.end() };
}

//==============================================================================
TextureSynthAudioProcessor::TextureSynthAudioProcessor()
    : AudioProcessor (BusesProperties()
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "TextureSynth", createParameterLayout())
{
    for (int i = 0; i < numVoices; ++i)
        synth.addVoice (new TextureSynthVoice());

    synth.addSound (new TextureSynthSound());
}

TextureSynthAudioProcessor::~TextureSynthAudioProcessor() {}

//==============================================================================
void TextureSynthAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    synth.setCurrentPlaybackSampleRate (sampleRate);

    for (int i = 0; i < synth.getNumVoices(); ++i)
        if (auto* v = dynamic_cast<TextureSynthVoice*>(synth.getVoice(i)))
            v->prepareToPlay (sampleRate, samplesPerBlock, 2);

    juce::dsp::ProcessSpec spec;
    spec.sampleRate       = sampleRate;
    spec.maximumBlockSize = (juce::uint32)samplesPerBlock;
    spec.numChannels      = 2;
    reverb.prepare (spec);
    updateReverb();
}

void TextureSynthAudioProcessor::releaseResources() {}

#ifndef JucePlugin_PreferredChannelConfigurations
bool TextureSynthAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}
#endif

void TextureSynthAudioProcessor::updateVoiceParameters()
{
    auto waveType = [](int idx) -> WaveType {
        return static_cast<WaveType>(juce::jlimit (0, 3, idx));
    };

    float osc1Level  = *apvts.getRawParameterValue ("osc1Level");
    float osc1Morph  = *apvts.getRawParameterValue ("osc1Morph");
    float osc1Tune   = *apvts.getRawParameterValue ("osc1Tune");
    float osc1Detune = *apvts.getRawParameterValue ("osc1Detune");
    WaveType o1A = waveType ((int)*apvts.getRawParameterValue ("osc1WaveA"));
    WaveType o1B = waveType ((int)*apvts.getRawParameterValue ("osc1WaveB"));

    float osc2Level  = *apvts.getRawParameterValue ("osc2Level");
    float osc2Morph  = *apvts.getRawParameterValue ("osc2Morph");
    float osc2Tune   = *apvts.getRawParameterValue ("osc2Tune");
    float osc2Detune = *apvts.getRawParameterValue ("osc2Detune");
    WaveType o2A = waveType ((int)*apvts.getRawParameterValue ("osc2WaveA"));
    WaveType o2B = waveType ((int)*apvts.getRawParameterValue ("osc2WaveB"));

    float attack  = *apvts.getRawParameterValue ("attack");
    float decay   = *apvts.getRawParameterValue ("decay");
    float sustain = *apvts.getRawParameterValue ("sustain");
    float release = *apvts.getRawParameterValue ("release");

    float cutoff = *apvts.getRawParameterValue ("filterCutoff");
    float res    = *apvts.getRawParameterValue ("filterRes");

    float lfoRate   = *apvts.getRawParameterValue ("lfoRate");
    float lfoDepth  = *apvts.getRawParameterValue ("lfoDepth");
    int   lfoTarget = (int)*apvts.getRawParameterValue ("lfoTarget");

    float masterGain = *apvts.getRawParameterValue ("masterGain");

    for (int i = 0; i < synth.getNumVoices(); ++i)
        if (auto* v = dynamic_cast<TextureSynthVoice*>(synth.getVoice(i)))
            v->setParameters (osc1Level, osc1Morph, o1A, o1B, osc1Tune, osc1Detune,
                              osc2Level, osc2Morph, o2A, o2B, osc2Tune, osc2Detune,
                              attack, decay, sustain, release,
                              cutoff, res,
                              lfoRate, lfoDepth, lfoTarget,
                              masterGain);
}

void TextureSynthAudioProcessor::updateReverb()
{
    reverbParams.roomSize   = *apvts.getRawParameterValue ("reverbRoom");
    reverbParams.damping    = *apvts.getRawParameterValue ("reverbDamp");
    reverbParams.wetLevel   = *apvts.getRawParameterValue ("reverbMix");
    reverbParams.dryLevel   = 1.0f - reverbParams.wetLevel;
    reverbParams.width      = 1.0f;
    reverbParams.freezeMode = 0.0f;
    reverb.setParameters (reverbParams);
}

void TextureSynthAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer,
                                               juce::MidiBuffer& midiMessages)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();

    updateVoiceParameters();
    updateReverb();

    synth.renderNextBlock (buffer, midiMessages, 0, buffer.getNumSamples());

    juce::dsp::AudioBlock<float>    block (buffer);
    juce::dsp::ProcessContextReplacing<float> ctx (block);
    reverb.process (ctx);
}

//==============================================================================
void TextureSynthAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void TextureSynthAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xmlState (getXmlFromBinary (data, sizeInBytes));
    if (xmlState && xmlState->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xmlState));
}

//==============================================================================
juce::AudioProcessorEditor* TextureSynthAudioProcessor::createEditor()
{
    return new TextureSynthAudioProcessorEditor (*this);
}

//==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new TextureSynthAudioProcessor();
}
