#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace {
// Same order as the members of chano1::Params: six continuous knobs, then the switches.
const char* const kChoiceIds[21] = {
    chano1::ids::lowCut, chano1::ids::highCut, chano1::ids::low, chano1::ids::lowMid, chano1::ids::highMid, chano1::ids::high,
    chano1::ids::drive, chano1::ids::knee, chano1::ids::speed, chano1::ids::release, chano1::ids::scFilter, chano1::ids::compMix,
    chano1::ids::character, chano1::ids::heat, chano1::ids::satLowCut, chano1::ids::satHighCut, chano1::ids::oversample, chano1::ids::satMix,
    chano1::ids::ceiling, chano1::ids::softness, chano1::ids::output
};
}

Chano1Processor::Chano1Processor()
    : AudioProcessor(BusesProperties()
                         .withInput("Input", juce::AudioChannelSet::stereo(), true)
                         .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "Chano1", chano1::createParameterLayout())
{
    for (int i = 0; i < 21; ++i)
        raw[i] = apvts.getRawParameterValue(kChoiceIds[i]);
    rawBypass = apvts.getRawParameterValue(chano1::ids::bypass);
    bypassParam = apvts.getParameter(chano1::ids::bypass);
}

void Chano1Processor::prepareToPlay(double sampleRate, int)
{
    strip.prepare(sampleRate);
    strip.setParams(readParams());
    setLatencySamples(strip.latencySamples());
}

bool Chano1Processor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();
    return in == out && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

chano1::Params Chano1Processor::readParams() const
{
    auto get = [this](int i) { return juce::roundToInt(raw[i]->load(std::memory_order_relaxed)); };
    auto val = [this](int i) { return (double) raw[i]->load(std::memory_order_relaxed); };
    chano1::Params p;
    p.lowCutHz = chano1::lowCutHzFromPos(val(0));
    p.highCutHz = chano1::highCutHzFromPos(val(1));
    p.lowDb = val(2);       p.lowMidDb = val(3);   p.highMidDb = val(4);  p.highDb = val(5);
    p.drive = get(6);       p.knee = get(7);       p.speed = get(8);
    p.release = get(9);     p.scFilter = get(10);  p.compMix = get(11);
    p.character = get(12);  p.heat = get(13);      p.satLowCut = get(14);
    p.satHighCut = get(15); p.oversample = get(16); p.satMix = get(17);
    p.ceiling = get(18);    p.softness = get(19);  p.output = get(20);
    p.bypass = rawBypass->load(std::memory_order_relaxed) > 0.5f;
    return p;
}

void Chano1Processor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int numSamples = buffer.getNumSamples();
    if (numSamples == 0 || buffer.getNumChannels() == 0)
        return;

    strip.setParams(readParams());
    float* left = buffer.getWritePointer(0);
    float* right = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : nullptr;
    const chano1::MeterFrame m = strip.process(left, right, numSamples);

    meters.inputPeak.store(m.inputPeak, std::memory_order_relaxed);
    meters.outputPeak.store(m.outputPeak, std::memory_order_relaxed);
    meters.gainReductionDb.store(m.gainReductionDb, std::memory_order_relaxed);
    meters.shavedDb.store(m.shavedDb, std::memory_order_relaxed);
    if (m.clip)
        meters.clip.store(true, std::memory_order_relaxed);
}

juce::AudioProcessorEditor* Chano1Processor::createEditor()
{
    return new Chano1Editor(*this);
}

void Chano1Processor::getStateInformation(juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary(*xml, destData);
}

void Chano1Processor::setStateInformation(const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary(data, sizeInBytes))
        if (xml->hasTagName(apvts.state.getType()))
            apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new Chano1Processor();
}
