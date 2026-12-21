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
                         .withAlpha (0.06f + rng.nextFloat() * 0.08f);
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
        veins (14, juce::Colour (0xff8d8672), 0.08f, 0.9f);
        veins (7, juce::Colour (0xff6f6a5c), 0.07f, 0.6f);
        veins (5, brass, 0.12f, 0.8f);
        return img;
    }

    void paintScrew (juce::Graphics& g, juce::Point<float> c, float angle)
    {
        auto r = juce::Rectangle<float> (10.0f, 10.0f).withCentre (c);
        juce::ColourGradient grad (brassHi, r.getX(), r.getY(),
                                   brassLo, r.getRight(), r.getBottom(), false);
        g.setGradientFill (grad);
        g.fillEllipse (r);
        g.setColour (ink.withAlpha (0.28f));
        g.drawEllipse (r, 0.7f);
        const auto d = juce::Point<float> (std::cos (angle), std::sin (angle)) * 3.2f;
        g.setColour (ink.withAlpha (0.45f));
        g.drawLine ({ c - d, c + d }, 1.2f);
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
        // Soft recess: shadow lip above, faint brass edge, no hard outline.
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.fillRoundedRectangle (r.translated (0.0f, 1.0f), 5.0f);
        g.setColour (display.withAlpha (0.92f));
        g.fillRoundedRectangle (r, 5.0f);
        g.setColour (brass.withAlpha (0.38f));
        g.drawRoundedRectangle (r, 5.0f, 0.9f);
        g.setColour (cream.withAlpha (0.10f));
        g.drawRoundedRectangle (r.reduced (1.5f), 4.0f, 0.6f);
    }

    // The maid mark, reduced to a clean vector bow inside a ring.
    void paintBowMark (juce::Graphics& g, juce::Rectangle<float> r)
    {
        g.setColour (brassLo.withAlpha (0.75f));
        g.drawEllipse (r, 1.1f);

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
                      .reduced (5.0f);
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
        const float r1 = radius - (major ? 8.0f : 5.5f);
        const auto dir = juce::Point<float> (std::sin (a), -std::cos (a));
        g.setColour (ink.withAlpha (active ? (major ? 0.50f : 0.30f) : 0.18f));
        g.drawLine ({ centre + dir * r1, centre + dir * radius },
                    major ? 1.4f : 0.9f);
    }

    // Brass value arc.
    const float arcR = radius - 9.0f;
    juce::Path track, value;
    track.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f,
                         rotaryStartAngle, rotaryEndAngle, true);
    value.addCentredArc (centre.x, centre.y, arcR, arcR, 0.0f,
                         rotaryStartAngle, angle, true);
    g.setColour (ink.withAlpha (0.12f));
    g.strokePath (track, juce::PathStrokeType (2.6f, juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded));
    g.setColour (brass.withAlpha (active ? 0.85f : 0.35f));
    g.strokePath (value, juce::PathStrokeType (2.6f, juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded));

    // Hardware body: brass bezel ring, black knurled cap, cream pointer.
    const float bezelR = arcR - 3.0f;
    auto bezel = juce::Rectangle<float> (bezelR * 2.0f, bezelR * 2.0f).withCentre (centre);
    juce::ColourGradient brassGrad (brassHi, bezel.getX(), bezel.getY(),
                                    brassLo, bezel.getRight(), bezel.getBottom(), false);
    g.setColour (ink.withAlpha (0.16f));
    g.fillEllipse (bezel.translated (0.0f, 2.5f));
    g.setGradientFill (brassGrad);
    g.fillEllipse (bezel);
    g.setColour (ink.withAlpha (0.30f));
    g.drawEllipse (bezel, 0.8f);

    const float capR = bezelR - 4.0f;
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
        g.setColour (juce::Colours::white.withAlpha (i % 2 ? 0.03f : 0.07f));
        g.drawLine ({ centre + dir * (capR - 5.0f), centre + dir * (capR - 1.5f) },
                    1.4f);
    }
    g.setColour (juce::Colours::white.withAlpha (0.07f));
    g.drawEllipse (cap.reduced (2.0f), 1.0f);

    const auto dir = juce::Point<float> (std::sin (angle), -std::cos (angle));
    g.setColour (cream.withAlpha (active ? 1.0f : 0.45f));
    g.drawLine ({ centre + dir * (capR * 0.38f), centre + dir * (capR * 0.86f) },
                2.6f);
    g.setColour (amber.withAlpha (active ? 1.0f : 0.4f));
    g.fillEllipse (juce::Rectangle<float> (5.0f, 5.0f)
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
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (on ? (danger ? crimson.withAlpha (0.75f) : brass.withAlpha (0.65f))
                    : ink.withAlpha (highlighted ? 0.40f : 0.22f));
    g.drawRoundedRectangle (r, 6.0f, 0.9f);

    auto led = juce::Rectangle<float> (6.0f, 6.0f)
                   .withCentre ({ r.getX() + 15.0f, r.getCentreY() });
    g.setColour (on ? (danger ? crimson : amber) : inkSoft);
    g.fillEllipse (led);
    if (on)
    {
        g.setColour ((danger ? crimson : amber).withAlpha (0.28f));
        g.fillEllipse (led.expanded (3.0f));
    }

    g.setColour (on ? cream : juce::Colour (0xffb9b2a2));
    g.setFont (capsFont (11.0f));
    g.drawText (button.getButtonText().toUpperCase(),
                r.withTrimmedLeft (26.0f).toNearestInt(),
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
    g.fillRoundedRectangle (r, 6.0f);
    g.setColour (box.hasKeyboardFocus (false) ? brass.withAlpha (0.8f) : brassLo.withAlpha (0.55f));
    g.drawRoundedRectangle (r, 6.0f, 0.9f);

    auto arrow = juce::Rectangle<float> (9.0f, 5.0f)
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
    return juce::Font (juce::FontOptions (12.5f));
}

juce::Font GlueMaidLookAndFeel::getLabelFont (juce::Label&)
{
    return juce::Font (juce::FontOptions (12.0f));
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
    setResizeLimits (760, 471, 1380, 855);
    getConstrainer()->setFixedAspectRatio (920.0 / 570.0);
    setSize (920, 570);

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
    const int boxW = name == "Output" ? 82 : (name == "SC HP" ? 74 : 66);
    s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, boxW, 22);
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
    // One soft bevelled edge, CARVE style, not a drawn triple outline.
    auto frame = getLocalBounds().toFloat().reduced (6.0f);
    g.setColour (ink.withAlpha (0.18f));
    g.drawRoundedRectangle (frame.translated (0.0f, 1.0f), 12.0f, 1.4f);
    g.setColour (brassLo.withAlpha (0.28f));
    g.drawRoundedRectangle (frame, 12.0f, 1.3f);
    g.setColour (juce::Colours::white.withAlpha (0.35f));
    g.drawRoundedRectangle (frame.reduced (2.5f), 10.5f, 0.7f);

    paintScrew (g, { 20.0f, 20.0f }, 0.6f);
    paintScrew (g, { (float) getWidth() - 20.0f, 20.0f }, 2.1f);
    paintScrew (g, { 20.0f, (float) getHeight() - 20.0f }, 1.4f);
    paintScrew (g, { (float) getWidth() - 20.0f, (float) getHeight() - 20.0f }, 2.8f);

    // Sculpted control field: a whisper of inset shading and
    // hairline group grooves, integrated into the marble.
    {
        auto field = knobRowBounds.toFloat().expanded (10.0f, 4.0f);
        g.setColour (juce::Colours::white.withAlpha (0.06f));
        g.fillRoundedRectangle (field, 12.0f);
        g.setColour (ink.withAlpha (0.06f));
        g.drawRoundedRectangle (field, 12.0f, 0.8f);
        g.setColour (ink.withAlpha (0.12f));
        const float gx = field.getX() + field.getWidth() * 0.795f;
        g.drawVerticalLine ((int) gx, field.getY() + 14.0f, field.getBottom() - 14.0f);
    }

    paintHeader (g);
    paintDisplay (g);
    paintStats (g);
    paintKnobLabels (g);

    // Engraved footer, CARVE style.
    g.setColour (inkSoft);
    g.setFont (capsFont (9.5f));
    g.drawText ("TIZWILDIN  |  GLUEMAID  v0.2",
                getLocalBounds().removeFromBottom (22),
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
    paintBowMark (g, juce::Rectangle<float> (32.0f, 32.0f)
                         .withCentre ({ (float) r.getX() + 16.0f,
                                        (float) r.getCentreY() - 2.0f }));

    auto title = r.withTrimmedLeft (44);
    // Engraved: pale offset under dark type.
    auto f = capsFont (24.0f);
    f.setExtraKerningFactor (0.20f);
    g.setFont (f);
    g.setColour (juce::Colours::white.withAlpha (0.55f));
    g.drawText ("GLUEMAID", title.withHeight (30).translated (0, 1),
                juce::Justification::bottomLeft);
    g.setColour (ink);
    g.drawText ("GLUEMAID", title.withHeight (30),
                juce::Justification::bottomLeft);

    g.setColour (brassLo.withAlpha (0.85f));
    g.setFont (capsFont (9.5f));
    g.drawText ("MAID AUDIO  |  BUS GLUE COMPRESSOR",
                title.withTrimmedTop (32).withHeight (14),
                juce::Justification::topLeft);
}

void GlueMaidAudioProcessorEditor::paintDisplay (juce::Graphics& g)
{
    auto r = displayBounds.toFloat();
    g.setColour (ink.withAlpha (0.18f));
    g.fillRoundedRectangle (r.translated (0.0f, 2.5f), 10.0f);
    g.setColour (display);
    g.fillRoundedRectangle (r, 10.0f);
    g.setColour (brass.withAlpha (0.50f));
    g.drawRoundedRectangle (r, 10.0f, 1.1f);
    g.setColour (cream.withAlpha (0.08f));
    g.drawRoundedRectangle (r.reduced (2.5f), 8.5f, 0.7f);

    auto plot = r.reduced (14.0f, 10.0f).withTrimmedLeft (30.0f).withTrimmedTop (20.0f).withTrimmedBottom (46.0f);
    const float maxGr = 12.0f;
    auto yFor = [&] (float grDb)
    {
        return plot.getY() + plot.getHeight()
               * juce::jlimit (0.0f, 1.0f, grDb / maxGr);
    };

    g.setFont (juce::Font (juce::FontOptions (9.0f)));
    for (float db : { 0.0f, 3.0f, 6.0f, 9.0f, 12.0f })
    {
        const float y = yFor (db);
        g.setColour (cream.withAlpha (db == 0.0f ? 0.18f : 0.08f));
        g.drawHorizontalLine ((int) y, plot.getX(), plot.getRight());
        g.setColour (juce::Colour (0xff8f8878));
        g.drawText (db == 0.0f ? "0" : "-" + juce::String ((int) db),
                    juce::Rectangle<float> (r.getX() + 6.0f, y - 7.0f, 24.0f, 14.0f)
                        .toNearestInt(),
                    juce::Justification::centredRight);
    }

    g.setColour (cream.withAlpha (0.045f));
    for (int i = 1; i < 12; ++i)
    {
        const float gx = plot.getX() + plot.getWidth() * (float) i / 12.0f;
        g.drawVerticalLine ((int) gx, plot.getY(), plot.getBottom());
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
        g.strokePath (trace, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));
    }

    g.setColour (brassHi.withAlpha (0.9f));
    g.setFont (capsFont (9.5f));
    g.drawText ("GAIN REDUCTION",
                juce::Rectangle<float> (plot.getX(), r.getY() + 6.0f, 200.0f, 13.0f)
                    .toNearestInt(),
                juce::Justification::centredLeft);

    // GR number in its own holster, sized to the widest reading
    // ("-12.0 dB") plus padding so it never clips or swims.
    const auto grFont = juce::Font (juce::FontOptions (15.0f, juce::Font::bold));
    const float grBoxW = textWidth (grFont, "-12.0 dB") + 20.0f;
    auto grBox = juce::Rectangle<float> (grBoxW, 24.0f)
                     .withRightX (r.getRight() - 10.0f)
                     .withY (r.getY() + 7.0f);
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

    // Readout strip integrated into the display foot, CARVE style:
    // one hairline above, no separate boxed strip.
    auto r = statsBounds.toFloat();
    g.setColour (brass.withAlpha (0.30f));
    g.drawHorizontalLine ((int) r.getY(), r.getX() + 10.0f, r.getRight() - 10.0f);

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
        g.setColour (brassHi.withAlpha (0.9f));
        g.setFont (capsFont (9.0f));
        g.drawText (stats[i].label,
                    cell.withTrimmedTop (3.0f).withHeight (11.0f).toNearestInt(),
                    juce::Justification::centred);
        const auto valueFont = juce::Font (juce::FontOptions (13.0f, juce::Font::bold));
        const float boxW = juce::jmin (cell.getWidth() - 16.0f,
                                       textWidth (valueFont, stats[i].widest) + 22.0f);
        auto box = juce::Rectangle<float> (boxW, 21.0f)
                       .withCentre ({ cell.getCentreX(), r.getY() + 25.0f });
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
        auto label = juce::Rectangle<int> (r.getX(), r.getY() - 21, r.getWidth(), 15);
        g.setFont (capsFont (11.0f));
        g.setColour (juce::Colours::white.withAlpha (0.35f));
        g.drawText (s->getName().toUpperCase(), label.translated (0, 1),
                    juce::Justification::centred);
        g.setColour (ink.withAlpha (0.85f));
        g.drawText (s->getName().toUpperCase(), label,
                    juce::Justification::centred);
    }
}

void GlueMaidAudioProcessorEditor::resized()
{
    // CARVE proportions: slim header, dominant display with the
    // readout strip integrated into its foot, compact control
    // field with knobs sized to their cells and small stacked
    // toggles at the right, like CARVE's DELTA / SC LISTEN.
    auto r = getLocalBounds().reduced (24, 18);
    r.removeFromBottom (22);                       // engraved footer

    headerBounds = r.removeFromTop (50);
    presetBox.setBounds (headerBounds.removeFromRight (156)
                             .withSizeKeepingCentre (156, 28));

    r.removeFromTop (8);
    displayBounds = r.removeFromTop (276);
    statsBounds = displayBounds.withTrimmedTop (displayBounds.getHeight() - 40);

    r.removeFromTop (10);
    knobRowBounds = r;

    auto toggleCol = r.removeFromRight (128);
    toggleCol.removeFromTop (22);
    for (auto* b : { &punch, &soft, &clip, &bypass })
    {
        b->setBounds (toggleCol.removeFromTop (30));
        toggleCol.removeFromTop (8);
    }

    r.removeFromRight (14);
    const int kw = r.getWidth() / 4;
    for (auto* s : { &glue, &scHp, &mix, &output })
    {
        auto cell = r.removeFromLeft (kw).reduced (10, 0);
        cell.removeFromTop (22);                   // engraved label space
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
