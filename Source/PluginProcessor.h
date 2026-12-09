#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>

// Class-A transformer preamp + inductor-style EQ in the spirit of the classic '73 channel module.
class Purr73Processor : public juce::AudioProcessor
{
public:
    Purr73Processor();

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState apvts;

private:
    void updateFilters();
    float param (const char* id) const { return apvts.getRawParameterValue (id)->load(); }
    float inputGain() const { return juce::Decibels::decibelsToGain (param ("gain")); }
    float outputGain() const { return juce::Decibels::decibelsToGain (param ("output")) * (param ("phase") > 0.5f ? -1.0f : 1.0f); }

    using Filter = juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>, juce::dsp::IIR::Coefficients<float>>;
    Filter dcBlock, hpf1, hpf2, lowShelf, midPeak, highShelf;

    std::unique_ptr<juce::dsp::Oversampling<float>> oversampling;
    double osRate = 192000.0;
    float lastGain = 1.0f, lastOut = 1.0f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Purr73Processor)
};
