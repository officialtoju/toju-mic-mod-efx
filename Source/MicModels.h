#pragma once

#include <array>
#include <juce_dsp/juce_dsp.h>

namespace toju
{
enum class BandType { LowShelf, Peak, HighShelf };

struct Band
{
    BandType type;
    float freq;
    float q;
    float gainDb; // 0 dB = unused
};

/** Approximate tonal fingerprint of a microphone. These are hand-tuned
    EQ curves based on published frequency-response characteristics, not
    measurements of any specific unit. */
struct MicProfile
{
    const char* name;
    const char* character;
    std::array<Band, 4> bands;
    float proximity; // 0..1 how strongly the proximity effect shows up
    float drive;     // 0..1 how readily the mic's "electronics" saturate
    float even;      // 0..1 amount of even-harmonic (asymmetric) colour
};

constexpr int kNumMics = 7;
constexpr int kNumFilters = 12; // 4 source + 4 model + proximity + 2 off-axis + low cut

const std::array<MicProfile, kNumMics>& getMicProfiles();

struct ChainSettings
{
    int source = 0;
    int model = 0;
    float proximity = 0.f; // 0..1
    float lowCutHz = 0.f;  // 0 = off
    float offAxis = 0.f;   // 0..1

    bool operator== (const ChainSettings& o) const noexcept
    {
        return source == o.source && model == o.model && proximity == o.proximity
               && lowCutHz == o.lowCutHz && offAxis == o.offAxis;
    }
    bool operator!= (const ChainSettings& o) const noexcept { return ! (*this == o); }
};

using CoeffPtr = juce::dsp::IIR::Coefficients<float>::Ptr;
using CoeffArray = std::array<CoeffPtr, kNumFilters>;

/** Builds the full filter chain: inverse of the source mic, then the modeled mic,
    then proximity, off-axis and low-cut. */
void buildChain (const ChainSettings& settings, double sampleRate, CoeffArray& out);
} // namespace toju
