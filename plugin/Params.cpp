#include "Params.h"

namespace chano1 {

static std::unique_ptr<juce::AudioParameterChoice> choice(const char* id, const char* name,
                                                          juce::StringArray labels, int defaultIndex)
{
    return std::make_unique<juce::AudioParameterChoice>(juce::ParameterID { id, 1 }, name,
                                                        std::move(labels), defaultIndex);
}

// A cut filter's knob: 0..1 of travel, shown to the host as "Off" or a frequency.
static std::unique_ptr<juce::AudioParameterFloat> cutKnob(const char* id, const char* name, double (*hzFromPos)(double))
{
    auto text = [hzFromPos](float pos, int) -> juce::String {
        const double hz = hzFromPos((double) pos);
        if (hz <= 0.0) return "Off";
        return hz < 1000.0 ? juce::String(juce::roundToInt(hz)) + " Hz" : juce::String(hz / 1000.0, 1) + " kHz";
    };
    auto value = [hzFromPos](const juce::String& t) -> float {
        const auto s = t.trim().toLowerCase();
        double hz = s.getDoubleValue();
        if (s.startsWith("off") || hz <= 0.0) return 0.0f;
        if (s.contains("k")) hz *= 1000.0;
        // Both curves are exponential in the travel: pos = log(hz / hz(0)) / log(hz(1) / hz(0)).
        const double h0 = hzFromPos(1.0) / (hzFromPos(1.0) / hzFromPos(0.5)) / (hzFromPos(1.0) / hzFromPos(0.5));
        return (float) juce::jlimit(kCutOffZone, 1.0, std::log(hz / h0) / std::log(hzFromPos(1.0) / h0));
    };
    return std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { id, 1 }, name,
                                                       juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.0f,
                                                       juce::AudioParameterFloatAttributes()
                                                           .withStringFromValueFunction(text)
                                                           .withValueFromStringFunction(value));
}

// An EQ band's gain: -15..+15 dB in 0.1 dB steps.
static std::unique_ptr<juce::AudioParameterFloat> gainKnob(const char* id, const char* name)
{
    auto text = [](float db, int) { return (db > 0.04f ? "+" : "") + juce::String(std::abs(db) < 0.05f ? 0.0f : db, 1); };
    return std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { id, 1 }, name,
                                                       juce::NormalisableRange<float>(-15.0f, 15.0f, 0.1f), 0.0f,
                                                       juce::AudioParameterFloatAttributes()
                                                           .withLabel("dB")
                                                           .withStringFromValueFunction(text));
}

juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout()
{
    const Params d; // defaults live in the DSP core
    const juce::StringArray percent5 { "0", "25", "50", "75", "100" };

    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    // FILTER / EQ: continuous
    layout.add(cutKnob(ids::lowCut, "Low Cut", &lowCutHzFromPos));
    layout.add(cutKnob(ids::highCut, "High Cut", &highCutHzFromPos));
    layout.add(gainKnob(ids::low, "Low"));
    layout.add(gainKnob(ids::lowMid, "Low Mid"));
    layout.add(gainKnob(ids::highMid, "High Mid"));
    layout.add(gainKnob(ids::high, "High"));

    // COMPRESSOR
    layout.add(choice(ids::drive, "Drive", { "0", "+3", "+6", "+9", "+12" }, d.drive));
    layout.add(choice(ids::knee, "Knee", { "Hard", "Firm", "Tape", "Soft" }, d.knee));
    layout.add(choice(ids::speed, "Speed", { "I", "II", "III", "IV", "V" }, d.speed));
    layout.add(choice(ids::release, "Release", { "1/4", "1/2", "1", "2", "4", "Auto" }, d.release));
    layout.add(choice(ids::scFilter, "SC Filter", { "Off", "60 Hz", "90 Hz", "150 Hz" }, d.scFilter));
    layout.add(choice(ids::compMix, "Comp Mix", { "25", "50", "75", "100" }, d.compMix));

    // SATURATION
    layout.add(choice(ids::character, "Character", { "Clean", "Tape", "Tube", "Iron" }, d.character));
    layout.add(choice(ids::heat, "Heat", percent5, d.heat));
    layout.add(choice(ids::satLowCut, "Sat Low Cut", { "Off", "60 Hz", "120 Hz", "250 Hz", "500 Hz" }, d.satLowCut));
    layout.add(choice(ids::satHighCut, "Sat High Cut", { "Off", "12 kHz", "8 kHz", "5 kHz", "3 kHz" }, d.satHighCut));
    layout.add(choice(ids::oversample, "Oversample", { "1x", "2x", "4x", "8x" }, d.oversample));
    layout.add(choice(ids::satMix, "Sat Mix", percent5, d.satMix));

    // TAPE LIMITER / OUTPUT
    layout.add(choice(ids::ceiling, "Ceiling", { "0", "-0.3", "-1", "-3" }, d.ceiling));
    layout.add(choice(ids::softness, "Softness", { "Hard", "1/2", "Tape", "Soft" }, d.softness));
    layout.add(choice(ids::output, "Output", { "-6", "-3", "0", "+3", "+6" }, d.output));

    layout.add(choice(ids::meterSource, "Meter", { "Input", "GR", "Output" }, 2));
    layout.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { ids::bypass, 1 }, "Bypass", false));

    return layout;
}

} // namespace chano1
