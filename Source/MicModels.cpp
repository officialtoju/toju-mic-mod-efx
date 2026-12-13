#include "MicModels.h"

namespace toju
{
using B = BandType;

const std::array<MicProfile, kNumMics>& getMicProfiles()
{
    static const std::array<MicProfile, kNumMics> profiles {{
        // name, character, {bands: type, Hz, Q, dB}, proximity, drive, even
        { "Scarlett Studio", "Large-diaphragm condenser",
          {{ { B::LowShelf, 90.f, 0.7f, -1.5f }, { B::Peak, 300.f, 1.0f, -1.0f },
             { B::Peak, 5500.f, 0.9f, 2.5f },    { B::HighShelf, 11000.f, 0.7f, 3.5f } }},
          0.70f, 0.40f, 0.30f },

        { "Neumann U87", "Large-diaphragm condenser",
          {{ { B::LowShelf, 100.f, 0.7f, 1.0f }, { B::Peak, 800.f, 1.0f, -0.8f },
             { B::Peak, 7000.f, 0.7f, 3.5f },    { B::HighShelf, 14000.f, 0.7f, 1.5f } }},
          0.80f, 0.60f, 0.55f },

        { "Shure SM7dB", "Dynamic broadcast",
          {{ { B::LowShelf, 80.f, 0.7f, -1.0f }, { B::Peak, 350.f, 1.0f, 1.0f },
             { B::Peak, 4500.f, 0.9f, 2.5f },    { B::HighShelf, 12000.f, 0.7f, -3.5f } }},
          1.00f, 0.50f, 0.25f },

        { "Neumann TLM 102", "Compact large-diaphragm condenser",
          {{ { B::LowShelf, 120.f, 0.7f, -1.0f }, { B::Peak, 3500.f, 1.0f, 0.8f },
             { B::Peak, 10000.f, 0.8f, 4.0f },    { B::HighShelf, 16000.f, 0.7f, 0.5f } }},
          0.65f, 0.45f, 0.35f },

        { "Neumann TLM 103", "Large-diaphragm condenser",
          {{ { B::LowShelf, 100.f, 0.7f, -0.5f }, { B::Peak, 2500.f, 0.9f, 0.8f },
             { B::Peak, 8000.f, 0.8f, 3.5f },     { B::HighShelf, 14000.f, 0.7f, 1.0f } }},
          0.75f, 0.55f, 0.45f },

        { "Generic Dynamic", "Handheld dynamic",
          {{ { B::LowShelf, 100.f, 0.7f, 0.0f }, { B::Peak, 250.f, 1.0f, 1.5f },
             { B::Peak, 4500.f, 0.8f, 3.0f },    { B::HighShelf, 10000.f, 0.7f, -5.0f } }},
          1.00f, 0.50f, 0.20f },

        { "Generic Condenser", "Small-diaphragm condenser",
          {{ { B::LowShelf, 120.f, 0.7f, -1.0f }, { B::Peak, 3000.f, 0.7f, 1.0f },
             { B::Peak, 6000.f, 0.8f, 0.0f },     { B::HighShelf, 9000.f, 0.7f, 3.0f } }},
          0.60f, 0.40f, 0.30f },
    }};
    return profiles;
}

static CoeffPtr makeBand (const Band& b, double sampleRate, float gainScale)
{
    const auto freq = juce::jlimit (20.0f, (float) sampleRate * 0.45f, b.freq);
    const auto gain = juce::Decibels::decibelsToGain (b.gainDb * gainScale);

    switch (b.type)
    {
        case B::LowShelf:  return juce::dsp::IIR::Coefficients<float>::makeLowShelf  (sampleRate, freq, b.q, gain);
        case B::HighShelf: return juce::dsp::IIR::Coefficients<float>::makeHighShelf (sampleRate, freq, b.q, gain);
        case B::Peak:      break;
    }
    return juce::dsp::IIR::Coefficients<float>::makePeakFilter (sampleRate, freq, b.q, gain);
}

static CoeffPtr identity()
{
    return new juce::dsp::IIR::Coefficients<float> (1.f, 0.f, 0.f, 1.f, 0.f, 0.f);
}

void buildChain (const ChainSettings& s, double sr, CoeffArray& out)
{
    const auto& mics = getMicProfiles();
    const auto& source = mics[(size_t) juce::jlimit (0, kNumMics - 1, s.source)];
    const auto& model  = mics[(size_t) juce::jlimit (0, kNumMics - 1, s.model)];

    size_t i = 0;

    // 1) Undo the source mic's colour, 2) apply the modeled mic's colour
    for (auto& b : source.bands) out[i++] = makeBand (b, sr, -1.0f);
    for (auto& b : model.bands)  out[i++] = makeBand (b, sr,  1.0f);

    // 3) Proximity effect: low shelf boost scaled by the modeled mic's directivity
    out[i++] = makeBand ({ B::LowShelf, 150.f, 0.7f, 9.0f * s.proximity * model.proximity }, sr, 1.0f);

    // 4) Off-axis: high-frequency loss plus a mid dip
    out[i++] = makeBand ({ B::HighShelf, 4500.f, 0.7f, -9.0f * s.offAxis }, sr, 1.0f);
    out[i++] = makeBand ({ B::Peak, 2500.f, 1.2f, -2.5f * s.offAxis }, sr, 1.0f);

    // 5) Low cut
    if (s.lowCutHz > 0.f)
        out[i++] = juce::dsp::IIR::Coefficients<float>::makeHighPass (sr, juce::jlimit (20.f, (float) sr * 0.45f, s.lowCutHz), 0.707f);
    else
        out[i++] = identity();

    jassert (i == (size_t) kNumFilters);
}
} // namespace toju
