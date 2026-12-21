#include "PluginEditor.h"

namespace
{
    // Void Relic finish (Gary's Void Relic Gate Blender renders):
    // satin ivory-cream temple stone (TempleWhite, roughness 0.28),
    // polished metallic gold trim (TempleGold, metallic 0.95,
    // roughness 0.22), near-black blue-grey void sockets (VoidDark)
    // holding hot amber glow cores (AmberGlow), soft rounded bevels
    // catching a highlight rim, warm key light upper-left with a
    // cooler fill from the right. CARVE proportions, relic materials.
    const juce::Colour marble   { 0xfff2ecdc };  // TempleWhite stone
    const juce::Colour marbleLo { 0xffe4dcc6 };  // TempleWhitePanel
    const juce::Colour ink      { 0xff1c1a16 };
    const juce::Colour inkSoft  { 0xff57534a };
    const juce::Colour brass    { 0xffd9a441 };  // TempleGold, polished
    const juce::Colour brassHi  { 0xffffd977 };  // gold specular
    const juce::Colour brassLo  { 0xff8a5f14 };  // gold in shade
    const juce::Colour display  { 0xff0d1017 };  // VoidDark socket
    const juce::Colour cream    { 0xfff7f1e0 };
    const juce::Colour amber    { 0xffff9a1f };  // AmberGlow core
    const juce::Colour amberHot { 0xffffd23e };  // glow hot centre
    const juce::Colour portal   { 0xfff26d0d };  // PortalGlow field
    const juce::Colour crimson  { 0xffb3232e };

    // Procedural satin temple stone: smooth ivory base with the soft
    // sheen of polished stone, barely-there mineral clouds and only
    // a whisper of veining — the relic renders are clean and glossy,
    // not weathered marble. Deterministic seed, never changes.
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
        veins (6, juce::Colour (0xff9a917c), 0.045f, 0.8f);
        veins (3, brass, 0.07f, 0.7f);

        // Relic lighting baked into the stone: warm key from the
        // upper left, cooler blue fill from the right, exactly the
        // two-light setup of the Void Relic renders.
        {
            juce::ColourGradient key (juce::Colour (0xfffff3d9).withAlpha (0.20f),
                                      0.0f, 0.0f,
                                      juce::Colour (0xfffff3d9).withAlpha (0.0f),
                                      (float) w * 0.75f, (float) h * 0.8f, false);
            g.setGradientFill (key);
            g.fillAll();
            juce::ColourGradient fill (juce::Colour (0xffb9c8e8).withAlpha (0.10f),
                                       (float) w, (float) h * 0.25f,
                                       juce::Colour (0xffb9c8e8).withAlpha (0.0f),
                                       (float) w * 0.45f, (float) h * 0.6f, false);
            g.setGradientFill (fill);
            g.fillAll();
        }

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
        g.setColour (juce::Colours::white.withAlpha (0.55f));
        g.fillEllipse (juce::Rectangle<float> (2.6f, 2.6f)
                           .withCentre (c + juce::Point<float> (-2.2f, -2.4f)));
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

    // Cyber angle language, shared by the toggle box and the
    // button housings: top-right and bottom-left corners clipped
    // at 45 degrees, the other two corners kept tight. One angle,
    // everywhere, so the series reads as one designed system.
    juce::Path chamferPath (juce::Rectangle<float> r, float cut)
    {
        juce::Path p;
        p.startNewSubPath (r.getX(), r.getY());
        p.lineTo (r.getRight() - cut, r.getY());
        p.lineTo (r.getRight(), r.getY() + cut);
        p.lineTo (r.getRight(), r.getBottom());
        p.lineTo (r.getX() + cut, r.getBottom());
        p.lineTo (r.getX(), r.getBottom() - cut);
        p.closeSubPath();
        return p;
    }

    // A recessed black holster box with brass trim, sized by caller
    // to fit its number with padding on every side.
    void paintHolster (juce::Graphics& g, juce::Rectangle<float> r)
    {
        // Soft recess: shadow lip above, faint brass edge, no hard outline.
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.fillRoundedRectangle (r.translated (0.0f, 1.0f), 5.0f);
        juce::ColourGradient glass (juce::Colour (0xff2e2a24), r.getX(), r.getY(),
                                    display, r.getX(), r.getBottom(), false);
        g.setGradientFill (glass);
        g.fillRoundedRectangle (r, 5.0f);
        // Glass top-light: bright hairline where light catches the
        // upper inner edge of the recess.
        g.setColour (juce::Colours::white.withAlpha (0.16f));
        g.drawHorizontalLine ((int) (r.getY() + 1.0f), r.getX() + 5.0f, r.getRight() - 5.0f);
        g.setColour (brass.withAlpha (0.38f));
        g.drawRoundedRectangle (r, 5.0f, 0.9f);
        g.setColour (cream.withAlpha (0.10f));
        g.drawRoundedRectangle (r.reduced (1.5f), 4.0f, 0.6f);
    }

    // Toggle box: the boxed plaque, repurposed. Brass-framed dark
    // box with cyber-chamfered corners holding the toggle stack.
    // No figure emblem; the header is wordmark only.
    void paintToggleBox (juce::Graphics& g, juce::Rectangle<float> r)
    {
        g.setColour (ink.withAlpha (0.22f));
        g.fillPath (chamferPath (r.translated (0.0f, 2.0f), 12.0f));
        juce::ColourGradient frame (juce::Colour (0xfff2ddae), r.getX(), r.getY(),
                                    brassLo, r.getRight(), r.getBottom(), false);
        frame.addColour (0.35, brassHi);
        frame.addColour (0.70, brass);
        g.setGradientFill (frame);
        g.fillPath (chamferPath (r, 12.0f));

        auto inset = r.reduced (3.0f);
        juce::ColourGradient plaque (juce::Colour (0xff2c2822), inset.getX(), inset.getY(),
                                     juce::Colour (0xff100e0c), inset.getX(), inset.getBottom(),
                                     false);
        g.setGradientFill (plaque);
        g.fillPath (chamferPath (inset, 10.0f));
        g.setColour (brassHi.withAlpha (0.45f));
        g.strokePath (chamferPath (inset, 10.0f), juce::PathStrokeType (0.8f));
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
    // Metallic brass: multi-stop gradient, bright specular band
    // upper-left, deep shadow lower-right, faint bounce at the rim.
    juce::ColourGradient brassGrad (juce::Colour (0xfff2ddae), bezel.getX(), bezel.getY(),
                                    brassLo, bezel.getRight(), bezel.getBottom(), false);
    brassGrad.addColour (0.28, brassHi);
    brassGrad.addColour (0.55, brass);
    brassGrad.addColour (0.85, brassLo);
    brassGrad.addColour (1.0, juce::Colour (0xff9a7a45));
    // Depth shadow: soft, offset down, larger than the bezel.
    g.setColour (ink.withAlpha (0.10f));
    g.fillEllipse (bezel.expanded (3.0f).translated (0.0f, 4.0f));
    g.setColour (ink.withAlpha (0.18f));
    g.fillEllipse (bezel.translated (0.0f, 2.5f));
    g.setGradientFill (brassGrad);
    g.fillEllipse (bezel);
    g.setColour (ink.withAlpha (0.30f));
    g.drawEllipse (bezel, 0.8f);

    const float capR = bezelR - 4.0f;
    auto cap = juce::Rectangle<float> (capR * 2.0f, capR * 2.0f).withCentre (centre);
    // Cap: subtle radial shading only, light centre offset to the
    // upper left. No white specular bloom circle on the dial.
    juce::ColourGradient capGrad (juce::Colour (0xff33302a),
                                  centre.x - capR * 0.38f, centre.y - capR * 0.42f,
                                  juce::Colour (0xff0c0b0a),
                                  centre.x + capR * 0.55f, centre.y + capR * 0.6f,
                                  true);
    capGrad.addColour (0.45, juce::Colour (0xff26231f));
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
    // Faint brass rim-light arc along the lower edge only.
    {
        juce::Path rim;
        rim.addCentredArc (centre.x, centre.y, capR - 1.2f, capR - 1.2f, 0.0f,
                           juce::MathConstants<float>::pi * 0.72f,
                           juce::MathConstants<float>::pi * 1.28f, true);
        g.setColour (brassHi.withAlpha (0.35f));
        g.strokePath (rim, juce::PathStrokeType (1.3f, juce::PathStrokeType::curved,
                                                 juce::PathStrokeType::rounded));
    }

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
    auto housing = button.getLocalBounds().toFloat().reduced (0.5f);
    const bool on = button.getToggleState();
    const bool danger = button.getName() == "Bypass";

    // Boxed housing: dark plate with cyber-clipped corners and a
    // brass edge, the button face recessed inside it. Same angle
    // language as the toggle box.
    g.setColour (ink.withAlpha (0.20f));
    g.fillPath (chamferPath (housing.translated (0.0f, 1.5f), 9.0f));
    juce::ColourGradient plate (juce::Colour (0xff4a4234), housing.getX(), housing.getY(),
                                juce::Colour (0xff211d16), housing.getRight(), housing.getBottom(),
                                false);
    g.setGradientFill (plate);
    g.fillPath (chamferPath (housing, 9.0f));
    g.setColour (brass.withAlpha (on ? 0.75f : 0.42f));
    g.strokePath (chamferPath (housing, 9.0f), juce::PathStrokeType (0.9f));

    auto r = housing.reduced (2.5f);
    juce::ColourGradient grad (juce::Colour (0xff2b2926), r.getX(), r.getY(),
                               juce::Colour (0xff131211), r.getX(), r.getBottom(),
                               false);
    g.setGradientFill (grad);
    g.fillPath (chamferPath (r, 7.0f));
    // Gloss: light pooling on the upper half of the button face.
    {
        juce::ColourGradient gloss (juce::Colours::white.withAlpha (0.13f),
                                    r.getX(), r.getY(),
                                    juce::Colours::white.withAlpha (0.0f),
                                    r.getX(), r.getCentreY(), false);
        g.saveState();
        g.reduceClipRegion (chamferPath (r, 7.0f));
        g.setGradientFill (gloss);
        g.fillRect (r.withHeight (r.getHeight() * 0.52f));
        g.restoreState();
    }
    g.setColour (on ? (danger ? crimson.withAlpha (0.75f) : brass.withAlpha (0.65f))
                    : ink.withAlpha (highlighted ? 0.40f : 0.22f));
    g.strokePath (chamferPath (r, 7.0f), juce::PathStrokeType (0.9f));

    // Relic node: a square void-dark socket with a glowing amber
    // core, the same node motif that runs down the gate pillars.
    auto socket = juce::Rectangle<float> (11.0f, 11.0f)
                      .withCentre ({ r.getX() + 15.0f, r.getCentreY() });
    g.setColour (display);
    g.fillRoundedRectangle (socket, 2.0f);
    g.setColour (brass.withAlpha (on ? 0.85f : 0.40f));
    g.drawRoundedRectangle (socket, 2.0f, 0.9f);
    auto core = socket.reduced (3.0f);
    if (on)
    {
        const auto glow = danger ? crimson : amber;
        g.setColour (glow.withAlpha (0.30f));
        g.fillEllipse (core.expanded (4.5f));
        g.setColour (glow.withAlpha (0.45f));
        g.fillEllipse (core.expanded (2.0f));
        g.setColour (danger ? crimson : amberHot);
        g.fillRoundedRectangle (core, 1.0f);
    }
    else
    {
        g.setColour (inkSoft.withAlpha (0.55f));
        g.fillRoundedRectangle (core, 1.0f);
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
    auto housing = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height)
                       .reduced (0.5f);
    g.setColour (ink.withAlpha (0.20f));
    g.fillPath (chamferPath (housing.translated (0.0f, 1.5f), 9.0f));
    juce::ColourGradient plate (juce::Colour (0xff4a4234), housing.getX(), housing.getY(),
                                juce::Colour (0xff211d16), housing.getRight(), housing.getBottom(),
                                false);
    g.setGradientFill (plate);
    g.fillPath (chamferPath (housing, 9.0f));
    g.setColour (brass.withAlpha (0.42f));
    g.strokePath (chamferPath (housing, 9.0f), juce::PathStrokeType (0.9f));

    auto r = housing.reduced (2.5f);
    juce::ColourGradient grad (juce::Colour (0xff2b2926), r.getX(), r.getY(),
                               juce::Colour (0xff131211), r.getX(), r.getBottom(),
                               false);
    g.setGradientFill (grad);
    g.fillPath (chamferPath (r, 7.0f));
    {
        juce::ColourGradient gloss (juce::Colours::white.withAlpha (0.13f),
                                    r.getX(), r.getY(),
                                    juce::Colours::white.withAlpha (0.0f),
                                    r.getX(), r.getCentreY(), false);
        g.saveState();
        g.reduceClipRegion (chamferPath (r, 7.0f));
        g.setGradientFill (gloss);
        g.fillRect (r.withHeight (r.getHeight() * 0.52f));
        g.restoreState();
    }
    g.setColour (box.hasKeyboardFocus (false) ? brass.withAlpha (0.8f) : brassLo.withAlpha (0.55f));
    g.strokePath (chamferPath (r, 7.0f), juce::PathStrokeType (0.9f));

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
    setResizeLimits (800, 496, 1440, 893);
    getConstrainer()->setFixedAspectRatio (960.0 / 595.0);
    setSize (960, 595);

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
                 "Zero-latency ADAA tanh ceiling at 0 dBFS. Unity gain on quiet material.");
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

    paintRedstoneCracks (g);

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

    {
        auto box = punch.getBounds().getUnion (bypass.getBounds())
                       .toFloat().expanded (10.0f, 10.0f);
        paintToggleBox (g, box);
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

void GlueMaidAudioProcessorEditor::paintRedstoneCracks (juce::Graphics& g)
{
    // Redstone cracks, after Gary's Brick Wall animated-glowing volume:
    // fine fractures in the temple stone with a molten red core. The
    // glow breathes slowly at idle and brightens and quickens with
    // gain-reduction activity, so the panel visibly works when the
    // compressor does. Subtle and premium: thin lines, soft halo,
    // kept to the stone margins so no control or label is crossed.
    const float gr01 = juce::jlimit (0.0f, 1.0f, grDisplayDb / 8.0f);
    const float breath = 0.5f + 0.5f * std::sin (pulsePhase);
    const float intensity = juce::jlimit (0.0f, 1.0f,
                                          0.18f + 0.30f * breath + 0.65f * gr01);
    const auto redCore = juce::Colour (0xffff3b1f);
    const auto redHot  = juce::Colour (0xffff7a2e);

    const float W = (float) getWidth();
    const float H = (float) getHeight();
    // Crack seeds on the stone margins: corners, header field, the
    // seam under the display, and the footer strip. Each crack walks
    // inward with seeded jitter and one branch, deterministic so the
    // fractures never crawl between frames.
    struct Seed { float x, y, dir, len; };
    const Seed seeds[] = {
        { 0.015f, 0.10f,  0.5f, 0.16f }, { 0.985f, 0.08f,  2.6f, 0.15f },
        { 0.020f, 0.92f, -0.4f, 0.17f }, { 0.980f, 0.94f,  3.5f, 0.16f },
        { 0.42f,  0.015f, 1.35f, 0.07f }, { 0.68f,  0.985f, -1.4f, 0.07f },
        { 0.012f, 0.55f,  0.15f, 0.10f }, { 0.988f, 0.52f,  3.0f, 0.10f },
        { 0.30f,  0.975f, -1.2f, 0.08f }, { 0.55f,  0.012f, 1.7f, 0.06f },
    };
    juce::Random rng (20261221);
    for (const auto& seed : seeds)
    {
        for (int branch = 0; branch < 2; ++branch)
        {
            float px = seed.x * W;
            float py = seed.y * H;
            float dir = seed.dir + (branch == 0 ? 0.0f
                                                : (rng.nextFloat() - 0.5f) * 1.1f);
            const float total = seed.len * W * 0.72f * (branch == 0 ? 1.0f : 0.5f);
            const int steps = 9;
            juce::Path crack;
            crack.startNewSubPath (px, py);
            for (int i = 0; i < steps; ++i)
            {
                dir += (rng.nextFloat() - 0.5f) * 0.6f;
                px += std::cos (dir) * total / (float) steps;
                py += std::sin (dir) * total / (float) steps * 0.62f;
                crack.lineTo (px, py);
                if (branch == 0 && i == steps / 2)
                {
                    // branch restarts from the midpoint next pass
                }
            }
            // Dark fracture shadow, red halo, molten core.
            g.setColour (ink.withAlpha (0.20f));
            g.strokePath (crack, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved,
                                                       juce::PathStrokeType::rounded));
            g.setColour (redCore.withAlpha (0.16f * intensity));
            g.strokePath (crack, juce::PathStrokeType (5.0f, juce::PathStrokeType::curved,
                                                       juce::PathStrokeType::rounded));
            g.setColour (redCore.withAlpha (0.38f * intensity));
            g.strokePath (crack, juce::PathStrokeType (2.4f, juce::PathStrokeType::curved,
                                                       juce::PathStrokeType::rounded));
            g.setColour (redHot.withAlpha (0.65f * intensity));
            g.strokePath (crack, juce::PathStrokeType (1.0f, juce::PathStrokeType::curved,
                                                       juce::PathStrokeType::rounded));
        }
    }
}

void GlueMaidAudioProcessorEditor::paintHeader (juce::Graphics& g)
{
    // Series identity is the boxed MAID wordmark itself, no figure.
    // Brass-framed dark plaque, cyber-chamfered like the toggle box,
    // holding GLUE in cream and MAID in amber over the series line.
    // Every Maid Audio plugin carries this same boxed wordmark,
    // only the first word changes: Glue, Mix, Bass, Chain, Multi.
    auto box = juce::Rectangle<float> (348.0f, 48.0f)
                   .withPosition ((float) headerBounds.getX(),
                                  (float) headerBounds.getCentreY() - 24.0f);
    g.setColour (ink.withAlpha (0.22f));
    g.fillPath (chamferPath (box.translated (0.0f, 2.0f), 12.0f));
    juce::ColourGradient frame (juce::Colour (0xfff2ddae), box.getX(), box.getY(),
                                brassLo, box.getRight(), box.getBottom(), false);
    frame.addColour (0.35, brassHi);
    frame.addColour (0.70, brass);
    g.setGradientFill (frame);
    g.fillPath (chamferPath (box, 12.0f));

    auto inset = box.reduced (3.0f);
    juce::ColourGradient plaque (juce::Colour (0xff2c2822), inset.getX(), inset.getY(),
                                 juce::Colour (0xff100e0c), inset.getX(), inset.getBottom(),
                                 false);
    g.setGradientFill (plaque);
    g.fillPath (chamferPath (inset, 10.0f));
    g.setColour (brassHi.withAlpha (0.45f));
    g.strokePath (chamferPath (inset, 10.0f), juce::PathStrokeType (0.8f));

    auto text = inset.reduced (16.0f, 5.0f);
    auto f = capsFont (23.0f);
    f.setExtraKerningFactor (0.18f);
    g.setFont (f);
    const float glueW = textWidth (f, "GLUE");
    auto titleRow = text.removeFromTop (26.0f);
    g.setColour (cream);
    g.drawText ("GLUE", titleRow.withWidth (glueW + 6.0f).toNearestInt(),
                juce::Justification::centredLeft);
    g.setColour (amber);
    g.drawText ("MAID",
                titleRow.withTrimmedLeft ((int) glueW + 2).toNearestInt(),
                juce::Justification::centredLeft);

    g.setColour (brassHi.withAlpha (0.9f));
    g.setFont (capsFont (8.5f));
    g.drawText ("MAID AUDIO SERIES  |  BUS GLUE COMPRESSOR",
                text.toNearestInt(), juce::Justification::centredLeft);

    // Void Relic signature in the header field: the gate lintel's
    // polished-gold sine inlay running to a diamond crest with an
    // amber glow core, warm-lit like the render.
    {
        const float yMid = (float) headerBounds.getCentreY();
        const float x0 = box.getRight() + 26.0f;
        const float x1 = (float) presetBox.getX() - 26.0f;
        if (x1 - x0 > 120.0f)
        {
            const float crestX = (x0 + x1) * 0.5f;
            for (int side = 0; side < 2; ++side)
            {
                const float sx = side == 0 ? x0 : crestX + 24.0f;
                const float ex = side == 0 ? crestX - 24.0f : x1;
                juce::Path inlay;
                const int steps = 64;
                for (int i = 0; i <= steps; ++i)
                {
                    const float t = (float) i / (float) steps;
                    const float px = sx + (ex - sx) * t;
                    const float py = yMid + std::sin (t * juce::MathConstants<float>::twoPi * 1.5f) * 7.0f;
                    if (i == 0) inlay.startNewSubPath (px, py);
                    else inlay.lineTo (px, py);
                }
                g.setColour (brassLo.withAlpha (0.35f));
                g.strokePath (inlay, juce::PathStrokeType (2.6f, juce::PathStrokeType::curved,
                                                           juce::PathStrokeType::rounded));
                g.setColour (brass.withAlpha (0.90f));
                g.strokePath (inlay, juce::PathStrokeType (1.5f, juce::PathStrokeType::curved,
                                                           juce::PathStrokeType::rounded));
            }
            // Diamond crest, gold frame, amber core, soft bloom.
            const float d = 13.0f;
            juce::Path diamond;
            diamond.startNewSubPath (crestX, yMid - d);
            diamond.lineTo (crestX + d, yMid);
            diamond.lineTo (crestX, yMid + d);
            diamond.lineTo (crestX - d, yMid);
            diamond.closeSubPath();
            g.setColour (amber.withAlpha (0.13f));
            g.fillEllipse (juce::Rectangle<float> (38.0f, 38.0f)
                               .withCentre ({ crestX, yMid }));
            juce::ColourGradient goldGrad (brassHi, crestX - d, yMid - d,
                                           brassLo, crestX + d, yMid + d, false);
            goldGrad.addColour (0.45, brass);
            g.setGradientFill (goldGrad);
            g.fillPath (diamond);
            juce::Path corePath;
            const float cd = 6.5f;
            corePath.startNewSubPath (crestX, yMid - cd);
            corePath.lineTo (crestX + cd, yMid);
            corePath.lineTo (crestX, yMid + cd);
            corePath.lineTo (crestX - cd, yMid);
            corePath.closeSubPath();
            g.setColour (amberHot);
            g.fillPath (corePath);
        }
    }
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
        juce::ColourGradient fillGrad (portal.withAlpha (0.50f), 0.0f, plot.getY(),
                                       portal.withAlpha (0.04f), 0.0f, plot.getBottom(),
                                       false);
        g.setGradientFill (fillGrad);
        g.fillPath (fill);
        // AmberGlow bloom: wide soft halo under a hot core line,
        // like the emissive sigil rings in the portal.
        g.setColour (amber.withAlpha (0.16f));
        g.strokePath (trace, juce::PathStrokeType (6.0f, juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));
        g.setColour (amber.withAlpha (0.35f));
        g.strokePath (trace, juce::PathStrokeType (3.2f, juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));
        g.setColour (amberHot);
        g.strokePath (trace, juce::PathStrokeType (1.6f, juce::PathStrokeType::curved,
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
    // Generous margins keep every box clear of the corner screws
    // (centred 20px from each edge, 10px across): no box edge comes
    // within 11px of a screw horizontally or 6px vertically.
    auto r = getLocalBounds().reduced (36, 30);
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

    // Triple-buffered coherent snapshot: all four readouts come from the
    // same audio block, never a torn mix.
    GlueMaidAudioProcessor::MeterFrame frame;
    if (audioProcessor.meters.acquire (frame))
    {
        inDb = toDb (frame.inRms);
        outDb = toDb (frame.outRms);
        crestVal = frame.crest;
        grDisplayDb = frame.grDb;
    }

    // Drain the SPSC block-rate GR stream and keep the peak since the
    // last tick, so short gain-reduction transients between UI frames
    // still register on the history trace.
    float grPeak = grDisplayDb;
    float grSample = 0.0f;
    while (audioProcessor.grHistoryQueue.pop (grSample))
        grPeak = std::max (grPeak, grSample);

    grHistory.pop_front();
    grHistory.push_back (grPeak);

    // Redstone pulse: slow breathing at idle, faster under gain
    // reduction. Full repaint at the 20 Hz timer rate; the stone is
    // cached, so this stays cheap.
    pulsePhase += 0.05f * (1.6f + 2.6f * juce::jlimit (0.0f, 1.0f, grPeak / 8.0f));
    repaint();
}
