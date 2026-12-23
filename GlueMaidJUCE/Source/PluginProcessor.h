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
    void processBlockBypassed (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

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
        static constexpr const char* smartGlue = "smartGlue";
        static constexpr const char* crush = "crush";
        // Range: maximum main-path gain reduction, in dB, as a
        // negative value like Ableton/Cytomic (-70 = full range,
        // effectively unlimited; -6 = gain reduction never
        // exceeds 6 dB; 0 = no main-path compression).
        static constexpr const char* range = "range";
        // Feedback detector topology (PAPER 4.10): detector senses
        // post-gain-reduction signal. Off by default, every preset
        // off, so approved feedforward sound is unchanged.
        static constexpr const char* feedback = "feedback";
        // Host-command bypass only: no editor button. The DAW's own
        // bypass command drives this standard parameter.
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
        float sampleRate = 48000.0f;
        std::uint64_t sequence = 0;
    };
    gluemaid::TripleBuffer<MeterFrame> meters;

    // Block-rate gain-reduction stream for the editor's history trace.
    // SPSC: audio thread pushes one value per block WITH its sample
    // count, so the editor generates history points from audio time
    // (one point per exact 50 ms of audio), never from UI tick count.
    // Generating one point per editor tick fabricated the trace:
    // ticks with no new audio repeated held/decayed values (the
    // sawtooth, then the straight line after Smart Glue), and ticks
    // after several blocks collapsed them into one peak. A full ring
    // drops display samples, never audio.
    struct GrBlock { float grDb = 0.0f; int numSamples = 0; };
    gluemaid::SpscRing<GrBlock, 1024> grHistoryQueue;

    // Live spectrum equalizer feed (Void Gold only): mono mixdown
    // of the actual output,
    // pushed sample-by-sample by the audio thread into a bounded
    // lock-free SPSC ring and drained by the editor, which runs the
    // FFT in the editor's timer callback, which JUCE runs on the
    // message thread (there is no separate timer thread). The
    // audio thread never locks, never allocates and never waits for graphics; a full ring drops
    // display samples, never audio, and no FFT work runs on the audio
    // thread, so latency stays exactly 0 samples. Pushing is skipped
    // entirely while no editor is open and while the matte white or
    // warm dot is selected; only Void Gold requests the feed.
    gluemaid::SpscRing<float, 32768> spectrumQueue;
    std::atomic<bool> spectrumDisplayWanted { false };

    // Smart Glue steering state, exposed for verification: the
    // exact bounded targets the pattern steering produced.
    struct SmartState
    {
        float amount = 1.0f, thresholdDb = -18.0f, ratio = 2.0f;
        float kneeDb = 6.0f, attackMs = 10.0f, releaseMs = 120.0f;
        float makeupDb = 0.0f, crushBlend = 0.60f, crest = 2.0f;
        float grAvgDb = 0.0f, steady = 0.0f, sparsePunch = 0.0f;
        // Dual-release verification state (section 4.8): applied
        // gain reduction and memory in dB, release charge 0..1.
        float grAppliedDb = 0.0f, grMemoryDb = 0.0f, relCharge = 0.0f;
        float rangeCapDb = 70.0f; // current smoothed cap magnitude, dB
        float feedbackAmt = 0.0f; // smoothed topology amount 0..1
    };
    // The audio thread publishes a coherent SmartState snapshot
    // through its own triple buffer (see publishMeters); readers
    // never touch the audio-thread steering floats directly, so
    // verification cannot race the DSP. Single-reader: call from
    // one thread at a time (editor/verification), never audio.
    SmartState getSmartState() const
    {
        SmartState fresh;
        if (smartSnapshot.acquire (fresh))
            lastSmartState = fresh;
        return lastSmartState;
    }

    // Selected presentation dot (0 matte white, 1 warm, 2 Void
    // Gold). Presentation only -- never read by the DSP. Stored
    // on the processor so it survives editor close/reopen and is
    // written into plugin state; old sessions without the
    // property restore to matte white.
    int getEditorDot() const noexcept
    {
        return juce::jlimit (0, 2, editorDot.load (std::memory_order_relaxed));
    }
    void setEditorDot (int dot) noexcept
    {
        editorDot.store (juce::jlimit (0, 2, dot),
                         std::memory_order_relaxed);
    }

    struct Preset
    {
        const char* name;
        float glue; bool punch; bool soft; float scHp; float mix; float output; bool clip; bool smartGlue; bool crush; float range; bool feedback;
    };
    static const std::vector<Preset>& getPresets();

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParams();
    void parameterChanged (const juce::String& parameterID, float newValue) override;

    static inline float clamp01(float x) { return std::isfinite (x) ? juce::jlimit(0.0f, 1.0f, x) : 0.0f; }
    static inline float dbToLin(float db) { return std::pow(10.0f, (std::isfinite (db) ? juce::jlimit(-120.0f, 120.0f, db) : 0.0f) / 20.0f); }
    static inline float linToDb(float lin) { return 20.0f * std::log10(std::max(std::isfinite (lin) ? lin : 0.0f, 1.0e-12f)); }

    void updateTargets (int numSamples);
    void applyPreset (int index);
    void processBlockInternal (juce::AudioBuffer<float>& buffer, bool forceDry);
    void processChunk (juce::AudioBuffer<float>& buffer, int numCh, int numSamples,
                       bool forceDry);

    float sr = 44100.0f;
    int maxBlock = 512;
    int currentProgram = 0;
    int lastNumCh = 0;

    // Raw parameter pointers cached once at construction, so the audio
    // thread never does APVTS string-hash lookups per block.
    std::atomic<float>* glueParam = nullptr;
    std::atomic<float>* punchParam = nullptr;
    std::atomic<float>* softParam = nullptr;
    std::atomic<float>* scHpParam = nullptr;
    std::atomic<float>* mixParam = nullptr;
    std::atomic<float>* outputParam = nullptr;
    std::atomic<float>* clipParam = nullptr;
    std::atomic<float>* smartGlueParam = nullptr;
    std::atomic<float>* crushParam = nullptr;
    std::atomic<float>* rangeParam = nullptr;
    std::atomic<float>* feedbackParam = nullptr;
    std::atomic<float>* bypassParam = nullptr;

    // Sidechain HP (detector only), one per channel (mono uses [0]).
    // Double precision: at 192 kHz a 20 Hz high-pass has its poles so
    // close to z = 1 that float coefficients measurably shift the corner.
    juce::dsp::IIR::Filter<double> scHP[2];

    // Zero-latency soft-clip ceiling: first-order ADAA (antiderivative
    // antialiasing) tanh at the host sample rate, with the extrapolation
    // compensation described in processChunk. Unity small-signal gain,
    // 0 dBFS ceiling, and no oversampling filter, so the plugin reports
    // and measures 0 samples of latency. Previous input sample per channel
    // is the only state.
    float clipPrev[2] = { 0.0f, 0.0f };
    // Envelope-faded compensation + causal true-peak gain state
    // (zero-latency ceiling, PAPER section 4.11). Stereo-linked:
    // one envelope and one gain, driven by the loudest channel, so
    // the image never shifts. Ring holds past ceiling output only.
    double clipEnv = 0.0;
    double clipTpGain = 1.0;
    double clipRing[2][12] = {};
    double clipRecent[8] = {};
    int clipRingPos = 0;
    std::uint64_t meterSequence = 0;

    void publishMeters (float grDb, float inRms, float outRms, float crest,
                        int numSamples) noexcept
    {
        // Coherent Smart Glue snapshot for getSmartState(), filled
        // here on the audio thread from the steering state itself.
        auto& smart = smartSnapshot.writeSlot();
        smart.amount = smartAmt;
        smart.thresholdDb = targetThreshDb;
        smart.ratio = targetRatio;
        smart.kneeDb = targetKneeDb;
        smart.attackMs = atkMs;
        smart.releaseMs = relMs;
        smart.makeupDb = 20.0f * std::log10 (
            std::max (makeupSm.getCurrentValue(), 1.0e-6f));
        smart.crushBlend = crushBlendTarget;
        smart.crest = crestSmooth;
        smart.grAvgDb = grAvgDb;
        smart.steady = lastSteady;
        smart.sparsePunch = lastSparsePunch;
        smart.grAppliedDb = grSmoothDb;
        smart.grMemoryDb = grMemoryDb;
        smart.relCharge = relCharge;
        smart.rangeCapDb = rangeSm.getCurrentValue();
        smart.feedbackAmt = feedbackAmt;
        smartSnapshot.publish();
        auto& frame = meters.writeSlot();
        frame.grDb = grDb;
        frame.inRms = inRms;
        frame.outRms = outRms;
        frame.crest = crest;
        frame.sampleRate = sr;
        frame.sequence = ++meterSequence;
        meters.publish();
        grHistoryQueue.push ({ grDb, numSamples });
    }

    // Detector state
    float env = 0.0f;
    // Program-dependent dual release, in the gain-reduction (dB)
    // domain (docs/PAPER.md section 4.8). A memory state charges
    // only under sustained or repeated gain reduction; its charge
    // interpolates the release coefficient between a fast branch
    // (isolated peaks recover quickly) and a slow branch
    // (sustained material releases slowly instead of pumping).
    float grSmoothDb = 0.0f;  // applied gain reduction, dB
    float grMemoryDb = 0.0f;  // sustained-GR memory, dB
    float relCharge = 0.0f;   // clamp(memory/2 dB), 0..1
    // Parallel CRUSH path state: its own faster envelope and gain
    // smoothing, fed by the same stereo-linked detector signal as
    // the main path, so the two paths are phase-coherent and the
    // blend adds no latency. It runs warm even while CRUSH is off,
    // so toggling never steps from frozen state.
    float crushEnv = 0.0f;
    float crushGainSmooth = 1.0f;
    float crushBlendTarget = 0.60f; // bounded, Smart-adapted in updateTargets

    // Smoothed parameters — advanced per sample in processBlock.
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> mixSm;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> outSm;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> makeupSm;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> crushSm;
    // Range cap magnitude in dB (0..70), ramped per sample so
    // automating Range never clicks: the applied gain reduction
    // follows the ramped cap instead of stepping to it.
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> rangeSm;
    // Feedback amount 0..1 ramped ~120 ms so switching topology
    // never clicks or steps the detector level.
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> feedbackSm;
    float feedbackAmt = 0.0f;

    // Derived compressor targets (smoothed over time, see updateTargets).
    float targetThreshDb = -18.0f;
    float targetRatio = 2.0f;
    float targetKneeDb = 6.0f;
    float atkMs = 10.0f;
    float relMs = 120.0f;
    float grAvgDb = 0.0f;          // slow average GR, drives auto makeup
    float smartAmt = 1.0f;         // smoothed Smart Glue amount 0..1
    float lastSteady = 0.0f;       // Smart steadiness term q, 0..1
    float lastSparsePunch = 0.0f;  // Smart sparse-punch term p, 0..1
    bool targetsInitialised = false;

    // Time-based crest analysis (exponential windows, block-size invariant).
    float peakEnv = 0.0f;          // decaying peak, tau ~300 ms
    float meanSqEnv = 0.0f;        // decaying mean square, tau ~300 ms
    float crestSmooth = 2.0f;      // crest factor, tau ~150 ms

    // Scratch buffers, pre-sized to the fixed 512-sample internal
    // chunk in the constructor: processBlock never allocates or
    // resizes, whatever block size the host hands over (oversized
    // blocks are chunked through non-owning views).
    static constexpr int internalChunkSamples = 512;
    juce::AudioBuffer<float> dryCopy;
    juce::AudioBuffer<float> wetBuf;

    // Cached dual-release coefficient table over charge q in [0,1],
    // keyed by the exact relMs and sample rate it was built from.
    // Rebuilt only when that key changes, with the identical
    // formula and inputs as the previous per-chunk rebuild, so the
    // coefficients -- and therefore the audio -- are bit-identical.
    std::array<float, 512> envRelTable {};
    float envRelTableRelMs = 0.0f;
    float envRelTableSr = 0.0f;
    bool envRelTableValid = false;

    std::atomic<bool> dirty { true };
    std::atomic<int> editorDot { 0 };
    mutable gluemaid::TripleBuffer<SmartState> smartSnapshot;
    mutable SmartState lastSmartState;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GlueMaidAudioProcessor)
};
