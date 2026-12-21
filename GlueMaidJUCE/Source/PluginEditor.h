#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

// GlueMaid editor: CARVE proportions, Void Relic finish (satin ivory
// temple stone, polished gold, void-dark display, amber glow), boxed
// MAID wordmark, and pulsing redstone cracks whose glow is tied to
// gain-reduction activity. Presentation only; DSP is untouched.

class GlueMaidLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    GlueMaidLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle,
                           float rotaryEndAngle, juce::Slider&) override;

    void drawToggleButton (juce::Graphics&, juce::ToggleButton&,
                           bool shouldDrawButtonAsHighlighted,
                           bool shouldDrawButtonAsDown) override;

    void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH,
                       juce::ComboBox&) override;

    void drawLabel (juce::Graphics&, juce::Label&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getLabelFont (juce::Label&) override;
    juce::Font getPopupMenuFont() override;
};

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
    void paintHeader (juce::Graphics&);
    void paintDisplay (juce::Graphics&);
    void paintKnobLabels (juce::Graphics&);
    void paintStats (juce::Graphics&);
    void paintRedstoneCracks (juce::Graphics&);

    GlueMaidAudioProcessor& audioProcessor;
    GlueMaidLookAndFeel lookAndFeel;

    juce::Slider glue, scHp, mix, output;
    juce::ToggleButton punch, soft, clip, bypass;
    juce::ComboBox presetBox;
    juce::TooltipWindow tooltipWindow { this, 600 };

    juce::Rectangle<int> headerBounds, displayBounds, statsBounds, knobRowBounds;
    float grDisplayDb = 0.0f;
    float inDb = -120.0f, outDb = -120.0f, crestVal = 0.0f;
    std::deque<float> grHistory;
    float pulsePhase = 0.0f;   // redstone breathing phase, GR-driven rate
    juce::Image marbleCache;   // 20 Hz, ~12 s of gain reduction

    using Attach = juce::AudioProcessorValueTreeState::SliderAttachment;
    using BAttach = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<Attach> aGlue, aSc, aMix, aOut;
    std::unique_ptr<BAttach> aPunch, aSoft, aClip, aBypass;

    void setupKnob (juce::Slider& s, const juce::String& name,
                    const juce::String& suffix, const juce::String& tooltip);
    void setupToggle (juce::ToggleButton& b, const juce::String& name,
                      const juce::String& tooltip);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GlueMaidAudioProcessorEditor)
};
