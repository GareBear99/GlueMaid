#include "PluginEditor.h"

namespace
{
    // CARVE language: cream marble display, brass trim, black central
    // display, engraved ink labels, black hardware knobs.
    const juce::Colour marble   { 0xfff0ead9 };
    const juce::Colour marbleLo { 0xffe2d8c2 };
    const juce::Colour ink      { 0xff1c1a16 };
    const juce::Colour inkSoft  { 0xff57534a };
    const juce::Colour brass    { 0xffb08d4f };
    const juce::Colour brassHi  { 0xffd9bc7f };
    const juce::Colour brassLo  { 0xff7d6234 };
    const juce::Colour display  { 0xff0a0908 };
    const juce::Colour cream    { 0xfff5efdd };
    const juce::Colour amber    { 0xffe8a33d };
    const juce::Colour crimson  { 0xffb3232e };

    // Procedural marble: cream base, soft mineral blotches, grey and
    // brass veins. Deterministic seed so the display never changes.
    juce::Image makeMarble (int w, int h)
    {
        juce::Image img (juce::Image::ARGB, juce::jmax (2, w), juce::jmax (2, h), true);
        juce::Graphics g (img);
        juce::ColourGradient base (marble, 0.0f, 0.0f, marbleLo,
                                   (float) w * 0.4f, (float) h, false);
        g.setGradientFill (base);
        g.fillAll();

        juce::Random rng (20261220);
        // Mineral clouds.
        for (int i = 0; i < 46; ++i)
        {
            const float cx = rng.nextFloat() * (float) w;
            const float cy = rng.nextFloat() * (float) h;
            const float rw = 60.0f + rng.nextFloat() * 260.0f;
            const float rh = rw * (0.25f + rng.nextFloat() * 0.4f);
            auto c = (rng.nextBool() ? juce::Colour (0xffd8cdb2)
                                     : juce::Colour (0xfff8f3e4))
                         .withAlpha (0.10f + rng.nextFloat() * 0.12f);
            juce::ColourGradient cloud (c, cx, cy, c.withAlpha (0.0f),
                                        cx + rw * 0.5f, cy, true);
            g.setGradientFill (cloud);
            g.fillEllipse (juce::Rectangle<float> (rw, rh).withCentre ({ cx, cy }));
        }
        // Veins: random walks drifting down-right, grey then brass.
        auto veins = [&] (int count, juce::Colour colour, float alpha, float width)
        {
            for (int i = 0; i < count; ++i)
            {
                float px = rng.nextFloat() * (float) w;
                float py = rng.nextFloat() * (float) h * 0.5f;
                float dir = 0.6f + rng.nextFloat() * 0.9f;   // radians, down-right
                juce::Path vein;
                vein.startNewSubPath (px, py);
                const int steps = 26 + rng.nextInt (40);
                for (int step = 0; step < steps; ++step)
                {
                    dir += (rng.nextFloat() - 0.5f) * 0.55f;
                    px += std::cos (dir) * (6.0f + rng.nextFloat() * 14.0f);
                    py += std::sin (dir) * (6.0f + rng.nextFloat() * 14.0f);
                    vein.lineTo (px, py);
                }
                g.setColour (colour.withAlpha (alpha * (0.5f + rng.nextFloat() * 0.5f)));
                g.strokePath (vein, juce::PathStrokeType (width,
                                                          juce::PathStrokeType::curved,
                                                          juce::PathStrokeType::rounded));
            }
        };
        veins (18, juce::Colour (0xff8d8672), 0.13f, 1.0f);
        veins (9, juce::Colour (0xff6f6a5c), 0.11f, 0.7f);
        veins (6, brass, 0.20f, 0.9f);
        return img;
    }

    void paintScrew (juce::Graphics& g, juce::Point<float> c, float angle)
    {
        auto r = juce::Rectangle<float> (13.0f, 13.0f).withCentre (c);
        juce::ColourGradient grad (brassHi, r.getX(), r.getY(),
                                   brassLo, r.getRight(), r.getBottom(), false);
        g.setGradientFill (grad);
        g.fillEllipse (r);
        g.setColour (ink.withAlpha (0.45f));
        g.drawEllipse (r, 0.8f);
        const auto d = juce::Point<float> (std::cos (angle), std::sin (angle)) * 4.2f;
        g.setColour (ink.withAlpha (0.65f));
        g.drawLine ({ c - d, c + d }, 1.6f);
    }

    juce::Font capsFont (float height, bool bold = true)
    {
        auto f = juce::Font (juce::FontOptions (height, bold ? juce::Font::bold
                                                             : juce::Font::plain));
        f.setExtraKerningFactor (0.14f);
        return f;
    }

    // Measured text width, so readout holsters can be sized to the
    // widest number they will ever hold (no jitter as values change).
    float textWidth (const juce::Font& font, const juce::String& text)
    {
        juce::GlyphArrangement glyphs;
        glyphs.addLineOfText (font, text, 0.0f, 0.0f);
        return glyphs.getBoundingBox (0, -1, true).getWidth();
    }

    // A recessed black holster box with brass trim, sized by caller
    // to fit its number with padding on every side.
    void paintHolster (juce::Graphics& g, juce::Rectangle<float> r)
    {
        g.setColour (display);
        g.fillRoundedRectangle (r, 6.0f);
        g.setColour (brassLo);
        g.drawRoundedRectangle (r, 6.0f, 1.2f);
        g.setColour (brassHi.withAlpha (0.35f));
        g.drawRoundedRectangle (r.reduced (2.0f), 4.5f, 0.7f);
    }

    // The maid mark, reduced to a clean vector bow inside a ring.
    void paintBowMark (juce::Graphics& g, juce::Rectangle<float> r)
    {
        g.setColour (brassLo);
        g.drawEllipse (r, 1.4f);

        const auto c = r.getCentre();
        const float w = r.getWidth() * 0.30f;
        const float h = r.getHeight() * 0.20f;

        juce::Path bow;
        bow.addTriangle (c.x - w, c.y - h, c.x - w, c.y + h, c.x - 2.0f, c.y);
        bow.addTriangle (c.x + w, c.y - h, c.x + w, c.y + h, c.x + 2.0f, c.y);
        g.fillPath (bow);
        g.fillEllipse (juce::Rectangle<float> (7.0f, 7.0f).withCentre (c));
    }
}

//==============================================================================
GlueMaidLookAndFeel::GlueMaidLookAndFeel()
{
    setColour (juce::PopupMenu::backgroundColourId, ink);
    setColour (juce::PopupMenu::textColourId, cream);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, brass.withAlpha (0.30f));
    setColour (juce::PopupMenu::highlightedTextColourId, cream);
    setColour (juce::TooltipWindow::backgroundColourId, ink);
    setColour (juce::TooltipWindow::textColourId, cream);
    setColour (juce::TooltipWindow::outlineColourId, brass);
}

void GlueMaidLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y,
                                            int width, int height,
                                            float sliderPosProportional,
                                            float rotaryStartAngle,
                                            float rotaryEndAngle,
                                            juce::Slider& slider)
{
    auto bounds = juce::Rectangle<float> ((float) x, (float) y,
                                          (float) width, (float) height)
                      .reduced (8.0f);
    const auto centre = bounds.getCentre();
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const float angle = rotaryStartAngle
                        + sliderPosProportional * (rotaryEndAngle - rotaryStartAngle);
    const bool active = slider.isEnabled();

    // Engraved tick ring on the marble.
    for (int i = 0; i <= 10; ++i)
    {
        const float a = rotaryStartAngle
                        + (rotaryEndAngle - rotaryStartAngle) * (float) i / 10.0f;
        const bool major = (i == 0 || i == 5 || i == 10);
        const float r1 = radius - (major ? 10.0f : 7.0f);
        const auto dir = juce::Point<float> (std::sin (a), -std::cos (a));
        g.setColour (ink.withAlpha (active ? (major ? 0.75f : 0.45f) : 0.25f));
        g.drawLine ({ centre + dir * r1, centre + dir * radius },
                    major ? 1.8f : 1.1f);
    }

    // Brass value arc.
    const float arcR = radius - 11.0f;
    juce::Path track, value;
    track.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f,
                         rotaryStartAngle, rotaryEndAngle, true);
    value.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f,
                         rotaryStartAngle, angle, true);
    g.setColour (ink.withAlpha (0.18f));
    g.strokePath (track, juce::PathStrokeType (3.5f, juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded));
    g.setColour (brass.withAlpha (active ? 1.0f : 0.4f));
    g.strokePath (value, juce::PathStrokeType (3.5f, juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded));

    // Hardware body: brass bezel ring, black knurled cap, cream pointer.
    const float bezelR = arcR - 4.0f;
    auto bezel = juce::Rectangle<float> (bezelR * 2.0f, bezelR * 2.0f).withCentre (centre);
    juce::ColourGradient brassGrad (brassHi, bezel.getX(), bezel.getY(),
                                    brassLo, bezel.getRight(), bezel.getBottom(), false);
    g.setColour (ink.withAlpha (0.25f));
    g.fillEllipse (bezel.translated (0.0f, 3.0f));
    g.setGradientFill (brassGrad);
    g.fillEllipse (bezel);
    g.setColour (ink.withAlpha (0.5f));
    g.drawEllipse (bezel, 1.0f);

    const float capR = bezelR - 5.0f;
    auto cap = juce::Rectangle<float> (capR * 2.0f, capR * 2.0f).withCentre (centre);
    juce::ColourGradient capGrad (juce::Colour (0xff33302c), centre.x, cap.getY(),
                                  juce::Colour (0xff100f0e), centre.x, cap.getBottom(),
                                  false);
    g.setGradientFill (capGrad);
    g.fillEllipse (cap);

    // Knurling.
    for (int i = 0; i < 48; ++i)
    {
        const float a = juce::MathConstants<float>::twoPi * (float) i / 48.0f;
        const auto dir = juce::Point<float> (std::sin (a), -std::cos (a));
        g.setColour (juce::Colours::white.withAlpha (i % 2 ? 0.05f : 0.10f));
        g.drawLine ({ centre + dir * (capR - 5.0f), centre + dir * (capR - 1.5f) },
                    1.4f);
    }
    g.setColour (juce::Colours::white.withAlpha (0.10f));
    g.drawEllipse (cap.reduced (2.0f), 1.0f);

    const auto dir = juce::Point<float> (std::sin (angle), -std::cos (angle));
    g.setColour (cream.withAlpha (active ? 1.0f : 0.45f));
    g.drawLine ({ centre + dir * (capR * 0.38f), centre + dir * (capR * 0.86f) },
                3.2f);
    g.setColour (amber.withAlpha (active ? 1.0f : 0.4f));
    g.fillEllipse (juce::Rectangle<float> (6.0f, 6.0f)
                       .withCentre (centre + dir * (capR * 0.86f)));
}

void GlueMaidLookAndFeel::drawToggleButton (juce::Graphics& g,
                                            juce::ToggleButton& button,
                                            bool highlighted, bool /*down*/)
{
    auto r = button.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = button.getToggleState();
    const bool danger = button.getName() == "Bypass";

    juce::ColourGradient grad (juce::Colour (0xff2b2926), r.getX(), r.getY(),
                               juce::Colour (0xff131211), r.getX(), r.getBottom(),
                               false);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (r, 7.0f);
    g.setColour (on ? (danger ? crimson : brass)
                    : ink.withAlpha (highlighted ? 0.65f : 0.4f));
    g.drawRoundedRectangle (r, 7.0f, on ? 1.6f : 1.0f);

    auto led = juce::Rectangle<float> (7.0f, 7.0f)
                   .withCentre ({ r.getX() + 17.0f, r.getCentreY() });
    g.setColour (on ? (danger ? crimson : amber) : inkSoft);
    g.fillEllipse (led);
    if (on)
    {
        g.setColour ((danger ? crimson : amber).withAlpha (0.28f));
        g.fillEllipse (led.expanded (3.5f));
    }

    g.setColour (on ? cream : juce::Colour (0xffb9b2a2));
    g.setFont (capsFont (12.5f));
    g.drawText (button.getButtonText().toUpperCase(),
                r.withTrimmedLeft (29.0f).toNearestInt(),
                juce::Justification::centredLeft);
}

void GlueMaidLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height,
                                        bool /*isButtonDown*/, int, int, int, int,
                                        juce::ComboBox& box)
{
    auto r = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height)
                 .reduced (0.5f);
    juce::ColourGradient grad (juce::Colour (0xff2b2926), r.getX(), r.getY(),
                               juce::Colour (0xff131211), r.getX(), r.getBottom(),
                               false);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (r, 7.0f);
    g.setColour (box.hasKeyboardFocus (false) ? brass : brassLo);
    g.drawRoundedRectangle (r, 7.0f, 1.2f);

    auto arrow = juce::Rectangle<float> (10.0f, 6.0f)
                     .withCentre ({ r.getRight() - 16.0f, r.getCentreY() });
    juce::Path p;
    p.addTriangle (arrow.getX(), arrow.getY(), arrow.getRight(), arrow.getY(),
                   arrow.getCentreX(), arrow.getBottom());
    g.setColour (brassHi);
    g.fillPath (p);
}

void GlueMaidLookAndFeel::drawLabel (juce::Graphics& g, juce::Label& label)
{
    // Knob value holsters get the same rounded brass-trimmed box
    // as the readout strip; other labels draw normally.
    if (dynamic_cast<juce::Slider*> (label.getParentComponent()) != nullptr)
    {
        paintHolster (g, label.getLocalBounds().toFloat().reduced (0.5f));
        g.setColour (label.findColour (juce::Label::textColourId));
        g.setFont (getLabelFont (label));
        g.drawText (label.getText(), label.getLocalBounds(),
                    label.getJustificationType());
        return;
    }
    juce::LookAndFeel_V4::drawLabel (g, label);
}

juce::Font GlueMaidLookAndFeel::getComboBoxFont (juce::ComboBox&)
{
    return juce::Font (juce::FontOptions (13.5f));
}

juce::Font GlueMaidLookAndFeel::getLabelFont (juce::Label&)
{
    return juce::Font (juce::FontOptions (13.0f));
}

juce::Font GlueMaidLookAndFeel::getPopupMenuFont()
{
    return juce::Font (juce::FontOptions (13.5f));
}

//==============================================================================
GlueMaidAudioProcessorEditor::GlueMaidAudioProcessorEditor (GlueMaidAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    setLookAndFeel (&lookAndFeel);
    setResizable (true, true);
    setResizeLimits (720, 460, 1320, 845);
    getConstrainer()->setFixedAspectRatio (880.0 / 540.0);
    setSize (880, 540);

    setupKnob (glue,   "Glue",   " %",
               "Macro: threshold, ratio and knee move together. More Glue, more cohesion.");
    setupKnob (scHp,   "SC HP",  " Hz",
               "Sidechain high-pass: keeps bass weight from pumping the detector.");
    setupKnob (mix,    "Mix",    " %",
               "Parallel blend. Pull back for New York style glue under the dry signal.");
    setupKnob (output, "Output", " dB",
               "Output trim after makeup, mix and before the clip ceiling.");

    setupToggle (punch,  "Punch",
                 "Slower attack and higher detector high-pass: transients and low end pass through.");
    setupToggle (soft,   "Soft",
                 "Wider knee, lower ratio, slower timing: gentler, vintage-leaning glue.");
    setupToggle (clip,   "Clip",
                 "Oversampled tanh ceiling at 0 dBFS. Unity gain on quiet material.");
    setupToggle (bypass, "Bypass",
                 "True bypass. Audio passes untouched.");
    bypass.onClick = [this] { repaint(); };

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
    presetBox.setColour (juce::ComboBox::textColourId, cream);
    presetBox.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (presetBox);

    auto& apvts = audioProcessor.apvts;
    aGlue = std::make_unique<Attach> (apvts, GlueMaidAudioProcessor::IDs::glue, glue);
    aSc   = std::make_unique<Attach> (apvts, GlueMaidAudioProcessor::IDs::scHp, scHp);
    aMix  = std::make_unique<Attach> (apvts, GlueMaidAudioProcessor::IDs::mix, mix);
    aOut  = std::make_unique<Attach> (apvts, GlueMaidAudioProcessor::IDs::output, output);

    aPunch  = std::make_unique<BAttach> (apvts, GlueMaidAudioProcessor::IDs::punch, punch);
    aSoft   = std::make_unique<BAttach> (apvts, GlueMaidAudioProcessor::IDs::soft, soft);
    aClip   = std::make_unique<BAttach> (apvts, GlueMaidAudioProcessor::IDs::clip, clip);
    aBypass = std::make_unique<BAttach> (apvts, GlueMaidAudioProcessor::IDs::bypass, bypass);

    // SliderAttachment installs its own ink formatter; restore ours.
    for (auto* s : { &glue, &scHp, &mix })
        s->textFromValueFunction = [] (double v) { return juce::String (v, 0); };
    output.textFromValueFunction = [] (double v) { return juce::String (v, 1); };
    for (auto* s : { &glue, &scHp, &mix, &output })
        s->updateText();

    grHistory.assign (240, 0.0f);
    startTimerHz (20);
}

GlueMaidAudioProcessorEditor::~GlueMaidAudioProcessorEditor()
{
    setLookAndFeel (nullptr);
}

void GlueMaidAudioProcessorEditor::setupKnob (juce::Slider& s, const juce::String& name,
                                              const juce::String& suffix,
                                              const juce::String& tooltip)
{
    s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    s.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f,
                           juce::MathConstants<float>::pi * 2.75f, true);
    // Holster box sized to the widest value this knob can show
    // ("100 %", "250 Hz", "-24.0 dB") plus padding, never wider.
    const int boxW = name == "Output" ? 92 : (name == "SC HP" ? 82 : 74);
    s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, boxW, 24);
    s.setTextValueSuffix (suffix);
    const int decimals = (name == "Output" ? 1 : 0);
    s.textFromValueFunction = [decimals] (double v)
    {
        return juce::String (v, decimals);
    };
    s.setName (name);
    s.setTooltip (tooltip);
    s.setMouseDragSensitivity (180);
    s.setColour (juce::Slider::textBoxTextColourId, cream);
    s.setColour (juce::Slider::textBoxBackgroundColourId, display);
    s.setColour (juce::Slider::textBoxOutlineColourId, brassLo);
    s.setColour (juce::Slider::textBoxHighlightColourId, brass.withAlpha (0.35f));
    addAndMakeVisible (s);
}

void GlueMaidAudioProcessorEditor::setupToggle (juce::ToggleButton& b,
                                                const juce::String& name,
                                                const juce::String& tooltip)
{
    b.setButtonText (name);
    b.setName (name);
    b.setTooltip (tooltip);
    b.setClickingTogglesState (true);
    addAndMakeVisible (b);
}

//==============================================================================
void GlueMaidAudioProcessorEditor::paint (juce::Graphics& g)
{
    if (marbleCache.getWidth() != getWidth() || marbleCache.getHeight() != getHeight())
        marbleCache = makeMarble (getWidth(), getHeight());
    g.drawImageAt (marbleCache, 0, 0);

    // Brass trim frame, double rule, corner screws.
    auto frame = getLocalBounds().toFloat().reduced (7.0f);
    g.setColour (brassLo);
    g.drawRoundedRectangle (frame, 12.0f, 2.2f);
    g.setColour (brassHi.withAlpha (0.8f));
    g.drawRoundedRectangle (frame.reduced (3.5f), 10.0f, 1.0f);
    g.setColour (ink.withAlpha (0.35f));
    g.drawRoundedRectangle (frame.reduced (6.0f), 9.0f, 0.8f);

    paintScrew (g, { 22.0f, 22.0f }, 0.6f);
    paintScrew (g, { (float) getWidth() - 22.0f, 22.0f }, 2.1f);
    paintScrew (g, { 22.0f, (float) getHeight() - 22.0f }, 1.4f);
    paintScrew (g, { (float) getWidth() - 22.0f, (float) getHeight() - 22.0f }, 2.8f);

    paintHeader (g);
    paintDisplay (g);
    paintStats (g);
    paintKnobLabels (g);

    // Engraved footer, CARVE style.
    g.setColour (inkSoft);
    g.setFont (capsFont (10.5f));
    g.drawText ("TIZWILDIN  |  GLUEMAID  v0.2",
                getLocalBounds().removeFromBottom (26),
                juce::Justification::centred);

    if (bypass.getToggleState())
    {
        g.setColour (marble.withAlpha (0.45f));
        g.fillRect (getLocalBounds().withTrimmedTop (headerBounds.getBottom()));
        g.setColour (crimson);
        g.setFont (capsFont (13.0f));
        g.drawText ("BYPASSED",
                    juce::Rectangle<int> (0, headerBounds.getBottom() + 6,
                                          getWidth(), 20),
                    juce::Justification::centred);
    }
}

void GlueMaidAudioProcessorEditor::paintHeader (juce::Graphics& g)
{
    auto r = headerBounds;
    paintBowMark (g, juce::Rectangle<float> (36.0f, 36.0f)
                         .withCentre ({ (float) r.getX() + 18.0f,
                                        (float) r.getCentreY() - 2.0f }));

    auto title = r.withTrimmedLeft (50);
    // Engraved: pale offset under dark type.
    auto f = capsFont (27.0f);
    f.setExtraKerningFactor (0.20f);
    g.setFont (f);
    g.setColour (juce::Colours::white.withAlpha (0.55f));
    g.drawText ("GLUEMAID", title.withHeight (34).translated (0, 1),
                juce::Justification::bottomLeft);
    g.setColour (ink);
    g.drawText ("GLUEMAID", title.withHeight (34),
                juce::Justification::bottomLeft);

    g.setColour (brassLo);
    g.setFont (capsFont (10.5f));
    g.drawText ("MAID AUDIO  |  BUS GLUE COMPRESSOR",
                title.withTrimmedTop (36).withHeight (16),
                juce::Justification::topLeft);
}

void GlueMaidAudioProcessorEditor::paintDisplay (juce::Graphics& g)
{
    auto r = displayBounds.toFloat();
    g.setColour (ink.withAlpha (0.30f));
    g.fillRoundedRectangle (r.translated (0.0f, 3.0f), 10.0f);
    g.setColour (display);
    g.fillRoundedRectangle (r, 10.0f);
    g.setColour (brassLo);
    g.drawRoundedRectangle (r, 10.0f, 2.0f);
    g.setColour (brassHi.withAlpha (0.55f));
    g.drawRoundedRectangle (r.reduced (3.5f), 8.0f, 0.8f);

    auto plot = r.reduced (16.0f, 12.0f).withTrimmedLeft (32.0f).withTrimmedTop (22.0f);
    const float maxGr = 12.0f;
    auto yFor = [&] (float grDb)
    {
        return plot.getY() + plot.getHeight()
               * juce::jlimit (0.0f, 1.0f, grDb / maxGr);
    };

    g.setFont (juce::Font (juce::FontOptions (10.0f)));
    for (float db : { 0.0f, 3.0f, 6.0f, 9.0f, 12.0f })
    {
        const float y = yFor (db);
        g.setColour (cream.withAlpha (db == 0.0f ? 0.22f : 0.10f));
        g.drawHorizontalLine ((int) y, plot.getX(), plot.getRight());
        g.setColour (juce::Colour (0xff8f8878));
        g.drawText (db == 0.0f ? "0" : "-" + juce::String ((int) db),
                    juce::Rectangle<float> (r.getX() + 6.0f, y - 7.0f, 24.0f, 14.0f)
                        .toNearestInt(),
                    juce::Justification::centredRight);
    }

    if (grHistory.size() > 1)
    {
        juce::Path trace, fill;
        const float step = plot.getWidth() / (float) (grHistory.size() - 1);
        for (size_t i = 0; i < grHistory.size(); ++i)
        {
            const float px = plot.getX() + step * (float) i;
            const float py = yFor (grHistory[i]);
            if (i == 0) { trace.startNewSubPath (px, py); fill.startNewSubPath (px, plot.getY()); }
            trace.lineTo (px, py);
            fill.lineTo (px, py);
        }
        fill.lineTo (plot.getRight(), plot.getY());
        fill.closeSubPath();
        juce::ColourGradient fillGrad (amber.withAlpha (0.42f), 0.0f, plot.getY(),
                                       amber.withAlpha (0.05f), 0.0f, plot.getBottom(),
                                       false);
        g.setGradientFill (fillGrad);
        g.fillPath (fill);
        g.setColour (amber);
        g.strokePath (trace, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));
    }

    g.setColour (brassHi);
    g.setFont (capsFont (10.5f));
    g.drawText ("GAIN REDUCTION",
                juce::Rectangle<float> (plot.getX(), r.getY() + 7.0f, 200.0f, 14.0f)
                    .toNearestInt(),
                juce::Justification::centredLeft);

    // GR number in its own holster, sized to the widest reading
    // ("-12.0 dB") plus padding so it never clips or swims.
    const auto grFont = juce::Font (juce::FontOptions (18.0f, juce::Font::bold));
    const float grBoxW = textWidth (grFont, "-12.0 dB") + 26.0f;
    auto grBox = juce::Rectangle<float> (grBoxW, 28.0f)
                     .withRightX (r.getRight() - 12.0f)
                     .withY (r.getY() + 8.0f);
    paintHolster (g, grBox);
    g.setColour (grDisplayDb > 0.05f ? amber : juce::Colour (0xff8f8878));
    g.setFont (grFont);
    g.drawText ((grDisplayDb > 0.05f ? "-" : "") + juce::String (grDisplayDb, 1) + " dB",
                grBox.toNearestInt(), juce::Justification::centred);
}

void GlueMaidAudioProcessorEditor::paintStats (juce::Graphics& g)
{
    // widest = template of the longest value each stat can show;
    // the holster box is sized to it plus padding, so numbers
    // neither clip nor swim and the box never jitters.
    struct Stat { const char* label; juce::String value; const char* widest; };
    auto dbText = [] (float db)
    {
        return db <= -99.0f ? juce::String ("-inf")
                            : juce::String (db, 1) + " dB";
    };
    const Stat stats[] = {
        { "IN",     dbText (inDb), "-98.9 dB" },
        { "CREST",  juce::String (crestVal, 2), "99.99" },
        { "GR AVG", (grDisplayDb > 0.005f ? "-" : "")
                        + juce::String (grDisplayDb, 2) + " dB", "-24.00 dB" },
        { "OUT",    dbText (outDb), "-98.9 dB" },
    };

    auto r = statsBounds.toFloat();
    g.setColour (display);
    g.fillRoundedRectangle (r, 7.0f);
    g.setColour (brassLo);
    g.drawRoundedRectangle (r, 7.0f, 1.4f);

    const float cellW = r.getWidth() / 4.0f;
    for (int i = 0; i < 4; ++i)
    {
        auto cell = juce::Rectangle<float> (r.getX() + cellW * (float) i, r.getY(),
                                            cellW, r.getHeight());
        if (i > 0)
        {
            g.setColour (brassLo.withAlpha (0.55f));
            g.drawVerticalLine ((int) cell.getX(), r.getY() + 6.0f,
                                r.getBottom() - 6.0f);
        }
        g.setColour (brassHi);
        g.setFont (capsFont (10.0f));
        g.drawText (stats[i].label,
                    cell.withTrimmedTop (4.0f).withHeight (12.0f).toNearestInt(),
                    juce::Justification::centred);
        const auto valueFont = juce::Font (juce::FontOptions (15.5f, juce::Font::bold));
        const float boxW = juce::jmin (cell.getWidth() - 16.0f,
                                       textWidth (valueFont, stats[i].widest) + 30.0f);
        auto box = juce::Rectangle<float> (boxW, 25.0f)
                       .withCentre ({ cell.getCentreX(), r.getY() + 30.5f });
        paintHolster (g, box);
        g.setColour (cream);
        g.setFont (valueFont);
        g.drawText (stats[i].value, box.toNearestInt(),
                    juce::Justification::centred);
    }
}

void GlueMaidAudioProcessorEditor::paintKnobLabels (juce::Graphics& g)
{
    for (auto* s : { &glue, &scHp, &mix, &output })
    {
        auto r = s->getBounds();
        auto label = juce::Rectangle<int> (r.getX(), r.getY() - 25, r.getWidth(), 18);
        g.setFont (capsFont (12.5f));
        g.setColour (juce::Colours::white.withAlpha (0.5f));
        g.drawText (s->getName().toUpperCase(), label.translated (0, 1),
                    juce::Justification::centred);
        g.setColour (ink);
        g.drawText (s->getName().toUpperCase(), label,
                    juce::Justification::centred);
    }
}

void GlueMaidAudioProcessorEditor::resized()
{
    auto r = getLocalBounds().reduced (30, 24);
    r.removeFromBottom (26);                       // engraved footer

    headerBounds = r.removeFromTop (56);
    presetBox.setBounds (headerBounds.removeFromRight (196)
                             .withSizeKeepingCentre (196, 34));

    r.removeFromTop (12);
    displayBounds = r.removeFromTop (142);
    r.removeFromTop (10);
    statsBounds = r.removeFromTop (46);

    r.removeFromTop (8);
    auto toggleRow = r.removeFromBottom (40);
    const int tw = (toggleRow.getWidth() - 3 * 12) / 4;
    for (auto* b : { &punch, &soft, &clip, &bypass })
    {
        b->setBounds (toggleRow.removeFromLeft (tw));
        toggleRow.removeFromLeft (12);
    }

    knobRowBounds = r;
    const int kw = r.getWidth() / 4;
    for (auto* s : { &glue, &scHp, &mix, &output })
    {
        auto cell = r.removeFromLeft (kw).reduced (18, 0);
        cell.removeFromTop (32);                   // engraved label space
        s->setBounds (cell);
    }
}

void GlueMaidAudioProcessorEditor::timerCallback()
{
    auto toDb = [] (float rms)
    {
        return 20.0f * std::log10 (std::max (rms, 1.0e-12f));
    };

    inDb = toDb (audioProcessor.meters.inRms.load (std::memory_order_relaxed));
    outDb = toDb (audioProcessor.meters.outRms.load (std::memory_order_relaxed));
    crestVal = audioProcessor.meters.crest.load (std::memory_order_relaxed);
    grDisplayDb = audioProcessor.meters.grDb.load (std::memory_order_relaxed);

    grHistory.pop_front();
    grHistory.push_back (grDisplayDb);

    repaint (displayBounds);
    repaint (statsBounds);
}
