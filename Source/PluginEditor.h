#pragma once

#include "PluginProcessor.h"

// Hardware-style knob: tick scale, knurled body, pointer. Cap colour is the slider's rotarySliderFillColourId.
struct KnobLook : juce::LookAndFeel_V4
{
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float startAngle, float endAngle, juce::Slider&) override;
};

class Purr73Editor : public juce::AudioProcessorEditor
{
public:
    explicit Purr73Editor (Purr73Processor&);
    ~Purr73Editor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Knob
    {
        juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    KnobLook laf;
    std::array<Knob, 8> knobs;
    std::array<juce::ToggleButton, 2> toggles;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>, 2> toggleAttachments;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Purr73Editor)
};
