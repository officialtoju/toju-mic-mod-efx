#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "MicModels.h"

namespace ParamIDs
{
inline constexpr const char* source    = "source";
inline constexpr const char* model     = "model";
inline constexpr const char* proximity = "proximity";
inline constexpr const char* lowCut    = "lowcut";
inline constexpr const char* offAxis   = "offaxis";
inline constexpr const char* drive     = "drive";
inline constexpr const char* input     = "input";
inline constexpr const char* output    = "output";
inline constexpr const char* mix       = "mix";
inline constexpr const char* bypass    = "bypass";
} // namespace ParamIDs

class TojuMicModProcessor : public juce::AudioProcessor
{
public:
    TojuMicModProcessor();
    ~TojuMicModProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorParameter* getBypassParameter() const override
    {
        return apvts.getParameter (ParamIDs::bypass);
    }

    /** Reads the current parameter values as a ChainSettings (used by the UI curve too). */
    toju::ChainSettings getChainSettings() const;
    double getCurrentSampleRate() const noexcept { return currentSampleRate; }

    juce::AudioProcessorValueTreeState apvts;

    // Peak levels of the last block, read by the editor's meters.
    std::atomic<float> inputLevel { 0.f }, outputLevel { 0.f };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void refreshFilters();

    double currentSampleRate = 44100.0;

    std::array<std::array<juce::dsp::IIR::Filter<float>, toju::kNumFilters>, 2> filters;
    toju::ChainSettings appliedSettings;
    bool filtersValid = false;

    juce::dsp::Gain<float> inputGain, outputGain;
    juce::dsp::Oversampling<float> oversampling { 2, 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true };
    juce::dsp::DryWetMixer<float> mixer;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TojuMicModProcessor)
};
