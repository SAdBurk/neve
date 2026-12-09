#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    using namespace juce;
    auto db = [] (const char* id, const char* name, float lo, float hi, float step, float def)
    {
        return std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, NormalisableRange<float> (lo, hi, step), def,
                                                      AudioParameterFloatAttributes().withLabel ("dB"));
    };
    auto choice = [] (const char* id, const char* name, const StringArray& items, int def)
    {
        return std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, items, def);
    };

    return { db ("gain", "Gain", -20.0f, 30.0f, 5.0f, 0.0f),
             choice ("hpf", "High Pass", { "Off", "50 Hz", "80 Hz", "160 Hz", "300 Hz" }, 0),
             choice ("lowFreq", "Low Freq", { "Off", "35 Hz", "60 Hz", "110 Hz", "220 Hz" }, 2),
             db ("lowGain", "Low", -16.0f, 16.0f, 0.1f, 0.0f),
             choice ("midFreq", "Mid Freq", { "360 Hz", "700 Hz", "1.6 kHz", "3.2 kHz", "4.8 kHz", "7.2 kHz" }, 2),
             db ("midGain", "Mid", -18.0f, 18.0f, 0.1f, 0.0f),
             db ("highGain", "High 12k", -16.0f, 16.0f, 0.1f, 0.0f),
             std::make_unique<AudioParameterBool> (ParameterID { "eqIn", 1 }, "EQ In", true),
             std::make_unique<AudioParameterBool> (ParameterID { "phase", 1 }, "Phase", false),
             db ("output", "Output", -24.0f, 12.0f, 0.1f, 0.0f) };
}

// Class-A gain stage: a biased tanh clips asymmetrically (mostly 2nd harmonic). Unity small-signal gain.
float preamp (float x)
{
    constexpr float k = 0.5f, bias = 0.2f, tb = 0.099668f; // tb = tanh (k * bias)
    return (std::tanh (k * (x + bias)) - tb) / (k * (1.0f - tb * tb));
}

// Output transformer: gentler symmetric saturation (3rd harmonic) with more headroom.
float transformer (float x) { return 4.0f * std::tanh (0.25f * x); }

template <typename Fn>
void shape (juce::dsp::AudioBlock<float>& block, Fn fn)
{
    for (size_t ch = 0; ch < block.getNumChannels(); ++ch)
    {
        auto* d = block.getChannelPointer (ch);
        for (size_t i = 0; i < block.getNumSamples(); ++i)
            d[i] = fn (d[i]);
    }
}
} // namespace

Purr73Processor::Purr73Processor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo())
                                       .withOutput ("Output", juce::AudioChannelSet::stereo())),
      apvts (*this, nullptr, "Purr73", createLayout())
{
    // Each filter's channels share one coefficient set; start them as pass-through of the right order.
    for (auto* f : { &dcBlock, &hpf1 })
        f->state = new juce::dsp::IIR::Coefficients<float> (1, 0, 1, 0);
    for (auto* f : { &hpf2, &lowShelf, &midPeak, &highShelf })
        f->state = new juce::dsp::IIR::Coefficients<float> (1, 0, 0, 1, 0, 0);
}

bool Purr73Processor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    return (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo())
        && layouts.getMainInputChannelSet() == out;
}

void Purr73Processor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    const auto channels = (juce::uint32) getTotalNumOutputChannels();
    oversampling = std::make_unique<juce::dsp::Oversampling<float>> (channels, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true);
    oversampling->initProcessing ((size_t) samplesPerBlock);
    setLatencySamples ((int) oversampling->getLatencyInSamples());

    const auto factor = (juce::uint32) oversampling->getOversamplingFactor();
    osRate = sampleRate * factor;
    for (auto* f : { &dcBlock, &hpf1, &hpf2, &lowShelf, &midPeak, &highShelf })
        f->prepare ({ osRate, (juce::uint32) samplesPerBlock * factor, channels });

    *dcBlock.state = juce::dsp::IIR::ArrayCoefficients<float>::makeFirstOrderHighPass (osRate, 10.0f);
    updateFilters();
    lastGain = inputGain();
    lastOut = outputGain();
}

void Purr73Processor::updateFilters()
{
    using AC = juce::dsp::IIR::ArrayCoefficients<float>;
    static constexpr float hpfHz[] { 0, 50, 80, 160, 300 }, lowHz[] { 0, 35, 60, 110, 220 },
                           midHz[] { 360, 700, 1600, 3200, 4800, 7200 };
    const auto eq = [this] (const char* id) { return juce::Decibels::decibelsToGain (param ("eqIn") > 0.5f ? param (id) : 0.0f); };

    // 18 dB/oct = 3rd-order Butterworth: a 1st-order section plus a Q=1 biquad.
    if (const auto h = (int) param ("hpf"); h > 0)
    {
        *hpf1.state = AC::makeFirstOrderHighPass (osRate, hpfHz[h]);
        *hpf2.state = AC::makeHighPass (osRate, hpfHz[h], 1.0f);
    }
    else
    {
        *hpf1.state = std::array<float, 4> { 1, 0, 1, 0 };
        *hpf2.state = std::array<float, 6> { 1, 0, 0, 1, 0, 0 };
    }

    // Q above 0.707 gives the inductor shelf its bump-then-dip; a gain of 1 (Off) is pass-through.
    const auto l = (int) param ("lowFreq");
    *lowShelf.state = AC::makeLowShelf (osRate, lowHz[juce::jmax (1, l)], 1.0f, l > 0 ? eq ("lowGain") : 1.0f);
    *midPeak.state = AC::makePeakFilter (osRate, midHz[(int) param ("midFreq")], 1.4f, eq ("midGain"));
    *highShelf.state = AC::makeHighShelf (osRate, 12000.0f, 0.707f, eq ("highGain"));
}

void Purr73Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    updateFilters();

    const auto n = buffer.getNumSamples();
    const auto gain = inputGain();
    buffer.applyGainRamp (0, n, lastGain, gain);
    lastGain = gain;

    juce::dsp::AudioBlock<float> block (buffer);
    auto up = oversampling->processSamplesUp (block);
    const juce::dsp::ProcessContextReplacing<float> ctx (up);

    shape (up, preamp);
    for (auto* f : { &dcBlock, &hpf1, &hpf2, &lowShelf, &midPeak, &highShelf })
        f->process (ctx);
    shape (up, transformer);

    oversampling->processSamplesDown (block);

    const auto out = outputGain();
    buffer.applyGainRamp (0, n, lastOut, out);
    lastOut = out;
}

juce::AudioProcessorEditor* Purr73Processor::createEditor() { return new Purr73Editor (*this); }

void Purr73Processor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, dest);
}

void Purr73Processor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size); xml != nullptr && xml->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Purr73Processor(); }
