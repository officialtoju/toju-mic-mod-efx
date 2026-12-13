#include "PluginEditor.h"
#include <BinaryData.h>

using namespace TojuColours;

//==============================================================================
TojuLookAndFeel::TojuLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, text);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::textColourId, textDim);
    setColour (juce::PopupMenu::backgroundColourId, panel);
    setColour (juce::PopupMenu::textColourId, text);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, accentA);
    setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
}

juce::Font TojuLookAndFeel::getLabelFont (juce::Label& l)
{
    return juce::FontOptions (l.getFont().getHeight());
}

void TojuLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                        float startAngle, float endAngle, juce::Slider&)
{
    auto bounds = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (6.f);
    const auto radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto centre = bounds.getCentre();
    const auto angle = startAngle + pos * (endAngle - startAngle);

    juce::Path track;
    track.addCentredArc (centre.x, centre.y, radius, radius, 0.f, startAngle, endAngle, true);
    g.setColour (panelEdge);
    g.strokePath (track, juce::PathStrokeType (5.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    if (pos > 0.001f)
    {
        juce::Path value;
        value.addCentredArc (centre.x, centre.y, radius, radius, 0.f, startAngle, angle, true);
        g.setGradientFill (juce::ColourGradient (accentA, bounds.getBottomLeft(), accentB, bounds.getTopRight(), false));
        g.strokePath (value, juce::PathStrokeType (5.f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    const auto bodyR = radius * 0.70f;
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2b303c), centre.x, centre.y - bodyR,
                                             juce::Colour (0xff10131a), centre.x, centre.y + bodyR, false));
    g.fillEllipse (centre.x - bodyR, centre.y - bodyR, bodyR * 2.f, bodyR * 2.f);
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.drawEllipse (centre.x - bodyR, centre.y - bodyR, bodyR * 2.f, bodyR * 2.f, 1.5f);

    juce::Path pointer;
    pointer.addRoundedRectangle (-2.f, -bodyR + 5.f, 4.f, bodyR * 0.42f, 2.f);
    g.setColour (accentA);
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));
}

void TojuLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float sliderPos,
                                        float, float, juce::Slider::SliderStyle, juce::Slider& slider)
{
    const float cx = (float) x + (float) w * 0.5f;
    const float top = (float) y + 8.f, bottom = (float) (y + h) - 8.f;
    const float mid = (top + bottom) * 0.5f;

    g.setColour (panelEdge);
    g.fillRoundedRectangle (cx - 3.f, top, 6.f, bottom - top, 3.f);

    // tick marks
    g.setColour (textDim.withAlpha (0.5f));
    for (int i = 0; i <= 4; ++i)
    {
        const float ty = top + (bottom - top) * (float) i / 4.f;
        g.fillRect (cx - 14.f, ty - 0.5f, 6.f, 1.f);
    }

    // value fill from the centre (0 dB) up or down
    const auto fillTop = juce::jmin (mid, sliderPos), fillBottom = juce::jmax (mid, sliderPos);
    g.setGradientFill (juce::ColourGradient (accentA, cx, top, accentB, cx, bottom, false));
    g.fillRoundedRectangle (cx - 3.f, fillTop, 6.f, fillBottom - fillTop, 3.f);

    juce::Rectangle<float> thumb (cx - 11.f, sliderPos - 7.f, 22.f, 14.f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3a4050), thumb.getX(), thumb.getY(),
                                             juce::Colour (0xff181b23), thumb.getX(), thumb.getBottom(), false));
    g.fillRoundedRectangle (thumb, 4.f);
    g.setColour (accentA);
    g.fillRect (thumb.getX() + 4.f, thumb.getCentreY() - 0.75f, thumb.getWidth() - 8.f, 1.5f);
    juce::ignoreUnused (slider);
}

void TojuLookAndFeel::drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool highlighted, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.f);
    const bool on = b.getToggleState();

    g.setColour (on ? accentB.withAlpha (0.25f) : panel);
    g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
    g.setColour (on ? accentB : (highlighted ? textDim : panelEdge));
    g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.5f);

    const float led = 8.f;
    g.setColour (on ? accentB : textDim.withAlpha (0.5f));
    g.fillEllipse (r.getX() + 12.f, r.getCentreY() - led * 0.5f, led, led);

    g.setColour (on ? text : textDim);
    g.setFont (juce::FontOptions (12.f, juce::Font::bold));
    g.drawText (b.getButtonText(), r.withTrimmedLeft (28.f), juce::Justification::centredLeft);
}

//==============================================================================
MicSelector::MicSelector (juce::AudioProcessorValueTreeState& state, const juce::String& paramID, const juce::String& t)
    : title (t),
      param (state.getParameter (paramID)),
      attachment (*state.getParameter (paramID), [this] (float v)
                  {
                      index = juce::roundToInt (v);
                      repaint();
                  })
{
    attachment.sendInitialUpdate();
}

void MicSelector::step (int delta)
{
    index = (index + delta + toju::kNumMics) % toju::kNumMics;
    attachment.setValueAsCompleteGesture ((float) index);
}

void MicSelector::mouseUp (const juce::MouseEvent& e)
{
    const auto w = getWidth();
    if (e.x < 56)
        step (-1);
    else if (e.x > w - 56)
        step (1);
    else
    {
        juce::PopupMenu menu;
        const auto& mics = toju::getMicProfiles();
        for (int i = 0; i < toju::kNumMics; ++i)
            menu.addItem (i + 1, mics[(size_t) i].name, true, i == index);

        menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this),
                            [safe = juce::Component::SafePointer<MicSelector> (this)] (int result)
                            {
                                if (safe != nullptr && result > 0)
                                {
                                    safe->index = result - 1;
                                    safe->attachment.setValueAsCompleteGesture ((float) safe->index);
                                }
                            });
    }
}

void MicSelector::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (panel);
    g.fillRoundedRectangle (r, 10.f);
    g.setColour (panelEdge);
    g.drawRoundedRectangle (r.reduced (0.5f), 10.f, 1.f);

    g.setColour (textDim);
    g.setFont (juce::FontOptions (11.f, juce::Font::bold));
    g.drawText (title.toUpperCase(), 18, 8, getWidth() - 36, 14, juce::Justification::centred);

    const auto& mic = toju::getMicProfiles()[(size_t) juce::jlimit (0, toju::kNumMics - 1, index)];

    g.setColour (text);
    g.setFont (juce::FontOptions (24.f, juce::Font::bold));
    g.drawText (mic.name, 56, 24, getWidth() - 112, 30, juce::Justification::centred);

    g.setColour (textDim);
    g.setFont (juce::FontOptions (12.f));
    g.drawText (mic.character, 56, 54, getWidth() - 112, 16, juce::Justification::centred);

    // arrows
    auto arrow = [&] (float cx, float dir)
    {
        juce::Path p;
        const float cy = (float) getHeight() * 0.5f + 4.f;
        p.addTriangle (cx + dir * 7.f, cy - 10.f, cx + dir * 7.f, cy + 10.f, cx - dir * 7.f, cy);
        g.setColour (accentA);
        g.fillPath (p);
    };
    arrow (28.f, 1.f);
    arrow ((float) getWidth() - 28.f, -1.f);

    // position dots
    const float dot = 5.f, gap = 9.f;
    const float total = toju::kNumMics * dot + (toju::kNumMics - 1) * (gap - dot);
    float dx = ((float) getWidth() - total) * 0.5f;
    for (int i = 0; i < toju::kNumMics; ++i, dx += gap)
    {
        g.setColour (i == index ? accentA : panelEdge);
        g.fillEllipse (dx, (float) getHeight() - 12.f, dot, dot);
    }
}

//==============================================================================
TojuMicModEditor::TojuMicModEditor (TojuMicModProcessor& p)
    : AudioProcessorEditor (&p),
      processor (p),
      sourceSelector (p.apvts, ParamIDs::source, "Source mic (what you recorded with)"),
      modelSelector (p.apvts, ParamIDs::model, "Modeled mic (what you want to sound like)")
{
    setLookAndFeel (&laf);
    setSize (820, 504);

    logo = juce::Drawable::createFromImageData (BinaryData::tojulogo_svg, (size_t) BinaryData::tojulogo_svgSize);

    addAndMakeVisible (sourceSelector);
    addAndMakeVisible (modelSelector);

    setupKnob (proximity, "PROXIMITY", ParamIDs::proximity, juce::Slider::RotaryHorizontalVerticalDrag);
    setupKnob (lowCut,    "LOW CUT",   ParamIDs::lowCut,    juce::Slider::RotaryHorizontalVerticalDrag);
    setupKnob (offAxis,   "OFF-AXIS",  ParamIDs::offAxis,   juce::Slider::RotaryHorizontalVerticalDrag);
    setupKnob (drive,     "DRIVE",     ParamIDs::drive,     juce::Slider::RotaryHorizontalVerticalDrag);
    setupKnob (mix,       "MIX",       ParamIDs::mix,       juce::Slider::RotaryHorizontalVerticalDrag);
    setupKnob (input,     "INPUT",     ParamIDs::input,     juce::Slider::LinearVertical);
    setupKnob (output,    "OUTPUT",    ParamIDs::output,    juce::Slider::LinearVertical);

    auto percentText = [] (double v) { return juce::String (juce::roundToInt (v)) + " %"; };
    for (auto* k : { &proximity, &offAxis, &drive, &mix })
        k->slider.textFromValueFunction = percentText;

    lowCut.slider.textFromValueFunction = [] (double v)
    {
        return v <= 20.5 ? juce::String ("OFF") : juce::String (juce::roundToInt (v)) + " Hz";
    };
    lowCut.slider.valueFromTextFunction = [] (const juce::String& s)
    {
        return s.containsIgnoreCase ("off") ? 20.0 : s.getDoubleValue();
    };

    auto dbText = [] (double v) { return juce::String (v, 1) + " dB"; };
    input.slider.textFromValueFunction = dbText;
    output.slider.textFromValueFunction = dbText;
    for (auto* k : { &proximity, &lowCut, &offAxis, &drive, &mix, &input, &output })
        k->slider.updateText();

    addAndMakeVisible (bypassButton);
    bypassAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, ParamIDs::bypass, bypassButton);

    startTimerHz (30);
}

TojuMicModEditor::~TojuMicModEditor()
{
    setLookAndFeel (nullptr);
}

void TojuMicModEditor::setupKnob (Knob& k, const juce::String& name, const char* paramID, juce::Slider::SliderStyle style)
{
    k.slider.setSliderStyle (style);
    k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 90, 18);
    k.slider.setDoubleClickReturnValue (true, processor.apvts.getParameter (paramID)->convertFrom0to1 (
                                                  processor.apvts.getParameter (paramID)->getDefaultValue()));
    if (style == juce::Slider::LinearVertical)
        k.slider.setSliderSnapsToMousePosition (false);

    k.label.setText (name, juce::dontSendNotification);
    k.label.setJustificationType (juce::Justification::centred);
    k.label.setFont (juce::FontOptions (12.f, juce::Font::bold));

    addAndMakeVisible (k.slider);
    addAndMakeVisible (k.label);
    k.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (processor.apvts, paramID, k.slider);
}

void TojuMicModEditor::updateCurve()
{
    const auto settings = processor.getChainSettings();
    if (curveValid && settings == curveSettings)
        return;

    curveSettings = settings;
    curveValid = true;

    const double sr = processor.getCurrentSampleRate();
    toju::CoeffArray coeffs;
    toju::buildChain (settings, sr, coeffs);

    const auto area = curveArea.toFloat().reduced (12.f, 14.f);
    const int points = juce::jmax (2, (int) area.getWidth() / 2);
    constexpr float rangeDb = 15.f;

    curvePath.clear();
    for (int i = 0; i < points; ++i)
    {
        const float t = (float) i / (float) (points - 1);
        const double freq = 20.0 * std::pow (1000.0, (double) t); // 20 Hz .. 20 kHz
        double mag = 1.0;
        for (auto& c : coeffs)
            mag *= c->getMagnitudeForFrequency (freq, sr);

        const float db = juce::jlimit (-rangeDb, rangeDb, juce::Decibels::gainToDecibels ((float) mag));
        const float px = area.getX() + t * area.getWidth();
        const float py = area.getCentreY() - (db / rangeDb) * (area.getHeight() * 0.5f);

        if (i == 0)
            curvePath.startNewSubPath (px, py);
        else
            curvePath.lineTo (px, py);
    }
    repaint (curveArea);
}

void TojuMicModEditor::timerCallback()
{
    auto decay = [] (float shown, float incoming) { return juce::jmax (incoming, shown * 0.86f); };
    inLevelShown = decay (inLevelShown, processor.inputLevel.exchange (0.f));
    outLevelShown = decay (outLevelShown, processor.outputLevel.exchange (0.f));
    repaint (inMeterArea);
    repaint (outMeterArea);
    updateCurve();
}

void TojuMicModEditor::resized()
{
    sourceSelector.setBounds (24, 84, 380, 82);
    modelSelector.setBounds (416, 84, 380, 82);

    curveArea = { 100, 178, 620, 122 };

    const int knobW = 124;
    Knob* row[] = { &proximity, &lowCut, &offAxis, &drive, &mix };
    for (int i = 0; i < 5; ++i)
    {
        auto* k = row[i];
        const int x = 100 + i * knobW;
        k->label.setBounds (x, 308, knobW, 16);
        k->slider.setBounds (x, 324, knobW, 148);
    }

    input.label.setBounds (14, 178, 70, 16);
    input.slider.setBounds (14, 196, 62, 278);
    output.label.setBounds (744, 178, 70, 16);
    output.slider.setBounds (744, 196, 62, 278);

    inMeterArea = { 80, 204, 8, 238 };
    outMeterArea = { 732, 204, 8, 238 };

    bypassButton.setBounds (690, 26, 110, 30);
    curveValid = false;
    updateCurve();
}

void TojuMicModEditor::paint (juce::Graphics& g)
{
    g.fillAll (background);

    // header
    g.setGradientFill (juce::ColourGradient (accentA.withAlpha (0.18f), 0.f, 0.f, juce::Colours::transparentBlack, 420.f, 80.f, false));
    g.fillRect (0, 0, getWidth(), 76);
    g.setColour (panelEdge);
    g.fillRect (0, 75, getWidth(), 1);

    if (logo != nullptr)
        logo->drawWithin (g, juce::Rectangle<float> (18.f, 8.f, 62.f, 60.f), juce::RectanglePlacement::centred, 1.f);

    g.setColour (text);
    g.setFont (juce::FontOptions (28.f, juce::Font::bold));
    g.drawText ("MIC MOD EFX", 92, 14, 400, 34, juce::Justification::centredLeft);
    g.setColour (textDim);
    g.setFont (juce::FontOptions (12.f));
    g.drawText ("VOCAL MICROPHONE MODELING", 94, 46, 400, 16, juce::Justification::centredLeft);

    // response display
    g.setColour (panel);
    g.fillRoundedRectangle (curveArea.toFloat(), 10.f);
    g.setColour (panelEdge);
    g.drawRoundedRectangle (curveArea.toFloat().reduced (0.5f), 10.f, 1.f);

    const auto area = curveArea.toFloat().reduced (12.f, 14.f);
    g.setColour (panelEdge);
    g.drawHorizontalLine ((int) area.getCentreY(), area.getX(), area.getRight());
    for (float f : { 100.f, 1000.f, 10000.f })
    {
        const float px = area.getX() + std::log10 (f / 20.f) / 3.f * area.getWidth();
        g.setColour (panelEdge.withAlpha (0.7f));
        g.drawVerticalLine ((int) px, area.getY(), area.getBottom());
        g.setColour (textDim);
        g.setFont (juce::FontOptions (10.f));
        g.drawText (f >= 1000.f ? juce::String ((int) (f / 1000.f)) + "k" : juce::String ((int) f),
                    (int) px + 3, (int) area.getBottom() - 12, 30, 12, juce::Justification::left);
    }

    if (! curvePath.isEmpty())
    {
        juce::Path fill (curvePath);
        fill.lineTo (area.getRight(), area.getCentreY());
        fill.lineTo (area.getX(), area.getCentreY());
        fill.closeSubPath();
        g.setGradientFill (juce::ColourGradient (accentC.withAlpha (0.25f), 0.f, area.getY(),
                                                 accentC.withAlpha (0.02f), 0.f, area.getBottom(), false));
        g.fillPath (fill);
        g.setColour (accentC);
        g.strokePath (curvePath, juce::PathStrokeType (2.f, juce::PathStrokeType::curved));
    }

    g.setColour (textDim);
    g.setFont (juce::FontOptions (10.f, juce::Font::bold));
    g.drawText ("TONAL CHANGE  (source -> model)", curveArea.getX() + 14, curveArea.getY() + 4, 240, 12, juce::Justification::left);

    // meters
    auto drawMeter = [&] (juce::Rectangle<int> r, float level)
    {
        g.setColour (panelEdge);
        g.fillRoundedRectangle (r.toFloat(), 4.f);
        const float db = juce::Decibels::gainToDecibels (level, -60.f);
        const float frac = juce::jlimit (0.f, 1.f, (db + 60.f) / 60.f);
        auto fillR = r.toFloat().withTrimmedTop (r.getHeight() * (1.f - frac));
        g.setGradientFill (juce::ColourGradient (accentA, 0.f, (float) r.getY(), accentC, 0.f, (float) r.getBottom(), false));
        g.fillRoundedRectangle (fillR, 4.f);
    };
    drawMeter (inMeterArea, inLevelShown);
    drawMeter (outMeterArea, outLevelShown);

    // footer
    g.setColour (textDim.withAlpha (0.7f));
    g.setFont (juce::FontOptions (10.f));
    g.drawText ("TOJU MIC MOD EFX v" JucePlugin_VersionString "  |  Mic models are approximations and are not endorsed by, or affiliated with, the brands named.",
                0, getHeight() - 22, getWidth(), 14, juce::Justification::centred);
}
