// Self-check: run `Purr73Tests [snapshot.png]`. Exits non-zero on the first failed check.
#include "../Source/PluginEditor.h"

namespace
{
int failures = 0;

void check (bool ok, const juce::String& what)
{
    std::cout << (ok ? "ok   " : "FAIL ") << what << std::endl;
    failures += ok ? 0 : 1;
}

void set (Purr73Processor& p, const char* id, float value)
{
    auto* param = p.apvts.getParameter (id);
    param->setValueNotifyingHost (param->convertTo0to1 (value));
}

// Level change in dB of a sine through the plugin, measured after it settles. NaN if the output is not finite.
float gainDb (Purr73Processor& p, float hz, float amp)
{
    constexpr double sr = 48000.0;
    constexpr int block = 512;
    p.prepareToPlay (sr, block);
    juce::AudioBuffer<float> buf (2, block);
    juce::MidiBuffer midi;
    double sumSq = 0;
    for (int b = 0, n = 0; b < 60; ++b)
    {
        for (int i = 0; i < block; ++i, ++n)
            for (int ch = 0; ch < 2; ++ch)
                buf.setSample (ch, i, amp * (float) std::sin (juce::MathConstants<double>::twoPi * hz * n / sr));
        p.processBlock (buf, midi);
        for (int i = 0; b >= 30 && i < block; ++i)
            sumSq += (double) buf.getSample (0, i) * buf.getSample (0, i);
    }
    const auto rms = std::sqrt (sumSq / (30.0 * block));
    return std::isfinite (rms) ? juce::Decibels::gainToDecibels ((float) rms) - juce::Decibels::gainToDecibels (amp / std::sqrt (2.0f))
                               : std::numeric_limits<float>::quiet_NaN();
}
} // namespace

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    Purr73Processor p;

    check (std::abs (gainDb (p, 1000, 0.1f)) < 0.2f, "defaults are unity at 1 kHz");
    check (std::abs (gainDb (p, 50, 0.1f)) < 0.3f, "defaults are flat at 50 Hz");

    set (p, "hpf", 4); // 300 Hz
    check (gainDb (p, 50, 0.1f) < -30.0f, "300 Hz high pass cuts 50 Hz by more than 30 dB");
    set (p, "hpf", 0);

    set (p, "highGain", 16);
    check (gainDb (p, 16000, 0.05f) > 10.0f, "high shelf boosts 16 kHz");
    set (p, "eqIn", 0);
    check (std::abs (gainDb (p, 16000, 0.05f)) < 0.3f, "EQ out bypasses the bands");
    set (p, "eqIn", 1);
    set (p, "highGain", 0);

    set (p, "midFreq", 2); // 1.6 kHz
    set (p, "midGain", -18);
    check (gainDb (p, 1600, 0.1f) < -15.0f, "mid band cuts at 1.6 kHz");
    set (p, "midGain", 0);

    set (p, "gain", 10);
    check (std::abs (gainDb (p, 1000, 0.01f) - 10.0f) < 0.3f, "gain adds 10 dB to a quiet signal");
    set (p, "gain", 30);
    const auto driven = gainDb (p, 100, 1.0f);
    check (std::isfinite (driven) && driven < 12.0f, "+30 dB drive on a full-scale signal saturates instead of passing 30 dB");
    set (p, "gain", 0);

    juce::MemoryBlock state;
    set (p, "lowGain", 7);
    p.getStateInformation (state);
    Purr73Processor restored;
    restored.setStateInformation (state.getData(), (int) state.getSize());
    check (std::abs (restored.apvts.getRawParameterValue ("lowGain")->load() - 7.0f) < 0.01f, "state round-trips");
    restored.setStateInformation ("garbage", 7);
    check (std::abs (restored.apvts.getRawParameterValue ("lowGain")->load() - 7.0f) < 0.01f, "garbage state is ignored");

    std::unique_ptr<juce::AudioProcessorEditor> editor (p.createEditor());
    const auto snapshot = editor->createComponentSnapshot (editor->getLocalBounds(), true, 2.0f);
    check (snapshot.isValid(), "editor paints");
    if (argc > 1)
    {
        juce::FileOutputStream out (juce::File::getCurrentWorkingDirectory().getChildFile (argv[1]));
        out.setPosition (0);
        out.truncate();
        juce::PNGImageFormat().writeImageToStream (snapshot, out);
    }

    return failures == 0 ? 0 : 1;
}
