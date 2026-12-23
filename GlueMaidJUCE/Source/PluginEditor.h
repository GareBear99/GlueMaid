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

    // Live spectrum equalizer state, exposed for verification: 56
    // log-frequency bands from 20 Hz to 20 kHz, levels in dBFS,
    // analysed from the real output audio (see updateSpectrum).
    // Void Gold specifically: matte white and warm neither feed,
    // analyse nor paint the equalizer.
    static constexpr int spectrumBands = 56;
    static float spectrumBandCentreHz (int band);
    const std::array<float, spectrumBands>& getSpectrumLevelsDb() const
    {
        return spectrumLevelsDb;
    }

    // Pattern classification state, exposed for verification.
    juce::String getPatternClass() const { return patternClass; }
    float getPatternRegularity() const { return patternRegularity; }
    float getPatternActivity() const { return patternActivity; }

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
    void updateSpectrum();
    juce::Rectangle<float> backdropDotBounds (int dot) const;
    bool isVoidGold() const { return selectedDot == 2; }

    GlueMaidAudioProcessor& audioProcessor;
    GlueMaidLookAndFeel lookAndFeel;

    juce::Slider glue, scHp, mix, range, output;
    // Smart Glue occupies this panel position; the standard host
    // parameter has no button and no panel indicator. Smart
    // Glue is a real saved parameter -- the pattern analyzer
    // acting on the DSP (steady/dense patterns glued firmer,
    // punchy/sparse patterns left alive) and classifying the
    // pattern on the meter under the button panel.
    // CRUSH is first in the stack, above Punch, Soft, Clip,
    // Feedback and Smart Glue. All six uniform.
    juce::ToggleButton crush, punch, soft, clip, feedback, smartGlue;
    juce::ComboBox presetBox;
    juce::TooltipWindow tooltipWindow { this, 600 };

    juce::Rectangle<int> headerBounds, displayBounds, statsBounds, knobRowBounds;
    juce::Rectangle<int> patternBounds;
    float grDisplayDb = 0.0f;
    float grAvgDisplayDb = 0.0f;   // editor-side slow average for GR AVG
    float uiScale = 1.0f;
    float inDb = -120.0f, outDb = -120.0f, crestVal = 0.0f;
    std::deque<float> grHistory;
    // Consecutive editor ticks with no new meter frame. A single
    // missed tick is normal (host block longer than the 50 ms UI
    // tick, UI hitch) and must hold, not decay: decaying on every
    // missed tick and pushing that value into the history made
    // the trace alternate real/decayed point by point -- the
    // regular sawtooth that read as spiky/broken. Decay to
    // rest only after a sustained gap (host genuinely stopped).
    int meterMissedTicks = 0;
    int spectrumMissedTicks = 0;
    // History generation by audio time: weighted GR sum and sample
    // count carried between ticks; one history point is emitted per
    // exact 50 ms of audio (mean GR over that window), however many
    // editor ticks that takes. No audio, no point -- never a repeated
    // held value. Sustained host stop decays at tick rate instead.
    double grWindowSum = 0.0;
    int grWindowSamples = 0;
    juce::Image marbleCache;   // 20 Hz, ~12 s of gain reduction

    // Live spectrum equalizer (Void Gold only), analysed in the
    // editor timer callback (message thread, per JUCE Timer)
    // from the lock-free SPSC sample feed:
    // 4096-point Hann-windowed
    // FFT of the latest output audio, 56 log bands, fast attack /
    // slower release smoothing and falling peak caps. No analysis
    // runs on the audio thread, so latency stays 0 samples.
    static constexpr int spectrumFftOrder = 12;          // 4096 points
    static constexpr int spectrumFftSize = 1 << spectrumFftOrder;
    juce::dsp::FFT spectrumFft { spectrumFftOrder };
    juce::dsp::WindowingFunction<float> spectrumWindow
        { (size_t) spectrumFftSize,
          juce::dsp::WindowingFunction<float>::hann };
    std::array<float, 8192> spectrumRing {};
    int spectrumRingWrite = 0;
    int spectrumRingCount = 0;
    std::array<float, spectrumFftSize * 2> spectrumFftData {};
    std::array<float, spectrumBands> spectrumLevelsDb {};
    std::array<float, spectrumBands> spectrumPeaksDb {};
    std::array<int, spectrumBands> spectrumPeakHold {};
    float spectrumSampleRate = 48000.0f;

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
    juce::String patternCandidate;
    int patternCandidateTicks = 0;    // hysteresis: label hold
    int patternSilentTicks = 0;       // sustained-silence count
    float patternQuietFraction = 0.0f; // smoothed quiet-time share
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

    std::unique_ptr<Attach> aGlue, aSc, aMix, aRange, aOut;
    std::unique_ptr<BAttach> aCrush, aPunch, aSoft, aClip, aFeedback, aSmartGlue;

    void setupKnob (juce::Slider& s, const juce::String& name,
                    const juce::String& suffix, const juce::String& tooltip);
    void setupToggle (juce::ToggleButton& b, const juce::String& name,
                      const juce::String& tooltip);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GlueMaidAudioProcessorEditor)
};
