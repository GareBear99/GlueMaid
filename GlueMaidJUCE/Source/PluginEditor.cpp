#include "PluginEditor.h"

namespace
{
    const juce::Colour bg      { 0xff0d0a12 };
    const juce::Colour panel   { 0xff1a1622 };
    const juce::Colour text    { 0xffeee8dc };
    const juce::Colour muted   { 0xffa89fc0 };
    const juce::Colour gold    { 0xffd2af73 };
    const juce::Colour accent  { 0xffa02332 };
}

GlueMaidAudioProcessorEditor::GlueMaidAudioProcessorEditor (GlueMaidAudioProcessor& p)
: AudioProcessorEditor (&p), audioProcessor (p)
{
    setResizable (true, true);
    setResizeLimits (640, 380, 1280, 760);
    setSize (760, 440);

    setupKnob(glue,   "Glue",   " %",
              "Macro: threshold, ratio and knee move together. More Glue, more cohesion.");
    setupKnob(scHp,   "SC HP",  " Hz",
              "Sidechain high-pass: keeps bass weight from pumping the detector.");
    setupKnob(mix,    "Mix",    " %",
              "Parallel blend. Pull back for New York style glue under the dry signal.");
    setupKnob(output, "Output", " dB",
              "Output trim after makeup, mix and before the clip ceiling.");

    punch.setButtonText("Punch");
    punch.setTooltip("Slower attack and higher detector high-pass: transients and low end pass through.");
    soft.setButtonText("Soft");
    soft.setTooltip("Wider knee, lower ratio, slower timing: gentler, vintage-leaning glue.");
    clip.setButtonText("Clip");
    clip.setTooltip("Oversampled tanh ceiling at 0 dBFS. Unity gain on quiet material.");
    bypass.setButtonText("Bypass");
    bypass.setTooltip("True bypass. Audio passes untouched.");

    for (auto* b : { &punch, &soft, &clip, &bypass })
    {
        b->setColour (juce::ToggleButton::textColourId, text);
        b->setColour (juce::ToggleButton::tickColourId, gold);
        addAndMakeVisible (*b);
    }

    presetBox.setTooltip ("Factory presets");
    for (int i = 0; i < audioProcessor.getNumPrograms(); ++i)
        presetBox.addItem (audioProcessor.getProgramName (i), i + 1);
    presetBox.setSelectedId (audioProcessor.getCurrentProgram() + 1,
                             juce::dontSendNotification);
    presetBox.onChange = [this]
    {
        const int idx = presetBox.getSelectedId() - 1;
        if (idx >= 0)
            audioProcessor.setCurrentProgram (idx);
    };
    presetBox.setColour (juce::ComboBox::backgroundColourId, panel);
    presetBox.setColour (juce::ComboBox::textColourId, text);
    presetBox.setColour (juce::ComboBox::outlineColourId, gold);
    addAndMakeVisible (presetBox);

    for (auto* l : { &inLbl,&crestLbl,&grLbl,&outLbl })
    {
        l->setJustificationType(juce::Justification::centredLeft);
        l->setColour (juce::Label::textColourId, muted);
        addAndMakeVisible(*l);
    }

    auto& apvts = audioProcessor.apvts;
    aGlue = std::make_unique<Attach>(apvts, GlueMaidAudioProcessor::IDs::glue, glue);
    aSc   = std::make_unique<Attach>(apvts, GlueMaidAudioProcessor::IDs::scHp, scHp);
    aMix  = std::make_unique<Attach>(apvts, GlueMaidAudioProcessor::IDs::mix, mix);
    aOut  = std::make_unique<Attach>(apvts, GlueMaidAudioProcessor::IDs::output, output);

    aPunch  = std::make_unique<BAttach>(apvts, GlueMaidAudioProcessor::IDs::punch, punch);
    aSoft   = std::make_unique<BAttach>(apvts, GlueMaidAudioProcessor::IDs::soft, soft);
    aClip   = std::make_unique<BAttach>(apvts, GlueMaidAudioProcessor::IDs::clip, clip);
    aBypass = std::make_unique<BAttach>(apvts, GlueMaidAudioProcessor::IDs::bypass, bypass);

    startTimerHz(20);
}

GlueMaidAudioProcessorEditor::~GlueMaidAudioProcessorEditor() {}

void GlueMaidAudioProcessorEditor::setupKnob(juce::Slider& s, const juce::String& name,
                                             const juce::String& suffix,
                                             const juce::String& tooltip)
{
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 96, 18);
    s.setTextValueSuffix (suffix);
    s.setName(name);
    s.setTooltip (tooltip);
    s.setMouseDragSensitivity(160);
    s.setColour (juce::Slider::rotarySliderFillColourId, gold);
    s.setColour (juce::Slider::rotarySliderOutlineColourId, panel.brighter (0.4f));
    s.setColour (juce::Slider::thumbColourId, accent);
    s.setColour (juce::Slider::textBoxTextColourId, text);
    s.setColour (juce::Slider::textBoxOutlineColourId, panel);
    addAndMakeVisible(s);
}

void GlueMaidAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (bg);

    g.setColour (gold);
    g.setFont (juce::FontOptions (24.0f, juce::Font::bold));
    g.drawText ("GlueMaid", 16, 8, 300, 30, juce::Justification::left);

    g.setFont (12.0f);
    g.setColour (muted);
    g.drawText ("TizWildin Maid Audio - automatic bus glue "
                "(program-dependent timing, parallel mix)",
                16, 38, getWidth() - 240, 18, juce::Justification::left);

    auto label = [&](juce::Slider& s)
    {
        auto r = s.getBounds();
        g.setColour (text);
        g.setFont (13.0f);
        g.drawFittedText(s.getName(), r.withY(r.getY()-18).withHeight(18),
                         juce::Justification::centred, 1);
    };
    for (auto* s : { &glue,&scHp,&mix,&output })
        label(*s);

    // Gain-reduction bar: 0 dB at the right, -12 dB at the left.
    if (! grMeterBounds.isEmpty())
    {
        auto r = grMeterBounds.toFloat();
        g.setColour (panel);
        g.fillRoundedRectangle (r, 3.0f);
        const float frac = juce::jlimit (0.0f, 1.0f, grDisplayDb / 12.0f);
        if (frac > 0.001f)
        {
            auto fill = r.withWidth (r.getWidth() * frac)
                         .withX (r.getRight() - r.getWidth() * frac);
            g.setColour (accent);
            g.fillRoundedRectangle (fill, 3.0f);
        }
        g.setColour (muted);
        g.setFont (11.0f);
        g.drawText ("GR", r.withWidth (28).translated (-30, 0).toNearestInt(),
                    juce::Justification::centredRight);
        g.drawText ("0 dB", r.withX (r.getRight() + 2).withWidth (32).toNearestInt(),
                    juce::Justification::centredLeft);
    }
}

void GlueMaidAudioProcessorEditor::resized()
{
    auto r = getLocalBounds().reduced(14);

    auto header = r.removeFromTop(56);
    presetBox.setBounds (header.removeFromRight (210).withHeight (26)
                               .withY (header.getY() + 6));

    const int knobRowH = juce::jmax (180, r.getHeight() - 170);
    auto top = r.removeFromTop (knobRowH);
    const int kw = top.getWidth() / 4;
    glue.setBounds  (top.removeFromLeft(kw).reduced(12).withTrimmedTop(18));
    scHp.setBounds  (top.removeFromLeft(kw).reduced(12).withTrimmedTop(18));
    mix.setBounds   (top.removeFromLeft(kw).reduced(12).withTrimmedTop(18));
    output.setBounds(top.reduced(12).withTrimmedTop(18));

    auto mid = r.removeFromTop(44);
    const int bw = mid.getWidth() / 4;
    punch.setBounds (mid.removeFromLeft(bw).reduced(8).withHeight(26));
    soft.setBounds  (mid.removeFromLeft(bw).reduced(8).withHeight(26));
    clip.setBounds  (mid.removeFromLeft(bw).reduced(8).withHeight(26));
    bypass.setBounds(mid.reduced(8).withHeight(26));

    grMeterBounds = r.removeFromTop(20).reduced (34, 2);

    auto meters = r;
    const int lh = juce::jmax (18, meters.getHeight() / 4);
    inLbl.setBounds(meters.removeFromTop(lh));
    crestLbl.setBounds(meters.removeFromTop(lh));
    grLbl.setBounds(meters.removeFromTop(lh));
    outLbl.setBounds(meters.removeFromTop(lh));
}

void GlueMaidAudioProcessorEditor::timerCallback()
{
    auto toDb = [](float rms){ return 20.0f * std::log10(std::max(rms, 1.0e-12f)); };

    const float inR = audioProcessor.meters.inRms.load(std::memory_order_relaxed);
    const float outR = audioProcessor.meters.outRms.load(std::memory_order_relaxed);
    const float crest = audioProcessor.meters.crest.load(std::memory_order_relaxed);
    const float gr = audioProcessor.meters.grDb.load(std::memory_order_relaxed);

    inLbl.setText("In RMS:  " + juce::String(toDb(inR), 1) + " dBFS", juce::dontSendNotification);
    crestLbl.setText("Crest:   " + juce::String(crest, 2) + " (peak/rms)", juce::dontSendNotification);
    grLbl.setText("GR Avg:  " + juce::String(gr, 2) + " dB", juce::dontSendNotification);
    outLbl.setText("Out RMS: " + juce::String(toDb(outR), 1) + " dBFS", juce::dontSendNotification);

    if (std::abs (gr - grDisplayDb) > 0.05f)
    {
        grDisplayDb = gr;
        repaint (grMeterBounds.expanded (34, 0));
    }
}
