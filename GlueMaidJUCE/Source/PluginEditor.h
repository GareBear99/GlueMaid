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

    // Third dot: Void Gold whole-panel theme. When true the
    // look-and-feel paints ticks/labels/gloss for the black void
    // panel instead of the cream Lite panel.
    bool voidGold = false;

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
    void paintPatternMeter (juce::Graphics&);
    void updatePatternAnalysis();
    juce::Rectangle<float> backdropDotBounds (int dot) const;
    bool isVoidGold() const { return selectedDot == 2; }

    GlueMaidAudioProcessor& audioProcessor;
    GlueMaidLookAndFeel lookAndFeel;

    juce::Slider glue, scHp, mix, output;
    // Smart Glue sits where the bypass button used to be: bypass
    // is a host command only, never a button on the panel. Smart
    // Glue is a real saved parameter -- the pattern analyzer
    // acting on the DSP (steady/dense patterns glued firmer,
    // punchy/sparse patterns left alive) and classifying the
    // pattern on the meter under the button panel.
    // CRUSH is first in the stack, above Punch, Soft, Clip and
    // Smart Glue (Gary's placement). All five buttons are uniform.
    juce::ToggleButton crush, punch, soft, clip, smartGlue;
    juce::ComboBox presetBox;
    juce::TooltipWindow tooltipWindow { this, 600 };

    juce::Rectangle<int> headerBounds, displayBounds, statsBounds, knobRowBounds;
    juce::Rectangle<int> patternBounds;
    float grDisplayDb = 0.0f;
    float grAvgDisplayDb = 0.0f;   // editor-side slow average for GR AVG
    float uiScale = 1.0f;
    float inDb = -120.0f, outDb = -120.0f, crestVal = 0.0f;
    std::deque<float> grHistory;
    juce::Image marbleCache;   // 20 Hz, ~12 s of gain reduction

    // Exact deep-GR visualizer glow (reference still) plus the
    // three dots under the visualizer's left corner, in order:
    // 0 matte white (black glass, cream Lite panel), 1 warm
    // (heated backdrop, cream Lite panel), 2 Void Gold (finished
    // theme: black void panel, gold cracks going by in depth
    // with the slow zap). Starts on the first, matte white dot.
    int selectedDot = 0;
    int hoveredDot = -1;       // 0 matte white, 1 warm, 2 void gold, -1 none

    // Pattern analyzer state, from the live meter stream.
    juce::String patternClass = "STEADY";
    float patternRegularity = 0.0f;   // 0..1 autocorrelation peak
    float patternActivity = 0.0f;     // 0..1 transient density
    bool displayHovered = false;
    float glowHeat = 0.0f;     // smoothed gain-reduction depth 0..1
    float glowPulse = 0.0f;    // 3.2 s breathing phase
    bool marbleCacheVoid = false;
    float voidPhase = 0.0f;    // void-gold crack travel, seconds
    float voidEnergy = 0.0f;   // slow sound feed for the zap

    using Attach = juce::AudioProcessorValueTreeState::SliderAttachment;
    using BAttach = juce::AudioProcessorValueTreeState::ButtonAttachment;

    std::unique_ptr<Attach> aGlue, aSc, aMix, aOut;
    std::unique_ptr<BAttach> aCrush, aPunch, aSoft, aClip, aSmartGlue;

    void setupKnob (juce::Slider& s, const juce::String& name,
                    const juce::String& suffix, const juce::String& tooltip);
    void setupToggle (juce::ToggleButton& b, const juce::String& name,
                      const juce::String& tooltip);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GlueMaidAudioProcessorEditor)
};
