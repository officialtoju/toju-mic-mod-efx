#include "PluginProcessor.h"
#include "PluginEditor.h"

TojuMicModProcessor::TojuMicModProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "TOJU_MIC_MOD", createLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout TojuMicModProcessor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> params;

    StringArray mics;
    for (auto& m : toju::getMicProfiles())
        mics.add (m.name);

    auto percent = AudioParameterFloatAttributes().withLabel ("%");
    auto dB      = AudioParameterFloatAttributes().withLabel ("dB");

    params.push_back (std::make_unique<AudioParameterChoice> (ParameterID { ParamIDs::source, 1 }, "Source Mic", mics, 0));
    params.push_back (std::make_unique<AudioParameterChoice> (ParameterID { ParamIDs::model, 1 }, "Modeled Mic", mics, 1));

    params.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::proximity, 1 }, "Proximity",
                                                             NormalisableRange<float> (0.f, 100.f, 0.1f), 35.f, percent));

    NormalisableRange<float> lowCutRange (20.f, 300.f, 1.f);
    lowCutRange.setSkewForCentre (80.f);
    params.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::lowCut, 1 }, "Low Cut", lowCutRange, 20.f,
                                                             AudioParameterFloatAttributes().withLabel ("Hz")));

    params.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::offAxis, 1 }, "Off-Axis",
                                                             NormalisableRange<float> (0.f, 100.f, 0.1f), 0.f, percent));
    params.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::drive, 1 }, "Drive",
                                                             NormalisableRange<float> (0.f, 100.f, 0.1f), 15.f, percent));
    params.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::input, 1 }, "Input",
                                                             NormalisableRange<float> (-24.f, 24.f, 0.1f), 0.f, dB));
    params.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::output, 1 }, "Output",
                                                             NormalisableRange<float> (-24.f, 24.f, 0.1f), 0.f, dB));
    params.push_back (std::make_unique<AudioParameterFloat> (ParameterID { ParamIDs::mix, 1 }, "Mix",
                                                             NormalisableRange<float> (0.f, 100.f, 0.1f), 100.f, percent));
    params.push_back (std::make_unique<AudioParameterBool> (ParameterID { ParamIDs::bypass, 1 }, "Bypass", false));

    return { params.begin(), params.end() };
}

toju::ChainSettings TojuMicModProcessor::getChainSettings() const
{
    toju::ChainSettings s;
    s.source    = juce::roundToInt (apvts.getRawParameterValue (ParamIDs::source)->load());
    s.model     = juce::roundToInt (apvts.getRawParameterValue (ParamIDs::model)->load());
    s.proximity = apvts.getRawParameterValue (ParamIDs::proximity)->load() * 0.01f;
    s.offAxis   = apvts.getRawParameterValue (ParamIDs::offAxis)->load() * 0.01f;

    const auto lc = apvts.getRawParameterValue (ParamIDs::lowCut)->load();
    s.lowCutHz = lc <= 20.5f ? 0.f : lc; // bottom of the range means "off"
    return s;
}

bool TojuMicModProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo())
           && out == layouts.getMainInputChannelSet();
}

void TojuMicModProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;

    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) samplesPerBlock, 2 };

    for (auto& chain : filters)
        for (auto& f : chain)
        {
            f.prepare (spec);
            f.reset();
        }

    inputGain.prepare (spec);
    outputGain.prepare (spec);
    inputGain.setRampDurationSeconds (0.05);
    outputGain.setRampDurationSeconds (0.05);

    oversampling.reset();
    oversampling.initProcessing ((size_t) samplesPerBlock);

    const auto latency = oversampling.getLatencyInSamples();
    setLatencySamples (juce::roundToInt (latency));

    mixer.prepare (spec);
    mixer.setMixingRule (juce::dsp::DryWetMixingRule::balanced);
    mixer.setWetLatency (latency);

    filtersValid = false;
}

void TojuMicModProcessor::refreshFilters()
{
    const auto settings = getChainSettings();
    if (filtersValid && settings == appliedSettings)
        return;

    // Only runs when a parameter actually changed. Coefficient creation allocates,
    // which is acceptable for infrequent knob moves.
    toju::CoeffArray coeffs;
    toju::buildChain (settings, currentSampleRate, coeffs);

    for (auto& chain : filters)
        for (size_t i = 0; i < chain.size(); ++i)
            chain[i].coefficients = coeffs[i];

    appliedSettings = settings;
    filtersValid = true;
}

void TojuMicModProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numCh = juce::jmin (buffer.getNumChannels(), 2);
    for (int ch = getTotalNumInputChannels(); ch < buffer.getNumChannels(); ++ch)
        buffer.clear (ch, 0, buffer.getNumSamples());

    if (numCh == 0)
        return;

    refreshFilters();

    const auto& models = toju::getMicProfiles();
    const auto& model = models[(size_t) juce::jlimit (0, toju::kNumMics - 1, appliedSettings.model)];

    const float drive = apvts.getRawParameterValue (ParamIDs::drive)->load() * 0.01f;
    const float mixAmt = apvts.getRawParameterValue (ParamIDs::mix)->load() * 0.01f;

    inputGain.setGainDecibels (apvts.getRawParameterValue (ParamIDs::input)->load());
    outputGain.setGainDecibels (apvts.getRawParameterValue (ParamIDs::output)->load());

    juce::dsp::AudioBlock<float> block (buffer);
    auto sub = block.getSubsetChannelBlock (0, (size_t) numCh);

    inputGain.process (juce::dsp::ProcessContextReplacing<float> (sub));

    float inPeak = 0.f;
    for (int ch = 0; ch < numCh; ++ch)
        inPeak = juce::jmax (inPeak, buffer.getMagnitude (ch, 0, buffer.getNumSamples()));
    inputLevel.store (inPeak);

    mixer.setWetMixProportion (mixAmt);
    mixer.pushDrySamples (sub);

    // Tone shaping: source compensation -> modeled mic -> proximity / off-axis / low cut
    for (int ch = 0; ch < numCh; ++ch)
    {
        auto channelBlock = sub.getSingleChannelBlock ((size_t) ch);
        juce::dsp::ProcessContextReplacing<float> ctx (channelBlock);
        for (auto& f : filters[(size_t) ch])
            f.process (ctx);
    }

    // Mic "electronics": gentle asymmetric saturation, oversampled 2x
    auto up = oversampling.processSamplesUp (sub);
    if (drive > 0.0001f)
    {
        const float k = 1.f + 5.f * drive * model.drive;
        const float bias = 0.2f * drive * model.even;
        const float biasOffset = std::tanh (bias);
        const float norm = 1.f / (1.f + (k - 1.f) * 0.5f);

        for (size_t ch = 0; ch < up.getNumChannels(); ++ch)
        {
            auto* d = up.getChannelPointer (ch);
            for (size_t n = 0; n < up.getNumSamples(); ++n)
                d[n] = (std::tanh (k * d[n] + bias) - biasOffset) * norm;
        }
    }
    oversampling.processSamplesDown (sub);

    mixer.mixWetSamples (sub);
    outputGain.process (juce::dsp::ProcessContextReplacing<float> (sub));

    float outPeak = 0.f;
    for (int ch = 0; ch < numCh; ++ch)
        outPeak = juce::jmax (outPeak, buffer.getMagnitude (ch, 0, buffer.getNumSamples()));
    outputLevel.store (outPeak);
}

juce::AudioProcessorEditor* TojuMicModProcessor::createEditor()
{
    return new TojuMicModEditor (*this);
}

void TojuMicModProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void TojuMicModProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new TojuMicModProcessor();
}
