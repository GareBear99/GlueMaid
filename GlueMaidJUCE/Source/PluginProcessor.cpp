#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
const std::vector<GlueMaidAudioProcessor::Preset>& GlueMaidAudioProcessor::getPresets()
{
    //        name               glue  punch  soft   scHp   mix    out    clip
    static const std::vector<Preset> presets = {
        { "Init",               40.0f, true,  false,  90.0f, 100.0f, 0.0f, true  },
        { "Gentle Cohesion",    25.0f, false, true,   70.0f, 100.0f, 0.0f, true  },
        { "Mix Bus Glue",       45.0f, true,  false, 100.0f, 100.0f, 0.0f, true  },
        { "Drum Bus Tight",     60.0f, true,  false, 120.0f,  85.0f, 0.0f, true  },
        { "Dark / Heavy Bus",   55.0f, true,  false, 110.0f,  90.0f, 0.0f, true  },
        { "Parallel Smash",     85.0f, true,  false,  90.0f,  35.0f, 0.0f, true  },
        { "Soft Vintage",       50.0f, false, true,   60.0f, 100.0f, 0.0f, false },
    };
    return presets;
}

//==============================================================================
GlueMaidAudioProcessor::GlueMaidAudioProcessor()
: AudioProcessor (BusesProperties().withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                                 .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
  apvts(*this, nullptr, "PARAMS", createParams())
{
    for (auto* id : { IDs::glue, IDs::punch, IDs::soft, IDs::scHp, IDs::mix, IDs::output, IDs::clip })
        apvts.addParameterListener(id, this);
}

GlueMaidAudioProcessor::~GlueMaidAudioProcessor()
{
    for (auto* id : { IDs::glue, IDs::punch, IDs::soft, IDs::scHp, IDs::mix, IDs::output, IDs::clip })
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

    // Parameter IDs and defaults are unchanged from the original release so
    // existing sessions and automation restore identically. Units/labels are
    // new; "bypass" is the standard host bypass parameter.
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
    layout.add(std::make_unique<B>(juce::ParameterID{IDs::bypass, 1}, "Bypass", false));

    return layout;
}

void GlueMaidAudioProcessor::parameterChanged (const juce::String&, float)
{
    dirty.store(true, std::memory_order_release);
}

void GlueMaidAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = (float) sampleRate;
    maxBlock = std::max(64, samplesPerBlock);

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
    // Zero latency by design: no oversampling, no lookahead, no linear
    // phase filtering anywhere in the signal path.
    setLatencySamples (0);

    dryCopy.setSize(2, maxBlock, false, false, true);
    wetBuf.setSize(2, maxBlock, false, false, true);

    // Initialise smoothers AT the current parameter values. The original code
    // reset() them (current = target = 0) and never advanced them, which made
    // first playback silent/frozen; see docs/PAPER.md §6.
    mixSm.reset(sr, 0.02);
    outSm.reset(sr, 0.02);
    makeupSm.reset(sr, 0.05);
    mixSm.setCurrentAndTargetValue (clamp01 (apvts.getRawParameterValue(IDs::mix)->load() / 100.0f));
    outSm.setCurrentAndTargetValue (dbToLin (apvts.getRawParameterValue(IDs::output)->load()));
    makeupSm.setCurrentAndTargetValue (1.0f);

    env = 0.0f;
    gainSmooth = 1.0f;
    grAvgDb = 0.0f;
    peakEnv = 0.0f;
    meanSqEnv = 0.0f;
    crestSmooth = 2.0f;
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
    const float glue01 = clamp01(apvts.getRawParameterValue(IDs::glue)->load() / 100.0f);
    const bool punch   = apvts.getRawParameterValue(IDs::punch)->load() > 0.5f;
    const bool soft    = apvts.getRawParameterValue(IDs::soft)->load() > 0.5f;

    // Transientness proxy from crest factor (peak/RMS, linear).
    const float t = clamp01(juce::jmap(crestSmooth, 1.2f, 8.0f, 0.0f, 1.0f));
    const float sustain = 1.0f - t;

    const float thresh = -8.0f - 22.0f * glue01 - 4.0f * sustain;
    float ratio = 1.4f + 2.6f * glue01;
    if (soft) ratio *= 0.75f;
    ratio = juce::jlimit(1.2f, 6.0f, ratio);
    const float knee = soft ? (10.0f + 6.0f * glue01) : (4.0f + 4.0f * glue01);

    const float atkBase = soft ? 16.0f : 10.0f;
    const float relBase = soft ? 220.0f : 140.0f;
    const float atk = juce::jlimit(2.0f, 80.0f,
        atkBase + 22.0f * sustain + (punch ? (14.0f + 10.0f * t) : (4.0f * sustain)));
    const float rel = juce::jlimit(40.0f, 900.0f,
        relBase + 260.0f * sustain + 60.0f * glue01);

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
    const float makeupDb = juce::jlimit(0.0f, 6.0f, 0.6f * glue01 * 6.0f + 0.25f * grAvgDb);
    makeupSm.setTargetValue (dbToLin (makeupDb));

    if (dirty.exchange(false, std::memory_order_acq_rel))
    {
        float scHpHz = apvts.getRawParameterValue(IDs::scHp)->load();
        // Punch bias: protect low-end by raising detector HP a bit.
        if (punch) scHpHz = juce::jlimit(20.0f, 250.0f, scHpHz + 30.0f);

        // ArrayCoefficients returns a plain std::array: no allocation on
        // the audio thread, unlike Coefficients::makeHighPass which
        // heap-allocates a ref-counted object.
        const auto c = juce::dsp::IIR::ArrayCoefficients<float>::makeHighPass(sr, scHpHz, 0.707f);
        for (int ch=0; ch<2; ++ch)
            *scHP[ch].coefficients = c;
    }
}

void GlueMaidAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numCh = juce::jmin (buffer.getNumChannels(), 2);
    const int n = buffer.getNumSamples();
    if (n <= 0 || numCh <= 0) return;

    // Hosts normally honour the prepared maximum; grow once if one does not,
    // rather than copying with reallocation flags into undersized buffers.
    if (n > dryCopy.getNumSamples())
    {
        dryCopy.setSize(2, n, false, false, true);
        wetBuf.setSize(2, n, false, false, true);
    }

    for (int ch = 0; ch < numCh; ++ch)
        dryCopy.copyFrom (ch, 0, buffer, ch, 0, n);

    if (apvts.getRawParameterValue(IDs::bypass)->load() > 0.5f)
    {
        // True bypass: audio passes untouched (host latency compensation
        // still applies). Meters keep reading the input.
        double sumSq = 0.0;
        for (int ch = 0; ch < numCh; ++ch)
        {
            const float* x = buffer.getReadPointer(ch);
            for (int i = 0; i < n; ++i) sumSq += (double) x[i] * (double) x[i];
        }
        const float rms = std::sqrt ((float) (sumSq / (double) (n * numCh)));
        publishMeters (0.0f, rms, rms, crestSmooth);
        return;
    }

    updateTargets (n);

    mixSm.setTargetValue (clamp01 (apvts.getRawParameterValue(IDs::mix)->load() / 100.0f));
    outSm.setTargetValue (dbToLin (apvts.getRawParameterValue(IDs::output)->load()));
    const bool clipOn = apvts.getRawParameterValue(IDs::clip)->load() > 0.5f;

    for (int ch = 0; ch < numCh; ++ch)
        wetBuf.copyFrom (ch, 0, dryCopy, ch, 0, n);

    // Detector envelope uses the nominal attack/release; the gain smoothing
    // runs four times faster so the cascaded response stays close to the
    // nominal times instead of roughly doubling them (measured, PAPER §5).
    const float atkC  = std::exp(-1.0f / (0.001f * atkMs * sr));
    const float relC  = std::exp(-1.0f / (0.001f * relMs * sr));
    const float gAtkC = std::exp(-4.0f / (0.001f * atkMs * sr));
    const float gRelC = std::exp(-4.0f / (0.001f * relMs * sr));

    // Crest analysis windows: 300 ms peak/RMS decay, 150 ms crest smoothing.
    const float crestDecay = std::exp(-1.0f / (0.300f * sr));
    const float crestCoeff = std::exp(-1.0f / (0.150f * sr));
    const float grAvgCoeff = std::exp(-1.0f / (0.500f * sr));

    float envLocal = env;
    float gLocal = gainSmooth;
    float grAcc = 0.0f;
    double inSq = 0.0;

    float* wet[2] = { wetBuf.getWritePointer(0), numCh > 1 ? wetBuf.getWritePointer(1) : nullptr };
    const float* dry[2] = { dryCopy.getReadPointer(0), numCh > 1 ? dryCopy.getReadPointer(1) : nullptr };

    for (int i=0; i<n; ++i)
    {
        const float l = dry[0][i];
        const float r = numCh > 1 ? dry[1][i] : l;

        // Time-based crest analysis on the dry input.
        const float peak = juce::jmax (std::abs (l), std::abs (r));
        const float ms = numCh > 1 ? 0.5f * (l * l + r * r) : l * l;
        peakEnv = juce::jmax (peak, peakEnv * crestDecay);
        meanSqEnv = ms + crestDecay * (meanSqEnv - ms);
        const float crestNow = peakEnv / std::max (std::sqrt (meanSqEnv), 1.0e-6f);
        crestSmooth = crestNow + crestCoeff * (crestSmooth - crestNow);
        inSq += (double) ms;

        // Stereo-linked detector: mean absolute value after sidechain HP.
        const float dl = scHP[0].processSample(l);
        const float d = numCh > 1 ? 0.5f * (std::abs(dl) + std::abs(scHP[1].processSample(r)))
                                  : std::abs(dl);

        const float coeff = (d > envLocal) ? atkC : relC;
        envLocal = d + coeff * (envLocal - d);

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
        grAcc += grDb;
        grAvgDb = grDb + grAvgCoeff * (grAvgDb - grDb);

        const float g = dbToLin(-grDb);
        const float gcoeff = (g < gLocal) ? gAtkC : gRelC;
        gLocal = g + gcoeff * (gLocal - g);

        // Per-sample smoothed makeup, parallel mix and output gain.
        const float makeup = makeupSm.getNextValue();
        const float mix = mixSm.getNextValue();
        const float out = outSm.getNextValue();
        const float wetGain = gLocal * makeup * mix * out;
        const float dryGain = (1.0f - mix) * out;

        wet[0][i] = l * wetGain + l * dryGain;
        if (numCh > 1)
            wet[1][i] = r * wetGain + r * dryGain;
    }

    env = envLocal;
    gainSmooth = gLocal;

    const float grDbBlock = grAcc / (float) n;
    const float inRmsBlock = std::sqrt ((float) (inSq / (double) n));

    // Zero-latency soft-clip ceiling: first-order ADAA tanh at host rate.
    // y = tanh(x) has antiderivative F(x) = log(cosh(x)); ADAA evaluates
    // (F(x) - F(xPrev)) / (x - xPrev), which antialiases the harmonics
    // with no oversampling filter and therefore no latency. Unity
    // small-signal gain, 0 dBFS ceiling. (The original tanh(1.35x)/
    // tanh(1.35) added ~+3.8 dB of always-on lift; PAPER §5. The 4x
    // oversampled version that replaced it reported filter latency;
    // Gary's ruling is no latency, so ADAA replaces oversampling.)
    if (clipOn)
    {
        auto logCosh = [] (float x)
        {
            const float ax = std::abs (x);
            // log(cosh(x)) = |x| + log1p(exp(-2|x|)) - log(2), overflow-safe.
            return ax + std::log1p (std::exp (-2.0f * ax)) - 0.6931471805599453f;
        };

        for (int ch = 0; ch < numCh; ++ch)
        {
            float* y = wetBuf.getWritePointer (ch);
            float prev = clipPrev[ch];
            float prevF = logCosh (prev);
            for (int i = 0; i < n; ++i)
            {
                const float x = y[i];
                const float f = logCosh (x);
                const float dx = x - prev;
                float out = (std::abs (dx) > 1.0e-5f)
                                ? (f - prevF) / dx
                                : std::tanh (0.5f * (x + prev));
                // ADAA can overshoot the tanh asymptote by a hair on
                // hard steps; the clamp keeps the ceiling honest.
                y[i] = juce::jlimit (-0.999f, 0.999f, out);
                prev = x;
                prevF = f;
            }
            clipPrev[ch] = prev;
        }
    }
    else
    {
        // Keep ADAA state tracking the signal so re-enabling Clip does
        // not produce a one-sample step from stale state.
        for (int ch = 0; ch < numCh; ++ch)
            clipPrev[ch] = wetBuf.getReadPointer (ch)[n - 1];
    }

    for (int ch = 0; ch < numCh; ++ch)
        buffer.copyFrom (ch, 0, wetBuf, ch, 0, n);

    double outSq = 0.0;
    for (int ch = 0; ch < numCh; ++ch)
    {
        const float* y = buffer.getReadPointer(ch);
        for (int i = 0; i < n; ++i)
            outSq += (double) y[i] * (double) y[i];
    }
    publishMeters (grDbBlock, inRmsBlock,
                   std::sqrt ((float) (outSq / (double) (n * numCh))),
                   crestSmooth);
}

void GlueMaidAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("currentProgram", currentProgram, nullptr);
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void GlueMaidAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml && xml->hasTagName(apvts.state.getType()))
    {
        auto tree = juce::ValueTree::fromXml(*xml);
        currentProgram = juce::jlimit (0, getNumPrograms() - 1,
                                       (int) tree.getProperty ("currentProgram", 0));
        apvts.replaceState(tree);
    }
    dirty.store(true, std::memory_order_release);
}

// Standard JUCE factory (required by juce_add_plugin).
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new GlueMaidAudioProcessor();
}
