#pragma once
#include <JuceHeader.h>
#include "LockFree.h"

// GlueMaid — stereo-linked, program-dependent bus glue compressor.
// See docs/PAPER.md for the design rationale and measurements.
class GlueMaidAudioProcessor final : public juce::AudioProcessor,
                                     private juce::AudioProcessorValueTreeState::Listener
{
public:
    GlueMaidAudioProcessor();
    ~GlueMaidAudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;

    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override;

    const juce::String getName() const override;
    bool acceptsMidi() const override;
    bool producesMidi() const override;
    bool isMidiEffect() const override;
    double getTailLengthSeconds() const override;

    int getNumPrograms() override;
    int getCurrentProgram() override;
    void setCurrentProgram (int index) override;
    const juce::String getProgramName (int index) override;
    void changeProgramName (int index, const juce::String& newName) override;

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::RangedAudioParameter* getBypassParameter() const override;

    juce::AudioProcessorValueTreeState apvts;

    struct IDs
    {
        static constexpr const char* glue   = "glue";
        static constexpr const char* punch  = "punch";
        static constexpr const char* soft   = "soft";
        static constexpr const char* scHp   = "scHp";
        static constexpr const char* mix    = "mix";
        static constexpr const char* output = "output";
        static constexpr const char* clip   = "clip";
        static constexpr const char* bypass = "bypass";
    };

    // One coherent metering frame, published by the audio thread through a
    // triple buffer so the editor never reads a torn mix of two blocks.
    struct MeterFrame
    {
        float grDb = 0.0f;
        float inRms = 0.0f;
        float outRms = 0.0f;
        float crest = 0.0f;
        std::uint64_t sequence = 0;
    };
    gluemaid::TripleBuffer<MeterFrame> meters;

    // Block-rate gain-reduction stream for the editor's history trace.
    // SPSC: audio thread pushes one value per block, editor drains at its
    // timer rate and keeps the peak, so transients between UI ticks are
    // not lost. A full ring drops display samples, never audio.
    gluemaid::SpscRing<float, 1024> grHistoryQueue;

    struct Preset
    {
        const char* name;
        float glue; bool punch; bool soft; float scHp; float mix; float output; bool clip;
    };
    static const std::vector<Preset>& getPresets();

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParams();
    void parameterChanged (const juce::String& parameterID, float newValue) override;

    static inline float clamp01(float x) { return juce::jlimit(0.0f, 1.0f, x); }
    static inline float dbToLin(float db) { return std::pow(10.0f, db / 20.0f); }
    static inline float linToDb(float lin) { return 20.0f * std::log10(std::max(lin, 1.0e-12f)); }

    void updateTargets (int numSamples);
    void applyPreset (int index);

    float sr = 44100.0f;
    int maxBlock = 512;
    int currentProgram = 0;

    // Sidechain HP (detector only), one per channel (mono uses [0]).
    juce::dsp::IIR::Filter<float> scHP[2];

    // Zero-latency soft-clip ceiling: first-order ADAA (antiderivative
    // antialiasing) tanh at the host sample rate. Unity small-signal gain,
    // 0 dBFS ceiling, and no oversampling filter, so the plugin reports
    // and measures 0 samples of latency. Previous input sample per channel
    // is the only state.
    float clipPrev[2] = { 0.0f, 0.0f };
    std::uint64_t meterSequence = 0;

    void publishMeters (float grDb, float inRms, float outRms, float crest) noexcept
    {
        auto& frame = meters.writeSlot();
        frame.grDb = grDb;
        frame.inRms = inRms;
        frame.outRms = outRms;
        frame.crest = crest;
        frame.sequence = ++meterSequence;
        meters.publish();
        grHistoryQueue.push (grDb);
    }

    // Detector state
    float env = 0.0f;
    float gainSmooth = 1.0f;

    // Smoothed parameters — advanced per sample in processBlock.
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> mixSm;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> outSm;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> makeupSm;

    // Derived compressor targets (smoothed over time, see updateTargets).
    float targetThreshDb = -18.0f;
    float targetRatio = 2.0f;
    float targetKneeDb = 6.0f;
    float atkMs = 10.0f;
    float relMs = 120.0f;
    float grAvgDb = 0.0f;          // slow average GR, drives auto makeup
    bool targetsInitialised = false;

    // Time-based crest analysis (exponential windows, block-size invariant).
    float peakEnv = 0.0f;          // decaying peak, tau ~300 ms
    float meanSqEnv = 0.0f;        // decaying mean square, tau ~300 ms
    float crestSmooth = 2.0f;      // crest factor, tau ~150 ms

    // Buffers
    juce::AudioBuffer<float> dryCopy;
    juce::AudioBuffer<float> wetBuf;

    std::atomic<bool> dirty { true };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GlueMaidAudioProcessor)
};
