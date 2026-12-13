// Parameter IDs and layout. The two cut filters and the four EQ gains are
// continuous float parameters; every other control is a stepped switch, i.e. a
// choice parameter whose strings are the labels engraved on the panel.
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "dsp/ChannelStrip.h"

namespace chano1::ids {
inline constexpr const char* lowCut = "lowCutPos";
inline constexpr const char* highCut = "highCutPos";
inline constexpr const char* low = "lowGain";
inline constexpr const char* lowMid = "lowMidGain";
inline constexpr const char* highMid = "highMidGain";
inline constexpr const char* high = "highGain";
inline constexpr const char* drive = "drive";
inline constexpr const char* knee = "knee";
inline constexpr const char* speed = "speed";
inline constexpr const char* release = "release";
inline constexpr const char* scFilter = "scFilter";
inline constexpr const char* compMix = "compMix";
inline constexpr const char* character = "character";
inline constexpr const char* heat = "heat";
inline constexpr const char* satLowCut = "satLowCut";
inline constexpr const char* satHighCut = "satHighCut";
inline constexpr const char* oversample = "oversample";
inline constexpr const char* satMix = "satMix";
inline constexpr const char* ceiling = "ceiling";
inline constexpr const char* softness = "softness";
inline constexpr const char* output = "output";
inline constexpr const char* meterSource = "meterSource";
inline constexpr const char* bypass = "bypass";
} // namespace chano1::ids

namespace chano1 {
juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
}
