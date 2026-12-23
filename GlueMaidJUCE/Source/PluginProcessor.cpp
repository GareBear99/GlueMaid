#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
const std::vector<GlueMaidAudioProcessor::Preset>& GlueMaidAudioProcessor::getPresets()
{
    //        name               glue  punch  soft   scHp   mix    out    clip   smart  crush  range
    // CRUSH is off by default and in most presets: it is a density
    // tool the user switches on, not a new always-on character.
    // Range ships at -70 dB (full) in every factory preset, so
    // no preset changes sound: Range is a ceiling the user pulls
    // in, not a new always-on character.
    // Feedback ships off in every preset: topology is a voicing
    // the user switches on, not a silent change to approved presets.
    // Only the two presets whose character calls for a crushed
    // parallel path underneath -- Dark / Heavy Bus and Parallel
    // Smash -- ship with it on.
    static const std::vector<Preset> presets = {
        { "Init",               40.0f, true,  false,  90.0f, 100.0f, 0.0f, true,  true,  false, -70.0f, false },
        { "Gentle Cohesion",    25.0f, false, true,   70.0f, 100.0f, 0.0f, true,  true,  false, -70.0f, false },
        { "Mix Bus Glue",       45.0f, true,  false, 100.0f, 100.0f, 0.0f, true,  true,  false, -70.0f, false },
        { "Drum Bus Tight",     60.0f, true,  false, 120.0f,  85.0f, 0.0f, true,  true,  false, -70.0f, false },
        { "Dark / Heavy Bus",   55.0f, true,  false, 110.0f,  90.0f, 0.0f, true,  true,  true,  -70.0f, false },
        { "Parallel Smash",     85.0f, true,  false,  90.0f,  35.0f, 0.0f, true,  true,  true,  -70.0f, false },
        { "Soft Vintage",       50.0f, false, true,   60.0f, 100.0f, 0.0f, false, false, false, -70.0f, false },
    };
    return presets;
}

//==============================================================================
GlueMaidAudioProcessor::GlueMaidAudioProcessor()
: AudioProcessor (BusesProperties().withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                                 .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
  apvts(*this, nullptr, "PARAMS", createParams())
{
    glueParam   = apvts.getRawParameterValue (IDs::glue);
    punchParam  = apvts.getRawParameterValue (IDs::punch);
    softParam   = apvts.getRawParameterValue (IDs::soft);
    scHpParam   = apvts.getRawParameterValue (IDs::scHp);
    mixParam    = apvts.getRawParameterValue (IDs::mix);
    outputParam = apvts.getRawParameterValue (IDs::output);
    clipParam   = apvts.getRawParameterValue (IDs::clip);
    smartGlueParam = apvts.getRawParameterValue (IDs::smartGlue);
    crushParam = apvts.getRawParameterValue (IDs::crush);
    rangeParam = apvts.getRawParameterValue (IDs::range);
    feedbackParam = apvts.getRawParameterValue (IDs::feedback);
    bypassParam = apvts.getRawParameterValue (IDs::bypass);

    for (auto* id : { IDs::glue, IDs::punch, IDs::soft, IDs::scHp, IDs::mix, IDs::output, IDs::clip, IDs::smartGlue, IDs::crush, IDs::range, IDs::feedback })
        apvts.addParameterListener(id, this);

    // Pre-size the scratch buffers here, in the constructor, so the
    // audio thread never allocates -- not even if a host calls
    // processBlock without prepareToPlay. 512 samples is the fixed
    // internal chunk; larger host blocks are chunked, never grown into.
    dryCopy.setSize (2, internalChunkSamples, false, true, false);
    wetBuf.setSize (2, internalChunkSamples, false, true, false);
}

GlueMaidAudioProcessor::~GlueMaidAudioProcessor()
{
    for (auto* id : { IDs::glue, IDs::punch, IDs::soft, IDs::scHp, IDs::mix, IDs::output, IDs::clip, IDs::smartGlue, IDs::crush, IDs::range, IDs::feedback })
        apvts.removeParameterListener (id, this);
}

const juce::String GlueMaidAudioProcessor::getName() const { return "GlueMaid"; }
bool GlueMaidAudioProcessor::acceptsMidi() const { return false; }
bool GlueMaidAudioProcessor::producesMidi() const { return false; }
bool GlueMaidAudioProcessor::isMidiEffect() const { return false; }
double GlueMaidAudioProcessor::getTailLengthSeconds() const { return 0.0; }

int GlueMaidAudioProcessor::getNumPrograms() { return (int) getPresets().size(); }
int GlueMaidAudioProcessor::getCurrentProgram() { return currentProgram; }

void GlueMaidAudioProcessor::setCurrentProgram (int index)
{
    if (juce::isPositiveAndBelow (index, getNumPrograms()))
        applyPreset (index);
}

const juce::String GlueMaidAudioProcessor::getProgramName (int index)
{
    if (juce::isPositiveAndBelow (index, getNumPrograms()))
        return getPresets()[(size_t) index].name;
    return {};
}

void GlueMaidAudioProcessor::changeProgramName (int, const juce::String&) {}

void GlueMaidAudioProcessor::applyPreset (int index)
{
    currentProgram = index;
    const auto& p = getPresets()[(size_t) index];

    auto set = [this] (const char* id, float value)
    {
        if (auto* param = apvts.getParameter (id))
            param->setValueNotifyingHost (param->convertTo0to1 (value));
    };

    set (IDs::glue,   p.glue);
    set (IDs::punch,  p.punch ? 1.0f : 0.0f);
    set (IDs::soft,   p.soft  ? 1.0f : 0.0f);
    set (IDs::scHp,   p.scHp);
    set (IDs::mix,    p.mix);
    set (IDs::output, p.output);
    set (IDs::clip,   p.clip  ? 1.0f : 0.0f);
    set (IDs::smartGlue, p.smartGlue ? 1.0f : 0.0f);
    set (IDs::crush,     p.crush     ? 1.0f : 0.0f);
    set (IDs::range,     p.range);
    set (IDs::feedback,  p.feedback ? 1.0f : 0.0f);
    dirty.store (true, std::memory_order_release);
}

bool GlueMaidAudioProcessor::hasEditor() const { return true; }
juce::AudioProcessorEditor* GlueMaidAudioProcessor::createEditor() { return new GlueMaidAudioProcessorEditor (*this); }

bool GlueMaidAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in  = layouts.getChannelSet (true, 0);
    const auto out = layouts.getChannelSet (false, 0);
    return in == out
        && (in == juce::AudioChannelSet::stereo() || in == juce::AudioChannelSet::mono());
}

juce::RangedAudioParameter* GlueMaidAudioProcessor::getBypassParameter() const
{
    return apvts.getParameter (IDs::bypass);
}

juce::AudioProcessorValueTreeState::ParameterLayout GlueMaidAudioProcessor::createParams()
{
    using P = juce::AudioParameterFloat;
    using B = juce::AudioParameterBool;
    using Attr = juce::AudioParameterFloatAttributes;

    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    // Original parameter IDs and defaults are unchanged so existing
    // sessions and automation restore identically. Smart Glue is the
    // one new parameter. "bypass" remains the standard host bypass
    // parameter, driven by the DAW command only -- there is no
    // bypass button in the editor; Smart Glue sits in its place.
    layout.add(std::make_unique<P>(juce::ParameterID{IDs::glue, 1},   "Glue",
                 juce::NormalisableRange<float>(0.f, 100.f, 0.01f), 40.f,
                 Attr().withLabel ("%")));
    layout.add(std::make_unique<B>(juce::ParameterID{IDs::punch, 1},  "Punch",  true));
    layout.add(std::make_unique<B>(juce::ParameterID{IDs::soft, 1},   "Soft",   false));
    layout.add(std::make_unique<P>(juce::ParameterID{IDs::scHp, 1},   "SC HP",
                 juce::NormalisableRange<float>(20.f, 250.f, 0.01f, 0.35f), 90.f,
                 Attr().withLabel ("Hz")));
    layout.add(std::make_unique<P>(juce::ParameterID{IDs::mix, 1},    "Mix",
                 juce::NormalisableRange<float>(0.f, 100.f, 0.01f), 100.f,
                 Attr().withLabel ("%")));
    layout.add(std::make_unique<P>(juce::ParameterID{IDs::output, 1}, "Output",
                 juce::NormalisableRange<float>(-24.f, 24.f, 0.01f), 0.f,
                 Attr().withLabel ("dB")));
    layout.add(std::make_unique<B>(juce::ParameterID{IDs::clip, 1},   "Clip",   true));
    layout.add(std::make_unique<B>(juce::ParameterID{IDs::smartGlue, 1}, "Smart Glue", true));
    // CRUSH: parallel crushed path blended underneath the main glue.
    // Off by default, so existing sessions restore with the exact
    // sound they had; only Dark / Heavy Bus and Parallel Smash
    // enable it as part of their character.
    layout.add(std::make_unique<B>(juce::ParameterID{IDs::crush, 1}, "Crush", false));
    // Range: gain-reduction cap, Ableton/Cytomic convention --
    // the value is the most negative gain reduction allowed, so
    // -70 dB is full range (the default, and every existing
    // session and preset restores with its exact sound), -6 dB
    // caps main-path gain reduction at 6 dB, and 0 dB allows no
    // main-path compression at all. Skew gives the useful
    // -18..0 dB region most of the knob travel.
    layout.add(std::make_unique<P>(juce::ParameterID{IDs::range, 1}, "Range",
                 juce::NormalisableRange<float>(-70.f, 0.f, 0.01f, 2.2f), -70.f,
                 Attr().withLabel ("dB")));
    // Feedback topology: off = approved feedforward detector;
    // on = detector senses the post-gain-reduction signal
    // (SSL/API OLD character, PAPER 4.10). Default off and off
    // in every factory preset, so sessions restore identically.
    layout.add(std::make_unique<B>(juce::ParameterID{IDs::feedback, 1}, "Feedback", false));
    layout.add(std::make_unique<B>(juce::ParameterID{IDs::bypass, 1}, "Bypass", false));

    return layout;
}

void GlueMaidAudioProcessor::parameterChanged (const juce::String&, float)
{
    dirty.store(true, std::memory_order_release);
}

void GlueMaidAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    // A host should never report a non-positive rate, but every time
    // constant below divides by it, so never trust it blindly.
    sr = (sampleRate > 0.0 && std::isfinite (sampleRate)) ? (float) sampleRate : 44100.0f;
    maxBlock = std::max(64, samplesPerBlock);
    lastNumCh = 0;

    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sr;
    spec.maximumBlockSize = (juce::uint32) maxBlock;
    spec.numChannels = 2;

    for (int ch=0; ch<2; ++ch)
    {
        scHP[ch].reset();
        scHP[ch].prepare(spec);
    }

    clipPrev[0] = clipPrev[1] = 0.0f;
    clipEnv = 0.0; clipTpGain = 1.0; clipRingPos = 0;
    for (auto& row : clipRing) for (auto& v : row) v = 0.0;
    for (auto& v : clipRecent) v = 0.0;
    // Zero latency by design: no oversampling, no lookahead, no linear
    // phase filtering anywhere in the signal path.
    setLatencySamples (0);

    // Scratch stays at the constructor's fixed 512-sample chunk
    // size regardless of the prepared maximum block size, so the
    // internal chunking (and therefore the sound) cannot depend on
    // what block size the host prepared with.
    envRelTableValid = false;

    // Initialise smoothers AT the current parameter values. The original code
    // reset() them (current = target = 0) and never advanced them, which made
    // first playback silent/frozen; see docs/PAPER.md §6.
    mixSm.reset(sr, 0.02);
    outSm.reset(sr, 0.02);
    makeupSm.reset(sr, 0.05);
    crushSm.reset(sr, 0.12); // ~120 ms blend ramp: no click or step on toggle
    rangeSm.reset(sr, 0.02); // 20 ms cap ramp: automation cannot click
    feedbackSm.reset(sr, 0.12); // topology ramp: no detector step
    mixSm.setCurrentAndTargetValue (clamp01 (mixParam->load() / 100.0f));
    outSm.setCurrentAndTargetValue (dbToLin (outputParam->load()));
    makeupSm.setCurrentAndTargetValue (1.0f);
    crushSm.setCurrentAndTargetValue (crushParam->load() > 0.5f ? crushBlendTarget : 0.0f);
    rangeSm.setCurrentAndTargetValue (juce::jlimit (0.0f, 70.0f, -rangeParam->load()));
    feedbackAmt = feedbackParam->load() > 0.5f ? 1.0f : 0.0f;
    feedbackSm.setCurrentAndTargetValue (feedbackAmt);

    env = 0.0f;
    grSmoothDb = 0.0f;
    grMemoryDb = 0.0f;
    relCharge = 0.0f;
    crushEnv = 0.0f;
    crushGainSmooth = 1.0f;
    grAvgDb = 0.0f;
    peakEnv = 0.0f;
    meanSqEnv = 0.0f;
    crestSmooth = 2.0f;
    smartAmt = smartGlueParam->load() > 0.5f ? 1.0f : 0.0f;
    targetsInitialised = false;

    dirty.store(true, std::memory_order_release);
}

void GlueMaidAudioProcessor::releaseResources() {}

// Program-dependent targets. Crest factor comes from exponential peak/RMS
// windows (time constants in seconds, updated per sample in processBlock),
// and the derived targets are themselves smoothed with a time constant based
// on elapsed samples — so behaviour no longer depends on host block size.
void GlueMaidAudioProcessor::updateTargets (int numSamples)
{
    const float glue01 = clamp01(glueParam->load() / 100.0f);
    const bool punch   = punchParam->load() > 0.5f;
    const bool soft    = softParam->load() > 0.5f;

    // Transientness proxy from crest factor (peak/RMS, linear).
    const float t = clamp01(juce::jmap(crestSmooth, 1.2f, 8.0f, 0.0f, 1.0f));
    const float sustain = 1.0f - t;

    // Smart Glue: the pattern analyzer, acting. The same crest /
    // density pattern the editor meter classifies steers the glue
    // itself, bounded so it can never run away: steady, dense
    // material (the faint case next to an aggressive bus glue) gets
    // a lower threshold, firmer ratio, narrower knee, faster timing
    // and a touch more makeup; punchy, sparse material gets the
    // opposite, so transients keep their life. The amount ramps
    // over ~120 ms so toggling never steps the sound.
    const float smartTarget = smartGlueParam->load() > 0.5f ? 1.0f : 0.0f;
    const float smartCoeff = 1.0f - std::exp (-(float) numSamples / (0.120f * sr));
    smartAmt += smartCoeff * (smartTarget - smartAmt);
    // Smart density must read the program pattern, not the
    // topology: feedback legitimately applies less gain
    // reduction at the same settings (PAPER 4.10, effective
    // ratio softens by 1/(1+k), k = 1-1/R), so raw averaged GR
    // would collapse the steadiness term and hinder Smart Glue
    // in feedback mode (measured: song mean GR 5.16 -> 1.01 dB,
    // density term to zero). Scale by the inverse softening
    // using the previous target ratio to estimate the equivalent
    // feedforward GR for steering only; makeup, meters and the
    // pattern analyzer still read applied GR actually heard.
    const float smartGrAvgDb = grAvgDb * (1.0f + feedbackAmt
        * (1.0f - 1.0f / juce::jmax (targetRatio, 1.2f)));
    const float density = clamp01 ((smartGrAvgDb - 1.25f) / 3.75f);
    const float steady = clamp01 (1.2f * sustain) * density;
    // Audited 2026-12-21: with the raw crest map, real punchy
    // material (crest estimate ~2.4, t ~0.18) barely steered at
    // all -- threshold moved 0.05 dB and attack 1.5 ms, so the
    // transient-protection side of Smart Glue was under-used.
    // The sparse-punch term is therefore scaled into its useful
    // range before the same hard bounds are applied; dense and
    // steady material are barely affected because their averaged
    // gain reduction already suppresses this term.
    const float sparsePunch = clamp01 (2.2f * t)
                              * clamp01 (1.0f - smartGrAvgDb / 6.0f);
    lastSteady = steady;
    lastSparsePunch = sparsePunch;

    // CRUSH blend: a fixed musical recipe (0.60 underneath the main
    // path) when Smart Glue is off. With Smart Glue on, the same
    // classified pattern adapts the blend within hard bounds --
    // steady, dense material takes more crushed body underneath,
    // punchy, sparse material takes less so transients stay clear.
    // Strengthened 2026-12-23: at 0.36 blend / +9 dB makeup CRUSH
    // measured only +0.66 dB RMS and +0.63 dB peak on the Final
    // Decree at Glue 75 (crest unchanged) -- a button called CRUSH
    // that reads as a small loudness nudge. Blend and makeup below
    // are the measured fix; see PAPER section 4.5.
    crushBlendTarget = juce::jlimit (0.32f, 0.84f,
        0.60f + smartAmt * (0.20f * steady - 0.16f * sparsePunch));

    const float thresh = -8.0f - 22.0f * glue01 - 4.0f * sustain
                         - smartAmt * (2.4f * steady - 0.8f * sparsePunch);
    float ratio = 1.4f + 2.6f * glue01;
    if (soft) ratio *= 0.75f;
    ratio *= 1.0f + smartAmt * (0.42f * steady - 0.18f * sparsePunch);
    ratio = juce::jlimit(1.2f, 6.0f, ratio);
    const float knee = (soft ? (10.0f + 6.0f * glue01) : (4.0f + 4.0f * glue01))
                       * (1.0f - smartAmt * 0.28f * steady
                          + smartAmt * 0.12f * sparsePunch);

    const float atkBase = soft ? 16.0f : 10.0f;
    const float relBase = soft ? 220.0f : 140.0f;
    const float atk = juce::jlimit(2.0f, 80.0f,
        (atkBase + 22.0f * sustain + (punch ? (14.0f + 10.0f * t) : (4.0f * sustain)))
        * (1.0f - smartAmt * 0.30f * steady + smartAmt * 0.35f * sparsePunch));
    const float rel = juce::jlimit(40.0f, 900.0f,
        (relBase + 260.0f * sustain + 60.0f * glue01)
        * (1.0f - smartAmt * 0.32f * steady + smartAmt * 0.18f * sparsePunch));

    if (! targetsInitialised)
    {
        targetThreshDb = thresh; targetRatio = ratio; targetKneeDb = knee;
        atkMs = atk; relMs = rel;
        targetsInitialised = true;
    }
    else
    {
        // ~80 ms smoothing on derived targets, scaled by elapsed time.
        const float a = 1.0f - std::exp (-(float) numSamples / (0.080f * sr));
        targetThreshDb += a * (thresh - targetThreshDb);
        targetRatio    += a * (ratio  - targetRatio);
        targetKneeDb   += a * (knee   - targetKneeDb);
        atkMs          += a * (atk    - atkMs);
        relMs          += a * (rel    - relMs);
    }

    // Auto makeup: up to +6 dB from Glue amount plus a quarter of the
    // (slowly averaged) gain reduction. Smoothed per sample via makeupSm.
    //
    // Range makeup scaling (2026-12-22, PAPER 4.9): makeup exists to
    // return level the gain reduction took away, so it must vanish
    // when Range forbids that reduction. Before this fix the
    // Glue-proportional term survived at Range 0 dB, where the main
    // path does not compress at all, and simply boosted the signal
    // (measured +1.62 dB at Mix Bus Glue, +3.60 dB at Glue 100, with
    // zero gain reduction). The whole makeup figure is therefore
    // scaled by clamp(cap / 3 dB, 0, 1): exactly zero at Range 0,
    // half at a 1.5 dB cap, and exactly 1.0f at any cap of 3 dB or
    // more -- including FULL and every factory preset, whose makeup
    // arithmetic is bit-identical to before. The scale reads the
    // Range parameter; makeupSm's 50 ms ramp smooths automation.
    const float rangeCapDb = std::isfinite (rangeParam->load())
        ? juce::jlimit (0.0f, 70.0f, -rangeParam->load()) : 70.0f;
    const float makeupScale = juce::jlimit (0.0f, 1.0f, rangeCapDb / 3.0f);
    const float makeupDb = makeupScale * juce::jlimit(0.0f, 7.0f,
        0.6f * glue01 * 6.0f + 0.25f * grAvgDb + smartAmt * 2.0f * steady);
    makeupSm.setTargetValue (dbToLin (makeupDb));

    if (dirty.exchange(false, std::memory_order_acq_rel))
    {
        float scHpHz = std::isfinite (scHpParam->load()) ? juce::jlimit (20.0f, 250.0f, scHpParam->load()) : 90.0f;
        // Punch bias: protect low-end by raising detector HP a bit.
        if (punch) scHpHz = juce::jlimit(20.0f, 250.0f, scHpHz + 30.0f);

        // ArrayCoefficients returns a plain std::array: no allocation on
        // the audio thread, unlike Coefficients::makeHighPass which
        // heap-allocates a ref-counted object.
        const auto c = juce::dsp::IIR::ArrayCoefficients<double>::makeHighPass((double) sr, (double) scHpHz, 0.707);
        for (int ch=0; ch<2; ++ch)
            *scHP[ch].coefficients = c;
    }
}

void GlueMaidAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    processBlockInternal (buffer, false);
}

// Host-command bypass path. Some hosts call this instead of
// processBlock when the plug-in is bypassed at the graph level, so
// it must keep the detector, envelope, crest, smoothers, clip state
// and meters exactly as warm as the in-processBlock bypass does:
// the full path runs into scratch and the untouched dry input is
// copied back bit-identically. Releasing bypass therefore never
// steps from frozen state, whichever route the host took.
void GlueMaidAudioProcessor::processBlockBypassed (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    processBlockInternal (buffer, true);
}

void GlueMaidAudioProcessor::processBlockInternal (juce::AudioBuffer<float>& buffer, bool forceDry)
{
    juce::ScopedNoDenormals noDenormals;

    const int numCh = juce::jmin (buffer.getNumChannels(), 2);
    const int n = buffer.getNumSamples();
    if (n <= 0 || numCh <= 0) return;

    // The audio thread never allocates: scratch was pre-sized to
    // the fixed 512-sample internal chunk in the constructor, and
    // every host block -- smaller or larger than the prepared
    // maximum -- is processed in chunks of at most that size
    // through non-owning buffer views. The chunk size is fixed,
    // not derived from the prepared block size, so host block size
    // cannot change the sound.
    constexpr int chunkSize = internalChunkSamples;
    for (int offset = 0; offset < n; offset += chunkSize)
    {
        const int chunk = juce::jmin (chunkSize, n - offset);
        juce::AudioBuffer<float> view (buffer.getArrayOfWritePointers(),
                                       buffer.getNumChannels(), offset, chunk);
        processChunk (view, numCh, chunk, forceDry);
    }
}

void GlueMaidAudioProcessor::processChunk (juce::AudioBuffer<float>& buffer, int numCh, int n, bool forceDry)
{
    if (numCh != lastNumCh)
    {
        // Mono/stereo switch without a re-prepare: the unused channel's
        // detector and clip state are stale, so restart them clean
        // instead of stepping from old audio when stereo returns.
        scHP[1].reset();
        clipPrev[1] = clipPrev[0];
        // The true-peak estimator ring holds per-channel ceiling
        // history; the returning channel's slots are stale audio
        // from before the switch, so clear both rings and the
        // recent-input gate instead of estimating from them.
        for (auto& row : clipRing) for (auto& v : row) v = 0.0;
        for (auto& v : clipRecent) v = 0.0;
        lastNumCh = numCh;
    }

    for (int ch = 0; ch < numCh; ++ch)
        dryCopy.copyFrom (ch, 0, buffer, ch, 0, n);

    // Bypass is warm: the full detector/gain/clip path still runs into the
    // scratch buffer and only the output copy is swapped for the untouched
    // dry signal, so envelope, crest, smoothers and clip state are already
    // settled when bypass is released instead of stepping from frozen
    // state. Output while bypassed is bit-identical to the input.
    const bool bypassed = forceDry || bypassParam->load() > 0.5f;

    updateTargets (n);

    mixSm.setTargetValue (clamp01 (mixParam->load() / 100.0f));
    // CRUSH blend ramps over ~120 ms (crushSm) so toggling never
    // clicks or steps; the target is the fixed recipe, or the
    // Smart-adapted bounded blend when Smart Glue is on.
    crushSm.setTargetValue (crushParam->load() > 0.5f ? crushBlendTarget : 0.0f);
    rangeSm.setTargetValue (std::isfinite (rangeParam->load()) ? juce::jlimit (0.0f, 70.0f, -rangeParam->load()) : 70.0f);
    feedbackSm.setTargetValue (feedbackParam->load() > 0.5f ? 1.0f : 0.0f);
    outSm.setTargetValue (dbToLin (outputParam->load()));
    const bool clipOn = clipParam->load() > 0.5f;

    for (int ch = 0; ch < numCh; ++ch)
        wetBuf.copyFrom (ch, 0, dryCopy, ch, 0, n);

    // Program-dependent dual release in the gain-reduction (dB)
    // domain (PAPER section 4.8). Previously there was one macro
    // release time constant on the detector envelope plus linear-
    // domain gain smoothing, so an isolated loud hit hung for the
    // full macro release exactly as sustained material did: the
    // adaptation was macro-level (crest/Smart Glue over hundreds
    // of milliseconds), not per-event. The precedents all adapt
    // per event: the Fairchild 670 auto positions are fast for
    // short peaks and slow for repeated or sustained level, the
    // Neve 33609 auto recovery and the SSL G Auto Release do the
    // same, and Ableton/Cytomic Glue runs two release times
    // simultaneously. Giannoulis, Massberg and Reiss also put the
    // gain smoothing in the log domain.
    //
    // GlueMaid now does it with a memory state. Let y be the
    // applied gain reduction in dB and m a memory of sustained
    // gain reduction, both updated per sample:
    //
    //   m rises toward 0.85*y with tauBuild = clamp(2.2*relMs,
    //     500, 1200) ms, and falls toward 0.85*y with
    //     tauSlow = clamp(1.25*relMs, 200, 750) ms, so m only
    //     charges under sustained or repeated gain reduction.
    //   charge q = clamp(m / 2 dB, 0, 1).
    //   The release time constant, for both the detector
    //     envelope and the dB gain smoother, interpolates
    //     geometrically (time constants are log quantities;
    //     interpolating the coefficient linearly measured far
    //     too fast at mid charge) between a fast branch
    //     tauFast = clamp(relMs/6, 25, 80) ms at q = 0 and the
    //     slow branch tauSlow at q = 1:
    //       tau(q) = tauFast * (tauSlow/tauFast)^q,
    //       cEnv = exp(-1/(tau(q)*fs)),
    //       cGain = exp(-4/(tau(q)*fs)),
    //     so the gain smoother runs four times faster than the
    //     envelope at every q, as before.
    //   Attack is unchanged: envelope tau = atkMs, gain
    //     smoother tau = atkMs/4, now in dB instead of linear.
    //
    // An isolated peak barely charges m, so q stays near 0 and
    // the release is the fast branch; sustained material charges
    // m, q approaches 1 and the same release becomes the slow
    // branch, which is the anti-pumping behaviour. The detector
    // envelope itself is the original one, so the static curve
    // and settled levels are unchanged: under sustained level q
    // is charged and the envelope release is slow, exactly the
    // condition the static curve was measured under. (A first
    // attempt instead sped the envelope release up permanently
    // and moved the release into two dB branches; that shifted
    // the settled envelope level, because a mean-absolute
    // envelope's equilibrium depends on its release, and the
    // static curve moved by over 1 dB. Measured, rejected, and
    // recorded in PAPER section 4.8.) All time constants scale
    // from the same crest/Smart-Glue-steered relMs as before, so
    // Smart Glue steering is intact and every rate is bounded.
    const float tauFastMs  = juce::jlimit (25.0f, 80.0f, relMs / 6.0f);
    const float tauSlowMs  = juce::jlimit (200.0f, 750.0f, 1.25f * relMs);
    const float tauBuildMs = juce::jlimit (500.0f, 1200.0f, 2.2f * relMs);
    const float atkC       = std::exp (-1.0f / (0.001f * atkMs * sr));
    const float gainAtkC   = std::exp (-4.0f / (0.001f * atkMs * sr));
    // Release-coefficient table over q in [0,1]: the geometric
    // tau(q) equation above, tabulated so the audio thread does a
    // lookup instead of two exp() calls per sample. 512 entries
    // keep the coefficient step inaudibly fine, and q itself moves
    // only at memory speed, so no zipper arises. The table depends
    // only on relMs (through tauFastMs/tauSlowMs) and sr, so it is
    // cached in the processor keyed by that exact pair and rebuilt
    // only when the key changes -- with the identical formula and
    // inputs, so every coefficient is bit-identical to rebuilding
    // it on every chunk.
    if (! envRelTableValid || relMs != envRelTableRelMs || sr != envRelTableSr)
    {
        const float logTauRatio = std::log (tauSlowMs / tauFastMs);
        const float invTauFastSamples = 1.0f / (0.001f * tauFastMs * sr);
        for (int i = 0; i < 512; ++i)
        {
            const float q = (float) i / 511.0f;
            envRelTable[(size_t) i] = std::exp (-invTauFastSamples
                                       * std::exp (-q * logTauRatio));
        }
        envRelTableRelMs = relMs;
        envRelTableSr = sr;
        envRelTableValid = true;
    }
    const float buildC     = std::exp (-1.0f / (0.001f * tauBuildMs * sr));
    const float memDecayC  = std::exp (-1.0f / (0.001f * tauSlowMs * sr));

    // CRUSH path recipe, derived from the main targets so it tracks
    // the Glue macro: threshold 14 dB lower, ratio three times
    // firmer (bounded 6:1..12:1), narrow 3 dB knee, fast 1.2 ms
    // attack and 90 ms release, +15 dB makeup. CRUSH
    // deliberately keeps its single fast release and does not get
    // the dual-release memory branch: it is a parallel density
    // path whose job is to fill between transients and clear
    // quickly, and a slow memory floor underneath would hold the
    // crushed body up through quiet passages, which is the
    // opposite of its measured role. The dual release belongs to
    // the main glue path, where pumping versus hang is decided.
    // It is a
    // genuine second compression path on the same detector signal,
    // blended underneath the main path -- not a gain boost.
    const float crushThreshDb = targetThreshDb - 14.0f;
    const float crushRatio = juce::jlimit (6.0f, 12.0f, targetRatio * 3.0f);
    const float crushKneeDb = 3.0f;
    const float crushMakeup = dbToLin (15.0f);
    const float cAtkC  = std::exp (-1.0f / (0.0012f * sr));
    const float cRelC  = std::exp (-1.0f / (0.090f * sr));
    const float cgAtkC = std::exp (-4.0f / (0.0012f * sr));
    const float cgRelC = std::exp (-4.0f / (0.090f * sr));

    // Crest analysis windows: 300 ms peak/RMS decay, 150 ms crest smoothing.
    const float crestDecay = std::exp(-1.0f / (0.300f * sr));
    const float crestCoeff = std::exp(-1.0f / (0.150f * sr));
    const float grAvgCoeff = std::exp(-1.0f / (0.500f * sr));

    float envLocal = env;
    float grSmoothLocal = grSmoothDb;
    float grMemoryLocal = grMemoryDb;
    float relChargeLocal = relCharge;
    float crushEnvLocal = crushEnv;
    float crushGLocal = crushGainSmooth;
    float grAcc = 0.0f;
    double inSq = 0.0;

    float* wet[2] = { wetBuf.getWritePointer(0), numCh > 1 ? wetBuf.getWritePointer(1) : nullptr };
    const float* dry[2] = { dryCopy.getReadPointer(0), numCh > 1 ? dryCopy.getReadPointer(1) : nullptr };
    // Per-sample Mix for the ceiling fade below (chunk is capped at
    // 512 samples in processBlock, so this never allocates).
    float mixVals[512];

    for (int i=0; i<n; ++i)
    {
        // A single NaN/Inf from an upstream plugin must not poison the
        // envelope, crest and gain state permanently (they would never
        // recover on their own). Non-finite samples are treated as
        // silence for processing; bypass still passes the original
        // samples untouched because it copies dryCopy, not these values.
        const float lRaw = dry[0][i];
        const float rRaw = numCh > 1 ? dry[1][i] : lRaw;
        const float l = std::isfinite (lRaw) ? juce::jlimit (-64.0f, 64.0f, lRaw) : 0.0f; // magnitude bound: huge finite input must not overflow crest state to NaN
        const float r = std::isfinite (rRaw) ? juce::jlimit (-64.0f, 64.0f, rRaw) : 0.0f;

        // Time-based crest analysis on the dry input.
        const float peak = juce::jmax (std::abs (l), std::abs (r));
        const float ms = numCh > 1 ? 0.5f * (l * l + r * r) : l * l;
        peakEnv = juce::jmax (peak, peakEnv * crestDecay);
        meanSqEnv = ms + crestDecay * (meanSqEnv - ms);
        const float crestNow = peakEnv / std::max (std::sqrt (meanSqEnv), 1.0e-6f);
        crestSmooth = crestNow + crestCoeff * (crestSmooth - crestNow);
        inSq += (double) ms;

        // Stereo-linked detector: mean absolute value after sidechain HP.
        const float dl = (float) scHP[0].processSample ((double) l);
        const float d = numCh > 1 ? 0.5f * (std::abs(dl) + std::abs((float) scHP[1].processSample ((double) r)))
                                  : std::abs(dl);

        // Release charge from the memory state as it stood at
        // the end of the previous sample: q = clamp(m/2 dB).
        relChargeLocal = clamp01 (grMemoryLocal / 2.0f);
        const float envRelC = envRelTable[(size_t) juce::jlimit (0, 511, (int) (relChargeLocal * 511.0f))];
        // Feedback topology (PAPER 4.10): with amount a in [0,1]
        // the main detector senses d scaled by the previous
        // sample's applied gain reduction, d_det = d *
        // 10^(-a*y_prev/20), i.e. the post-gain-reduction signal
        // (before makeup/mix/CRUSH/ceiling, which are presentation
        // gains, not the gain element the detector wraps). a=0 is
        // exactly the approved feedforward detector; a=1 is full
        // feedback. One-sample loop delay, loop slope
        // (1-1/R) <= 5/6 < 1, envelope/gain smoothers are convex
        // combinations, Range still caps y after smoothing, so
        // the loop is bounded and cannot run away (measured at
        // extremes in PAPER 4.10). CRUSH keeps sensing raw d:
        // parallel density stays feedforward-predictable, as with
        // Range and dual release.
        feedbackAmt = feedbackSm.getNextValue();
        const float dDet = (feedbackAmt > 0.0f)
            ? d * dbToLin (-feedbackAmt * grSmoothLocal) : d;
        const float coeff = (dDet > envLocal) ? atkC : envRelC;
        envLocal = dDet + coeff * (envLocal - dDet);

        // Soft-knee static curve (Giannoulis, Massberg & Reiss 2012, eq. 4):
        // knee width distributed equally either side of threshold.
        const float overDb = linToDb(envLocal) - targetThreshDb;
        float grDb = 0.0f;
        if (overDb >= targetKneeDb * 0.5f)
        {
            grDb = overDb * (1.0f - 1.0f / targetRatio);
        }
        else if (overDb > -targetKneeDb * 0.5f)
        {
            const float y = overDb + targetKneeDb * 0.5f;
            const float softOver = (y * y) / (2.0f * targetKneeDb);
            grDb = softOver * (1.0f - 1.0f / targetRatio);
        }
        // Range cap (PAPER section 4.9): the ceiling on main-path
        // gain-reduction swing. The static-curve target is capped
        // first, then the applied (smoothed) gain reduction is
        // capped by the same ramped value, so at any settled
        // Range setting the applied gain reduction can never
        // exceed the cap -- not on attack overshoot, not on the
        // dual-release slow branch. The cap magnitude itself
        // ramps over 20 ms (rangeSm), so automating Range pulls
        // the ceiling down smoothly instead of stepping the gain.
        // Everything downstream reads the capped quantity:
        // dual-release memory charges from capped gain reduction,
        // averaged gain reduction (makeup, Smart Glue density)
        // and the meters/pattern analyzer all see what is heard.
        // CRUSH is deliberately not capped: Range bounds the main
        // glue swing, while CRUSH is a parallel density path
        // underneath whose deeper, faster gain reduction is its
        // measured role; capping it by the main ceiling would
        // defeat the one-button density the user switched on.
        const float rangeCapDb = rangeSm.getNextValue();
        grDb = juce::jmin (grDb, rangeCapDb);
        // Gain smoothing in the dB (log) domain, attack
        // unchanged at atkMs/4, release on the same fast/slow
        // interpolation as the envelope, four times faster.
        // Both states are continuous, so preset, toggle and
        // state-recall changes cannot click: nothing steps.
        // Gain release coefficient is envRelC^4 (tau/4), by
        // multiplication rather than another exp().
        const float envRelC2 = envRelC * envRelC;
        const float gainRelC = envRelC2 * envRelC2;
        const float gainCoeff = (grDb > grSmoothLocal) ? gainAtkC : gainRelC;
        grSmoothLocal = grDb + gainCoeff * (grSmoothLocal - grDb);
        grSmoothLocal = juce::jmin (grSmoothLocal, rangeCapDb);
        const float gLocal = dbToLin (-grSmoothLocal);

        // Memory: charges only under sustained or repeated gain
        // reduction (slow build), discharges on the slow branch.
        const float memTarget = 0.85f * grSmoothLocal;
        const float memCoeff = (memTarget > grMemoryLocal) ? buildC : memDecayC;
        grMemoryLocal = memTarget + memCoeff * (grMemoryLocal - memTarget);

        // Meters, averaged GR (makeup and Smart Glue density) and
        // the pattern analyzer now read the applied gain
        // reduction, the quantity actually heard, rather than the
        // pre-smoothing static-curve target.
        grAcc += grSmoothLocal;
        grAvgDb = grSmoothLocal + grAvgCoeff * (grAvgDb - grSmoothLocal);

        // CRUSH envelope and static curve on the same detector
        // signal d, so both paths react to the identical waveform
        // at the identical sample: phase-coherent, zero latency.
        const float cCoeff = (d > crushEnvLocal) ? cAtkC : cRelC;
        crushEnvLocal = d + cCoeff * (crushEnvLocal - d);
        const float cOverDb = linToDb (crushEnvLocal) - crushThreshDb;
        float crushGrDb = 0.0f;
        if (cOverDb >= crushKneeDb * 0.5f)
        {
            crushGrDb = cOverDb * (1.0f - 1.0f / crushRatio);
        }
        else if (cOverDb > -crushKneeDb * 0.5f)
        {
            const float y = cOverDb + crushKneeDb * 0.5f;
            crushGrDb = (y * y) / (2.0f * crushKneeDb)
                        * (1.0f - 1.0f / crushRatio);
        }
        const float cg = dbToLin (-crushGrDb);
        const float cgCoeff = (cg < crushGLocal) ? cgAtkC : cgRelC;
        crushGLocal = cg + cgCoeff * (crushGLocal - cg);

        // Per-sample smoothed makeup, parallel mix and output gain.
        const float makeup = makeupSm.getNextValue();
        const float mix = mixSm.getNextValue();
        mixVals[i] = mix;
        const float out = outSm.getNextValue();
        const float wetGain = gLocal * makeup * mix * out;
        const float dryGain = (1.0f - mix) * out;
        // Parallel crush underneath the main glued path: the main
        // path keeps its transients, the crushed path fills the
        // body between them. Scaled by Mix like the rest of the
        // wet signal, ramped by crushSm, and still summed before
        // the existing ceiling, so ceiling behaviour is unchanged.
        const float crushAmt = crushSm.getNextValue();
        const float crushGain = crushAmt * crushGLocal * crushMakeup * mix * out;

        wet[0][i] = l * (wetGain + dryGain + crushGain);
        if (numCh > 1)
            wet[1][i] = r * (wetGain + dryGain + crushGain);
    }

    env = envLocal;
    grSmoothDb = grSmoothLocal;
    grMemoryDb = grMemoryLocal;
    relCharge = relChargeLocal;
    crushEnv = crushEnvLocal;
    crushGainSmooth = crushGLocal;

    const float grDbBlock = grAcc / (float) n;
    const float inRmsBlock = std::sqrt ((float) (inSq / (double) n));

    // Zero-latency soft-clip ceiling: first-order ADAA at host rate.
    // Clean-sound audit 2026-12-21 proved the previous always-on
    // tanh(x) ceiling was unintended dirt at normal operating
    // levels: 1 kHz at -6 dBFS through Mix Bus Glue defaults
    // measured THD -46.0 dB with Clip on versus THD -125.1 dB /
    // THD+N -98.5 dB with Clip off, because tanh saturates
    // audibly (third harmonic ~A^2/12) long before any ceiling
    // action is needed. A ceiling must be transparent below its
    // threshold and only bend peaks that approach 0 dBFS, so the
    // waveshaper is now piecewise: identity for |x| <= 0.75
    // (-2.5 dBFS), and above that a C1-continuous soft knee
    //   y = sign(x) * (0.75 + 0.25 * tanh((|x| - 0.75) / 0.25))
    // whose slope is 1 at the join and whose asymptote is the
    // 0 dBFS ceiling. Its antiderivative is analytic
    // (x^2/2 below the join; a*x + (1-a)^2*log(cosh((x-a)/(1-a)))
    // above it, a = 0.75, offset for continuity), so the same
    // first-order ADAA antialiasing (Parker, Zavalishin & Le Bivic,
    // DAFx-16) applies with no oversampling filter and therefore
    // no latency. Unity small-signal gain, 0 dBFS ceiling.
    //
    // Plain ADAA1 is the average of the waveshaper over the sample
    // interval, i.e. an estimate at the interval midpoint; for
    // small signals that degenerates to (x + xPrev) / 2, a
    // two-point moving average that dulls the top octave. The
    // compensation term below extrapolates the midpoint estimate
    // to the current sample by adding half the waveshaper
    // difference, which is exact in the identity region (response
    // flat to 20 kHz) and is faded out between |x| = 0.75 and
    // 1.25, so deep saturation keeps pure ADAA and its aliasing
    // benefit where that benefit actually matters.
    if (clipOn)
    {
        // Double precision throughout the ceiling: in float, the
        // ADAA quotient (F(x)-F(prev))/(x-prev) cancels badly at
        // low frequencies where dx is tiny -- measured THD+N
        // -86.2 dB on a 50 Hz tone in the identity region versus
        // -147.7 dB with Clip off. In double the quotient is exact
        // to float output precision and the identity region is
        // bit-transparent in practice.
        constexpr double a = 0.75;        // identity below -2.5 dBFS
        constexpr double kneeW = 1.0 - a; // soft-knee width to ceiling
        auto logCosh = [] (double x)
        {
            const double ax = std::abs (x);
            // log(cosh(x)) = |x| + log1p(exp(-2|x|)) - log(2), overflow-safe.
            return ax + std::log1p (std::exp (-2.0 * ax)) - 0.6931471805599453;
        };
        auto shape = [] (double x)
        {
            const double ax = std::abs (x);
            if (ax <= a) return x;
            const double y = a + kneeW * std::tanh ((ax - a) / kneeW);
            return x < 0.0 ? -y : y;
        };
        auto antiderivative = [&] (double x)
        {
            const double ax = std::abs (x);
            if (ax <= a) return 0.5 * x * x;
            // Continuous at |x| = a: a^2/2 + a*(ax-a)
            //   + kneeW^2 * log(cosh((ax-a)/kneeW)).
            return 0.5 * a * a + a * (ax - a)
                 + kneeW * kneeW * logCosh ((ax - a) / kneeW);
        };

        // Envelope-faded compensation (2026-12-21 zero-latency
        // ceiling work, PAPER 4.11): fading the extrapolation term
        // by instantaneous magnitude modulated the fade inside
        // every cycle in the knee region and re-injected the
        // aliasing ADAA removed (measured worst alias -14.1 dBFS
        // at 9970 Hz amp 1.26, vs -41.9 pure ADAA). The fade is
        // now driven by a peak-hold envelope (instant attack,
        // 10 ms release, stereo-linked), constant across a cycle:
        // measured -42.3 dBFS at amp 1.26, -44.4 at 0.90, bit-
        // exact below the knee, no latency. Mechanism from the
        // dual-release/Range design: a held state, not an
        // instantaneous one, steers the transition.
        //
        // Causal true-peak gain: a 12-tap Kaiser windowed-sinc
        // estimator over past ceiling output only (detector-side,
        // audio path never oversampled or delayed) estimates the
        // inter-sample peak straddling the current sample; gain
        // (instant attack, 20 ms release, stereo-linked, gated
        // on recent input above the knee so below-knee audio is
        // bit-exact) caps the estimate at -0.55 dBTP. The ceiling
        // was -0.3 dBTP until 2026-12-22: that left the first
        // isolated peak at +0.15 dBTP (causal gain cannot pre-empt
        // it) and steady-state driven true peak above the nominal
        // ceiling (estimator accuracy about +/-0.5 dB by
        // frequency). The fix is a true-peak safety margin, so
        // the estimator ceiling now sits 0.25 dB lower;
        // the gain engages earlier in the first cycle and the
        // driven steady state sits the same margin lower, at a
        // measured driven-level cost recorded in PAPER 4.11.
        // Below-knee audio is untouched: the gate is unchanged.
        //
        // Drive cap before the waveshaper (2026-12-22, PAPER
        // 4.11): at hard drive the shaper output is nearly a
        // square wave, whose third harmonic folds back as the
        // -25.6 dBFS alias floor; knee smoothness cannot fix a
        // square wave (C3 knee <= 0.4 dB, ADAA2 -23.9 dBFS,
        // both measured). Excess drive above amplitude 1.26
        // buys no loudness, because the true-peak gain stage
        // already ducks it back after the shaper. Moving that
        // gain before the shaper changes the waveform itself:
        // the same peak-hold envelope that steers the
        // compensation fade applies g = min(1, 1.26/clipEnv),
        // where clipEnv is that stereo-linked peak-hold envelope
        // (instant attack, 10 ms release) of the pre-ceiling
        // magnitude -- not the instantaneous sample. Because the
        // envelope is never below the current magnitude, the
        // scaled sample the shaper sees is at most 1.26 (and
        // below it while the envelope still holds an earlier
        // peak), so the shaper never squares off. The cap sits
        // exactly at the measured
        // moderate-drive point, so at or below 1.26 the gain
        // is exactly 1 and the approved sound, every preset
        // and below-knee bit-exactness are untouched; the
        // true-peak stage stays in place afterwards. The
        // envelope reads current and past samples only
        // (instant attack), so latency remains 0. The honest
        // cost is character: hard drive becomes
        // limiter-then-clip instead of pure clip, trading
        // square-wave density for the moderate-drive alias
        // floor, measured in PAPER 4.11.
        static constexpr double tpCoeff[9][12] = {
            {0, 0, 0, 0, 0, -0.0007761559119586071, 0.0058526446914987894, -0.022564801946561006, 0.064632093628404982, -0.16737846767075673, 0.62026811142026717, 0.62026811142026717},
            {0, 0, 0, 0, 0, -0.00050187956550960095, 0.0044153505857587455, -0.017977734205871048, 0.052861991098368047, -0.13688003779178368, 0.45176444858268189, 0.77282662399267021},
            {0, 0, 0, 0, 0, -0.00025623512770960342, 0.0027309257932536376, -0.011807750685345243, 0.035742488636184719, -0.092948903661749432, 0.28300603233301963, 0.89448564548674581},
            {0, 0, 0, 0, 0, -8.6164826510573927e-05, 0.0011804107750981075, -0.0054547126576618664, 0.017047193067445086, -0.044694986560354547, 0.12851596543096563, 0.97291422162620511},
            {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
            {0, 0, 0, 0, 0, 0, -0.0007216989290463944, 0.003903815936235319, -0.013125796087380381, 0.035337175936579736, -0.09483010429323703, 0.97291422162620511},
            {0, 0, 0, 0, 0, 0, -0.0010158527355043289, 0.0060410918580391538, -0.021175932881344121, 0.058034871837061922, -0.15282168497088761, 0.89448564548674581},
            {0, 0, 0, 0, 0, 0, -0.00098902116477361367, 0.0065603519907480451, -0.024066101899287658, 0.067333732398735011, -0.17529650742524008, 0.77282662399267021},
            {0, 0, 0, 0, 0, 0, -0.0007761559119586071, 0.0058526446914987894, -0.022564801946561006, 0.064632093628404982, -0.16737846767075673, 0.62026811142026717}};
        const double envRel = std::exp (-1.0 / (0.010 * (double) sr));
        const double tpRel = 1.0 - std::exp (-1.0 / (0.020 * (double) sr));
        constexpr double tpCeil = 0.9386420366721352; // -0.55 dBTP estimator ceiling (safety margin, PAPER 4.11)
        double prev[2], prevF[2], prevShape[2];
        for (int ch = 0; ch < 2; ++ch)
        {
            prev[ch] = clipPrev[ch];
            prevF[ch] = antiderivative (prev[ch]);
            prevShape[ch] = shape (prev[ch]);
        }
        for (int i = 0; i < n; ++i)
        {
            double x[2] = { 0.0, 0.0 }, out[2] = { 0.0, 0.0 };
            double mag = 0.0;
            for (int ch = 0; ch < numCh; ++ch)
            {
                x[ch] = wetBuf.getReadPointer (ch)[i];
                mag = juce::jmax (mag, std::abs (x[ch]));
            }
            clipEnv = juce::jmax (mag, clipEnv * envRel);
            double w = juce::jlimit (0.0, 1.0, (clipEnv - a) / 0.5);
            w = w * w * (3.0 - 2.0 * w);
            // Pre-shaper drive cap (see above): stereo-linked,
            // driven by the peak-hold envelope clipEnv (which
            // includes the current sample), exactly 1 while that
            // envelope is at or below the cap, so only excess
            // drive that the true-peak stage would have ducked
            // afterwards is scaled, before it can square off.
            // prev[] therefore tracks the scaled input, which
            // is the signal the ADAA interval actually spans.
            constexpr double driveCap = 1.26;
            const double preGain = (clipEnv > driveCap)
                                       ? driveCap / clipEnv : 1.0;
            for (int ch = 0; ch < numCh; ++ch)
            {
                const double xs = x[ch] * preGain;
                const double f = antiderivative (xs);
                const double dx = xs - prev[ch];
                const double shapeX = shape (xs);
                double o = (std::abs (dx) > 1.0e-9)
                                ? (f - prevF[ch]) / dx
                                : shape (0.5 * (xs + prev[ch]));
                o += (1.0 - w) * 0.5 * (shapeX - prevShape[ch]);
                out[ch] = juce::jlimit (-0.999, 0.999, o);
                prev[ch] = xs; prevF[ch] = f; prevShape[ch] = shapeX;
            }
            // True-peak estimate from past ceiling output + current.
            double est = 0.0;
            for (int ch = 0; ch < numCh; ++ch)
            {
                double hist[12];
                // clipRingPos is the slot the current sample will
                // overwrite, i.e. it holds y[n-12]; the estimator
                // history is y[n-11..n-1] plus the current sample.
                // Reading from clipRingPos itself (audit 2026-12-21)
                // dropped y[n-1] and gapped the waveform, so the
                // estimator under-read driven 9970 Hz by ~1 dB and
                // steady-state true peak measured +0.99 dBTP
                // instead of the prototype's -0.07 dBTP.
                for (int k = 0; k < 11; ++k)
                    hist[k] = clipRing[ch][(clipRingPos + 1 + k) % 12];
                hist[11] = out[ch];
                est = juce::jmax (est, std::abs (out[ch]));
                for (int pt = 0; pt < 9; ++pt)
                {
                    double acc = 0.0;
                    for (int k = 0; k < 12; ++k) acc += tpCoeff[pt][k] * hist[k];
                    est = juce::jmax (est, std::abs (acc));
                }
                clipRing[ch][clipRingPos] = out[ch];
            }
            clipRingPos = (clipRingPos + 1) % 12;
            double recent = mag;
            for (int k = 7; k > 0; --k) { clipRecent[k] = clipRecent[k - 1]; recent = juce::jmax (recent, clipRecent[k]); }
            clipRecent[0] = mag;
            const double target = (recent > a && est > tpCeil)
                                      ? tpCeil / est : 1.0;
            clipTpGain = (target < clipTpGain)
                             ? target
                             : clipTpGain + (target - clipTpGain) * tpRel;
            // Mix 0 is genuinely dry (PAPER 4.5): the ceiling fades out over the bottom
            // 5% of Mix with a smoothstep, so at Mix 0 the output
            // is the untouched dry signal (times the Output trim,
            // which is a presentation gain, not processing) even
            // with Clip on and the dry signal driven past the
            // knee -- before this fix Clip still bent a hot dry
            // signal at Mix 0. At Mix 5% and above the ceiling
            // output is written exactly as before (the branch, not
            // a blend by 1.0, so it is bit-identical), and at
            // Mix 0 the pre-ceiling sample is written back
            // bit-identically. The ceiling state above keeps
            // tracking the signal while faded out, like the warm
            // host bypass, so raising Mix again steps from settled
            // state through the same 5% fade instead of clicking.
            const float mixNow = mixVals[i];
            for (int ch = 0; ch < numCh; ++ch)
            {
                const double ceilingOut = out[ch] * clipTpGain;
                if (mixNow >= 0.05f)
                {
                    wetBuf.getWritePointer (ch)[i] = (float) ceilingOut;
                }
                else if (mixNow <= 0.0f)
                {
                    wetBuf.getWritePointer (ch)[i] = (float) x[ch];
                }
                else
                {
                    const double t = (double) mixNow / 0.05;
                    const double amt = t * t * (3.0 - 2.0 * t);
                    wetBuf.getWritePointer (ch)[i] =
                        (float) (x[ch] + amt * (ceilingOut - x[ch]));
                }
            }
        }
        for (int ch = 0; ch < numCh; ++ch)
            clipPrev[ch] = (float) prev[ch];
    }
    else
    {
        // Keep ADAA state tracking the signal so re-enabling Clip does
        // not produce a one-sample step from stale state. The
        // tracked sample is clamped to the 1.26 drive cap,
        // because clipPrev lives in the pre-gain-scaled domain
        // the ADAA interval spans (PAPER 4.11).
        for (int ch = 0; ch < numCh; ++ch)
            clipPrev[ch] = juce::jlimit (-1.26f, 1.26f,
                                         wetBuf.getReadPointer (ch)[n - 1]);
        clipEnv = 0.0; clipTpGain = 1.0;
        // Estimator history must not survive a Clip-off period:
        // stale ring samples would be read as if they preceded
        // the first re-enabled sample. Cleared, re-enabling
        // behaves like the measured isolated-burst start.
        for (auto& row : clipRing) for (auto& v : row) v = 0.0;
        for (auto& v : clipRecent) v = 0.0;
    }

    // Bypass copies the untouched dry signal; the wet path above ran only
    // to keep state warm (see the bypass note at the top of processChunk).
    for (int ch = 0; ch < numCh; ++ch)
        buffer.copyFrom (ch, 0, bypassed ? dryCopy : wetBuf, ch, 0, n);

    double outSq = 0.0;
    for (int ch = 0; ch < numCh; ++ch)
    {
        const float* y = buffer.getReadPointer(ch);
        for (int i = 0; i < n; ++i)
        {
            const float v = std::isfinite (y[i]) ? y[i] : 0.0f;
            outSq += (double) v * (double) v;
        }
    }

    // Spectrum equalizer feed: mono mixdown of the real output into
    // the lock-free SPSC ring for the editor's FFT. Display only --
    // a full ring drops samples, the audio path is never delayed,
    // and the push is skipped while no editor is open.
    if (spectrumDisplayWanted.load (std::memory_order_relaxed))
    {
        const float* l = buffer.getReadPointer (0);
        const float* r = numCh > 1 ? buffer.getReadPointer (1) : l;
        for (int i = 0; i < n; ++i)
        {
            const float lv = std::isfinite (l[i]) ? l[i] : 0.0f;
            const float rv = std::isfinite (r[i]) ? r[i] : 0.0f;
            spectrumQueue.push (0.5f * (lv + rv));
        }
    }
    publishMeters (bypassed ? 0.0f : grDbBlock, inRmsBlock,
                   std::sqrt ((float) (outSq / (double) (n * numCh))),
                   crestSmooth, n);
}

void GlueMaidAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("currentProgram", currentProgram, nullptr);
    state.setProperty ("editorDot", getEditorDot(), nullptr);
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void GlueMaidAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (data == nullptr || sizeInBytes <= 0)
        return;

    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml && xml->hasTagName(apvts.state.getType()))
    {
        auto tree = juce::ValueTree::fromXml(*xml);
        currentProgram = juce::jlimit (0, getNumPrograms() - 1,
                                       (int) tree.getProperty ("currentProgram", 0));
        setEditorDot ((int) tree.getProperty ("editorDot", 0));
        apvts.replaceState(tree);
        // replaceState does not reliably fire parameter listeners, so the
        // sidechain coefficients must be refreshed explicitly; mix/output
        // smoothers pick the restored values up as targets next block and
        // ramp to them instead of stepping.
        dirty.store(true, std::memory_order_release);
    }
}

// Standard JUCE factory (required by juce_add_plugin).
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new GlueMaidAudioProcessor();
}
