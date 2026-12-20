#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class GlueMaidAudioProcessorEditor final : public juce::AudioProcessorEditor,
                                          private juce::Timer
{
public:
    explicit GlueMaidAudioProcessorEditor (GlueMaidAudioProcessor&);
    ~GlueMaidAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    GlueMaidAudioProcessor& audioProcessor;

    juce::Slider glue, scHp, mix, output;
    juce::ToggleButton punch, soft, clip, bypass;
    juce::ComboBox presetBox;
    juce::TooltipWindow tooltipWindow { this, 600 };

    juce::Label inLbl, crestLbl, grLbl, outLbl;
    juce::Rectangle<int> grMeterBounds;
    float grDisplayDb = 0.0f;

    using Attach = juce::AudioProcessorValueTreeState::SliderAttachment;
    using BAttach = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<Attach> aGlue, aSc, aMix, aOut;
    std::unique_ptr<BAttach> aPunch, aSoft, aClip, aBypass;

    void setupKnob(juce::Slider& s, const juce::String& name,
                   const juce::String& suffix, const juce::String& tooltip);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GlueMaidAudioProcessorEditor)
};
