#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

namespace TojuColours
{
const juce::Colour background { 0xff0b0d12 };
const juce::Colour panel      { 0xff141821 };
const juce::Colour panelEdge  { 0xff232a38 };
const juce::Colour text       { 0xffe9edf5 };
const juce::Colour textDim    { 0xff7d8799 };
const juce::Colour accentA    { 0xffff5a36 }; // orange
const juce::Colour accentB    { 0xffff2e93 }; // magenta
const juce::Colour accentC    { 0xff2ee6c8 }; // teal, used for the response curve
} // namespace TojuColours

class TojuLookAndFeel : public juce::LookAndFeel_V4
{
public:
    TojuLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height, float sliderPos,
                           float rotaryStartAngle, float rotaryEndAngle, juce::Slider&) override;
    void drawLinearSlider (juce::Graphics&, int x, int y, int width, int height, float sliderPos,
                           float minSliderPos, float maxSliderPos, juce::Slider::SliderStyle, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
    juce::Font getLabelFont (juce::Label&) override;
};

/** Left/right arrows plus a pop-up list for choosing a mic from a choice parameter. */
class MicSelector : public juce::Component
{
public:
    MicSelector (juce::AudioProcessorValueTreeState& state, const juce::String& paramID, const juce::String& title);

    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;

private:
    void step (int delta);

    juce::String title;
    juce::RangedAudioParameter* param = nullptr;
    int index = 0;
    juce::ParameterAttachment attachment;
};

class TojuMicModEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit TojuMicModEditor (TojuMicModProcessor&);
    ~TojuMicModEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    void timerCallback() override;
    void setupKnob (Knob& k, const juce::String& name, const char* paramID, juce::Slider::SliderStyle style);
    void updateCurve();

    TojuMicModProcessor& processor;
    TojuLookAndFeel laf; // declared first so it outlives the components using it

    std::unique_ptr<juce::Drawable> logo;

    MicSelector sourceSelector, modelSelector;
    Knob proximity, lowCut, offAxis, drive, mix, input, output;
    juce::ToggleButton bypassButton { "BYPASS" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> bypassAttachment;

    juce::Rectangle<int> curveArea, inMeterArea, outMeterArea;
    juce::Path curvePath;
    toju::ChainSettings curveSettings;
    bool curveValid = false;
    float inLevelShown = 0.f, outLevelShown = 0.f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TojuMicModEditor)
};
