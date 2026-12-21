#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

// GlueMaid editor: clean white marble panel with balanced gold gloss
// trim and corner screws, boxed MAID wordmark, big black central
// gain-reduction display in a slim tapered gold rim, readout strip
// integrated into the display foot, hardware knobs with gold bezels,
// engraved labels, cyber-angle toggle box. Layout scales
// proportionally with window size (960x625 design size).
// DSP and parameters are untouched; this file is presentation only.

class GlueMaidLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    GlueMaidLookAndFeel();

    // UI scale relative to the 960x625 design size; set by the editor
    // on resize so type and trim scale with the panel.
    float scale = 1.0f;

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
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;

private:
    void timerCallback() override;
    void paintHeader (juce::Graphics&);
    void paintDisplay (juce::Graphics&);
    void paintKnobLabels (juce::Graphics&);
    void paintStats (juce::Graphics&);
    void paintBackdropDots (juce::Graphics&);
    juce::Rectangle<float> backdropDotBounds (bool warm) const;

    GlueMaidAudioProcessor& audioProcessor;
    GlueMaidLookAndFeel lookAndFeel;

    juce::Slider glue, scHp, mix, output;
    juce::ToggleButton punch, soft, clip, bypass;
    juce::ComboBox presetBox;
    juce::TooltipWindow tooltipWindow { this, 600 };

    juce::Rectangle<int> headerBounds, displayBounds, statsBounds, knobRowBounds;
    float grDisplayDb = 0.0f;
    float grAvgDisplayDb = 0.0f;   // editor-side slow average for GR AVG
    float uiScale = 1.0f;
    float inDb = -120.0f, outDb = -120.0f, crestVal = 0.0f;
    std::deque<float> grHistory;
    juce::Image marbleCache;   // 20 Hz, ~12 s of gain reduction

    // Exact deep-GR visualizer glow (reference still) plus the two
    // backdrop dots under the visualizer's left corner. Starts
    // black/dark; the warm dot switches to the heated backdrop.
    bool warmBackdrop = false;
    int hoveredDot = -1;       // 0 dark, 1 warm, -1 none
    bool displayHovered = false;
    float glowHeat = 0.0f;     // smoothed gain-reduction depth 0..1
    float glowPulse = 0.0f;    // 3.2 s breathing phase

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
