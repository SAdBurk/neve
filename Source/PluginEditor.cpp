#include "PluginEditor.h"

namespace
{
const juce::Colour ink (0xff1c0b2e), pink (0xffff79d0), fur (0xffe3c8ff), gold (0xffffcf3a), knobCap (0xff2e1a44), gainCap (0xffd9468f);

constexpr std::pair<const char*, const char*> knobParams[] {
    { "highGain", "HIGH 12k" }, { "midFreq", "MID FREQ" }, { "midGain", "MID" }, { "lowFreq", "LOW FREQ" },
    { "lowGain", "LOW" },       { "hpf", "HIGH PASS" },    { "gain", "GAIN" },   { "output", "OUTPUT" }
};
constexpr std::pair<const char*, const char*> toggleParams[] { { "eqIn", "EQ IN" }, { "phase", "PHASE FLIP" } };

// Olympinyan: a sitting black cat silhouette with a neon rim, gold eyes and a pink collar.
void drawOlympinyan (juce::Graphics& g, float cx, float top)
{
    const auto y = [top] (float v) { return top + v; };

    juce::Path head, ears, body, tail, tailLine;
    head.addEllipse (cx - 46, y (22), 92, 72);
    ears.addTriangle (cx - 44, y (46), cx - 36, y (2), cx - 10, y (26));
    ears.addTriangle (cx + 44, y (46), cx + 36, y (2), cx + 10, y (26));

    body.startNewSubPath (cx - 26, y (84)); // narrow neck to wide haunches
    body.cubicTo (cx - 32, y (122), cx - 72, y (152), cx - 62, y (196));
    body.cubicTo (cx - 58, y (216), cx - 40, y (222), cx, y (222));
    body.cubicTo (cx + 40, y (222), cx + 58, y (216), cx + 62, y (196));
    body.cubicTo (cx + 72, y (152), cx + 32, y (122), cx + 26, y (84));
    body.closeSubPath();

    tailLine.startNewSubPath (cx + 46, y (214));
    tailLine.cubicTo (cx + 104, y (218), cx + 108, y (152), cx + 86, y (132));
    tailLine.quadraticTo (cx + 76, y (124), cx + 80, y (114));
    juce::PathStrokeType (11.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded).createStrokedPath (tail, tailLine);

    // Glow first, then fill each part on its own so overlaps never cancel out under non-zero winding.
    for (const auto* part : { &tail, &body, &ears, &head })
        juce::DropShadow (pink.withAlpha (0.75f), 14, {}).drawForPath (g, *part);
    g.setColour (juce::Colours::black);
    for (const auto* part : { &tail, &body, &ears, &head })
        g.fillPath (*part);

    juce::Path innerEars;
    innerEars.addTriangle (cx - 37, y (36), cx - 34, y (12), cx - 17, y (28));
    innerEars.addTriangle (cx + 37, y (36), cx + 34, y (12), cx + 17, y (28));
    g.setColour (knobCap);
    g.fillPath (innerEars);

    for (const float side : { -1.0f, 1.0f })
    {
        const float ex = cx + side * 19, ey = y (56);
        juce::Path eye; // almond, outer corner tilted up
        eye.startNewSubPath (ex - side * 13, ey + 2);
        eye.quadraticTo (ex, ey - 11, ex + side * 13, ey - 4);
        eye.quadraticTo (ex, ey + 11, ex - side * 13, ey + 2);
        eye.closeSubPath();
        g.setColour (gold);
        g.fillPath (eye);
        g.setColour (juce::Colours::black);
        g.fillEllipse (ex - 2.0f, ey - 8, 4.0f, 15);
        g.setColour (juce::Colours::white);
        g.fillEllipse (ex + 3, ey - 5, 3.5f, 3.5f);

        g.setColour (fur.withAlpha (0.55f));
        for (int w = 0; w < 2; ++w)
            g.drawLine (cx + side * 24, y (76) + w * 5, cx + side * 68, y (70) + w * 11, 1.2f);
    }

    juce::Path nose, collar;
    nose.addTriangle (cx - 5, y (71), cx + 5, y (71), cx, y (77));
    collar.startNewSubPath (cx - 28, y (90));
    collar.quadraticTo (cx, y (104), cx + 28, y (90));
    g.setColour (pink);
    g.fillPath (nose);
    g.strokePath (collar, juce::PathStrokeType (5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (gold);
    g.fillEllipse (cx - 5, y (97), 10, 10);
}
} // namespace

void KnobLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float start, float end, juce::Slider& s)
{
    const auto c = juce::Rectangle<int> (x, y, w, h).toFloat().getCentre();
    const auto radius = (float) juce::jmin (w, h) * 0.5f - 2.0f;
    const auto angle = start + pos * (end - start);

    // One tick per detent on stepped controls, 11 on continuous ones.
    const auto steps = s.getInterval() > 0 ? juce::roundToInt ((s.getMaximum() - s.getMinimum()) / s.getInterval()) : 0;
    const auto ticks = steps > 0 && steps <= 12 ? steps + 1 : 11;
    g.setColour (fur.withAlpha (0.75f));
    for (int i = 0; i < ticks; ++i)
    {
        const auto a = start + (end - start) * (float) i / (float) (ticks - 1);
        g.drawLine ({ c.getPointOnCircumference (radius * 0.86f, a), c.getPointOnCircumference (radius, a) }, 2.0f);
    }

    const auto r = radius * 0.74f;
    const auto body = juce::Rectangle<float> (2 * r, 2 * r).withCentre (c);
    const auto cap = s.findColour (juce::Slider::rotarySliderFillColourId);

    g.setColour (juce::Colours::black.withAlpha (0.45f));
    g.fillEllipse (body.translated (0, 4));
    g.setGradientFill ({ cap.brighter (0.6f), c.x, body.getY(), cap.darker (0.7f), c.x, body.getBottom(), false });
    g.fillEllipse (body);

    g.setColour (cap.darker (0.9f).withAlpha (0.7f)); // knurled skirt turns with the knob
    for (int i = 0; i < 28; ++i)
    {
        const auto a = angle + juce::MathConstants<float>::twoPi * (float) i / 28.0f;
        g.drawLine ({ c.getPointOnCircumference (r * 0.84f, a), c.getPointOnCircumference (r, a) }, 1.4f);
    }

    const auto top = body.reduced (r * 0.2f);
    g.setGradientFill ({ cap.darker (0.4f), c.x, top.getY(), cap.brighter (0.3f), c.x, top.getBottom(), false });
    g.fillEllipse (top);

    g.setColour (s.findColour (juce::Slider::thumbColourId));
    g.drawLine ({ c.getPointOnCircumference (r * 0.25f, angle), c.getPointOnCircumference (r * 0.95f, angle) }, 3.5f);
}

Purr73Editor::Purr73Editor (Purr73Processor& p) : AudioProcessorEditor (p)
{
    laf.setColour (juce::Slider::rotarySliderFillColourId, knobCap);
    laf.setColour (juce::Slider::thumbColourId, pink);
    laf.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    laf.setColour (juce::Slider::textBoxTextColourId, fur);
    laf.setColour (juce::Label::textColourId, fur);
    laf.setColour (juce::ToggleButton::textColourId, fur);
    laf.setColour (juce::ToggleButton::tickColourId, pink);
    laf.setColour (juce::ToggleButton::tickDisabledColourId, fur);

    for (size_t i = 0; i < knobs.size(); ++i)
    {
        auto& [slider, label, attachment] = knobs[i];
        const auto [id, name] = knobParams[i];
        slider.setTitle (name);
        slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 20);
        label.setText (name, juce::dontSendNotification);
        label.setJustificationType (juce::Justification::centred);
        label.attachToComponent (&slider, false);
        addAndMakeVisible (slider);
        attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.apvts, id, slider);
    }
    knobs[6].slider.setColour (juce::Slider::rotarySliderFillColourId, gainCap); // the big red gain knob, but pink
    knobs[6].slider.setColour (juce::Slider::thumbColourId, juce::Colours::white);

    for (size_t i = 0; i < toggles.size(); ++i)
    {
        toggles[i].setButtonText (toggleParams[i].second);
        addAndMakeVisible (toggles[i]);
        toggleAttachments[i] = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, toggleParams[i].first, toggles[i]);
    }

    setLookAndFeel (&laf); // after the children exist, so their value boxes are rebuilt with these colours
    setSize (880, 400);
}

Purr73Editor::~Purr73Editor() { setLookAndFeel (nullptr); }

void Purr73Editor::paint (juce::Graphics& g)
{
    g.setGradientFill ({ juce::Colour (0xff7b35b0), 0, 0, juce::Colour (0xff3b1460), 0, (float) getHeight(), false });
    g.fillAll();

    // Faint paw prints wandering across the panel.
    g.setColour (juce::Colours::white.withAlpha (0.07f));
    for (const auto [x, y] : { juce::Point { 300.0f, 372.0f }, { 340.0f, 330.0f }, { 640.0f, 380.0f }, { 830.0f, 205.0f }, { 862.0f, 160.0f } })
    {
        g.fillEllipse (x - 13, y - 10, 26, 20);
        for (int t = 0; t < 4; ++t)
            g.fillEllipse (x - 21 + t * 11, y - 26 + ((t == 0 || t == 3) ? 6 : 0), 9, 11);
    }

    g.setColour (ink.withAlpha (0.55f));
    g.fillRoundedRectangle (16, 16, 240, (float) getHeight() - 32, 18);

    g.setColour (pink);
    g.setFont (juce::FontOptions (44.0f, juce::Font::bold));
    g.drawText ("PURR-73", 16, 28, 240, 48, juce::Justification::centred);
    drawOlympinyan (g, 136, 86);
    g.setColour (gold);
    g.setFont (juce::FontOptions (22.0f, juce::Font::bold | juce::Font::italic));
    g.drawText ("Olympinyan", 16, 318, 240, 26, juce::Justification::centred);
    g.setColour (fur);
    g.setFont (juce::FontOptions (13.0f, juce::Font::italic));
    g.drawText ("class-A cattitude preamp & EQ", 16, 346, 240, 18, juce::Justification::centred);

    g.setFont (juce::FontOptions (15.0f, juce::Font::bold));
    g.drawText ("~ meowqualizer ~", 272, 16, 592, 20, juce::Justification::centred);
    g.drawText ("~ purramp ~", 272, 200, 296, 20, juce::Justification::centred);
}

void Purr73Editor::resized()
{
    auto r = getLocalBounds().reduced (16).withTrimmedLeft (256);
    auto eqRow = r.removeFromTop (r.getHeight() / 2).withTrimmedTop (24);
    r.removeFromTop (24);

    const int w = eqRow.getWidth() / 6;
    for (size_t i = 0; i < 6; ++i)
        knobs[i].slider.setBounds (eqRow.removeFromLeft (w).reduced (6).withTrimmedTop (20));
    for (size_t i = 6; i < 8; ++i)
        knobs[i].slider.setBounds (r.removeFromLeft (w * 3 / 2).reduced (6).withTrimmedTop (20));

    auto t = r.reduced (40, 30);
    toggles[0].setBounds (t.removeFromTop (t.getHeight() / 2));
    toggles[1].setBounds (t);
}
