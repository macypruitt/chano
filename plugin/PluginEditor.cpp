#include "PluginEditor.h"
#include "Chano1Assets.h"
#include <cstring>

namespace {
const char* const kSliderIds[] = {
    chano1::ids::lowCut, chano1::ids::highCut, chano1::ids::low, chano1::ids::lowMid, chano1::ids::highMid, chano1::ids::high
};
const char* const kComboIds[] = {
    chano1::ids::drive, chano1::ids::knee, chano1::ids::speed, chano1::ids::release, chano1::ids::scFilter, chano1::ids::compMix,
    chano1::ids::character, chano1::ids::heat, chano1::ids::satLowCut, chano1::ids::satHighCut, chano1::ids::oversample, chano1::ids::satMix,
    chano1::ids::ceiling, chano1::ids::softness, chano1::ids::output, chano1::ids::meterSource
};
const char* const kUiWidthProperty = "uiWidth";

juce::WebBrowserComponent::Resource makeResource(const char* data, int size, const char* mime)
{
    juce::WebBrowserComponent::Resource r;
    r.data.resize((size_t) size);
    std::memcpy(r.data.data(), data, (size_t) size);
    r.mimeType = mime;
    return r;
}
}

Chano1Editor::Chano1Editor(Chano1Processor& p)
    : AudioProcessorEditor(&p), proc(p)
{
    auto options = juce::WebBrowserComponent::Options {}
                       .withBackend(juce::WebBrowserComponent::Options::Backend::webview2)
                       .withWinWebView2Options(juce::WebBrowserComponent::Options::WinWebView2 {}
                                                   .withUserDataFolder(juce::File::getSpecialLocation(juce::File::tempDirectory)))
                       .withNativeIntegrationEnabled()
                       .withResourceProvider([](const juce::String& url) { return getResource(url); });

    for (const char* id : kSliderIds)
    {
        sliderRelays.push_back(std::make_unique<juce::WebSliderRelay>(id));
        options = options.withOptionsFrom(*sliderRelays.back());
    }
    for (const char* id : kComboIds)
    {
        comboRelays.push_back(std::make_unique<juce::WebComboBoxRelay>(id));
        options = options.withOptionsFrom(*comboRelays.back());
    }
    options = options.withOptionsFrom(bypassRelay);

    web = std::make_unique<Browser>(options);

    for (size_t i = 0; i < sliderRelays.size(); ++i)
        if (auto* param = proc.apvts.getParameter(kSliderIds[i]))
            sliderAttachments.push_back(std::make_unique<juce::WebSliderParameterAttachment>(*param, *sliderRelays[i], nullptr));

    for (size_t i = 0; i < comboRelays.size(); ++i)
        if (auto* param = proc.apvts.getParameter(kComboIds[i]))
            comboAttachments.push_back(std::make_unique<juce::WebComboBoxParameterAttachment>(*param, *comboRelays[i], nullptr));

    if (auto* param = proc.apvts.getParameter(chano1::ids::bypass))
        bypassAttachment = std::make_unique<juce::WebToggleButtonParameterAttachment>(*param, bypassRelay, nullptr);

    addAndMakeVisible(*web);
    web->goToURL(juce::WebBrowserComponent::getResourceProviderRoot());

    // Fixed 2:1 panel, resizable from 75 % to 150 %. The size is remembered with the plugin state.
    setResizable(true, false);
    getConstrainer()->setFixedAspectRatio((double) baseWidth / baseHeight);
    setResizeLimits(baseWidth * 3 / 4, baseHeight * 3 / 4, baseWidth * 3 / 2, baseHeight * 3 / 2);
    const int w = juce::jlimit(baseWidth * 3 / 4, baseWidth * 3 / 2,
                               (int) proc.apvts.state.getProperty(kUiWidthProperty, baseWidth));
    setSize(w, w * baseHeight / baseWidth);

    startTimerHz(30);
}

Chano1Editor::~Chano1Editor()
{
    stopTimer();
}

void Chano1Editor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff1f2420));
}

void Chano1Editor::resized()
{
    if (web != nullptr)
        web->setBounds(getLocalBounds());
    proc.apvts.state.setProperty(kUiWidthProperty, getWidth(), nullptr);
}

void Chano1Editor::timerCallback()
{
    juce::DynamicObject::Ptr m = new juce::DynamicObject();
    m->setProperty("in", (double) proc.meters.inputPeak.load(std::memory_order_relaxed));
    m->setProperty("out", (double) proc.meters.outputPeak.load(std::memory_order_relaxed));
    m->setProperty("gr", (double) proc.meters.gainReductionDb.load(std::memory_order_relaxed));
    m->setProperty("shaved", (double) proc.meters.shavedDb.load(std::memory_order_relaxed));
    m->setProperty("clip", proc.meters.clip.exchange(false, std::memory_order_relaxed));
    web->emitEventIfBrowserIsVisible("meters", juce::var(m.get()));
}

std::optional<juce::WebBrowserComponent::Resource> Chano1Editor::getResource(const juce::String& url)
{
    const auto path = url.upToFirstOccurrenceOf("?", false, false);

    if (path == "/" || path == "/index.html")
        return makeResource(Chano1Assets::index_html, Chano1Assets::index_htmlSize, "text/html");
    if (path == "/panel.css")
        return makeResource(Chano1Assets::panel_css, Chano1Assets::panel_cssSize, "text/css");
    if (path == "/panel.js")
        return makeResource(Chano1Assets::panel_js, Chano1Assets::panel_jsSize, "text/javascript");
    if (path == "/juce/index.js") // JUCE's own webview-interop library
        return makeResource(Chano1Assets::index_js, Chano1Assets::index_jsSize, "text/javascript");

    return std::nullopt;
}
