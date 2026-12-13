// The chano 1 panel: a WebView showing ui/index.html, with every control bound to
// its parameter through a JUCE web relay of the same id (slider relays for the
// continuous knobs, combo-box relays for the stepped switches).
#pragma once
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"

class Chano1Editor final : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit Chano1Editor(Chano1Processor&);
    ~Chano1Editor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

    static constexpr int baseWidth = 1080, baseHeight = 540;

private:
    struct Browser final : juce::WebBrowserComponent
    {
        using juce::WebBrowserComponent::WebBrowserComponent;
        // Single page: never navigate away from the embedded panel.
        bool pageAboutToLoad(const juce::String& url) override { return url == getResourceProviderRoot(); }
    };

    void timerCallback() override;
    static std::optional<juce::WebBrowserComponent::Resource> getResource(const juce::String& url);

    Chano1Processor& proc;

    // Order matters: relays must outlive the browser, attachments go first.
    std::vector<std::unique_ptr<juce::WebSliderRelay>> sliderRelays;
    std::vector<std::unique_ptr<juce::WebComboBoxRelay>> comboRelays;
    juce::WebToggleButtonRelay bypassRelay { chano1::ids::bypass };
    std::unique_ptr<Browser> web;
    std::vector<std::unique_ptr<juce::WebSliderParameterAttachment>> sliderAttachments;
    std::vector<std::unique_ptr<juce::WebComboBoxParameterAttachment>> comboAttachments;
    std::unique_ptr<juce::WebToggleButtonParameterAttachment> bypassAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(Chano1Editor)
};
