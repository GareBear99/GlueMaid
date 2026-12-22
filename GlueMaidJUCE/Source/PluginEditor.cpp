#include "PluginEditor.h"

namespace
{
    // CARVE language: cream marble display, brass trim, black central
    // display, engraved ink labels, black hardware knobs.
    const juce::Colour marble   { 0xfff0ead9 };
    const juce::Colour marbleLo { 0xffe2d8c2 };
    const juce::Colour ink      { 0xff1c1a16 };
    const juce::Colour inkSoft  { 0xff57534a };
    const juce::Colour brass    { 0xffc9a227 };   // gold
    const juce::Colour brassHi  { 0xffe3c476 };   // polished gold highlight, toned down
    const juce::Colour brassLo  { 0xff8a6d1f };   // deep gold shadow
    const juce::Colour goldSpec { 0xffe9cf8a };   // gold specular, balanced not blown out
    const juce::Colour display  { 0xff0a0908 };
    const juce::Colour cream    { 0xfff5efdd };
    const juce::Colour amber    { 0xffe8a33d };
    const juce::Colour crimson  { 0xffb3232e };

    // The original gold, exactly: the same vertical gradient the
    // original display rim has always used (brassHi top, brass
    // through the middle, brassLo low, 0xff9a7a45 foot). Every
    // new gold element (glow halo, warm lit rim, dots) uses this
    // and nothing else, so the new colour's gold is the original
    // gold, not a flat or orange substitute.
    juce::ColourGradient originalGold (float top, float bottom,
                                       float alpha = 1.0f)
    {
        juce::ColourGradient gold (brassHi.withAlpha (alpha), 0.0f, top,
                                   brassLo.withAlpha (alpha), 0.0f, bottom,
                                   false);
        gold.addColour (0.08, brass.withAlpha (alpha));
        gold.addColour (0.45, brass.withAlpha (alpha));
        gold.addColour (0.85, brassLo.withAlpha (alpha));
        gold.addColour (1.0, juce::Colour (0xff9a7a45).withAlpha (alpha));
        return gold;
    }

    // Procedural marble, deterministic seed so the panel never
    // shifts. Cream Lite: cream base, mineral blotches, grey and
    // brass veins. Void Gold: near-black void, warm mineral
    // clouds, no baked veins (the cracks are live depth layers).
    juce::Image makeMarble (int w, int h, bool voidGold)
    {
        juce::Image img (juce::Image::ARGB, juce::jmax (2, w), juce::jmax (2, h), true);
        juce::Graphics g (img);
        juce::ColourGradient base (voidGold ? juce::Colour (0xff171310) : marble,
                                   0.0f, 0.0f,
                                   voidGold ? juce::Colour (0xff050404) : marbleLo,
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
            auto c = voidGold
                ? (rng.nextBool() ? juce::Colour (0xff3a2c1c)
                                  : juce::Colour (0xff241d16))
                      .withAlpha (0.10f + rng.nextFloat() * 0.14f)
                : (rng.nextBool() ? juce::Colour (0xffd8cdb2)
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
        if (! voidGold)
        {
            veins (14, juce::Colour (0xff8d8672), 0.08f, 0.9f);
            veins (7, juce::Colour (0xff6f6a5c), 0.07f, 0.6f);
            veins (5, brass, 0.16f, 0.8f);
        }

        // Gold finish gloss: polished-stone sheen as even top-light
        // falling vertically, plus a soft warm radial glow centred
        // above the panel. No diagonal band and no hard edge
        // anywhere, so the white finish stays clean and continuous.
        {
            const auto sheenTop = voidGold ? goldSpec.withAlpha (0.10f)
                                           : juce::Colours::white.withAlpha (0.22f);
            juce::ColourGradient sheen (sheenTop,
                                        0.0f, 0.0f,
                                        juce::Colours::white.withAlpha (0.0f),
                                        0.0f, (float) h * 0.55f, false);
            sheen.addColour (0.45, voidGold ? goldSpec.withAlpha (0.04f)
                                            : juce::Colours::white.withAlpha (0.07f));
            g.setGradientFill (sheen);
            g.fillAll();

            const float gx = (float) w * 0.5f;
            juce::ColourGradient glow (goldSpec.withAlpha (0.14f), gx, -h * 0.25f,
                                       goldSpec.withAlpha (0.0f), gx, (float) h * 0.75f,
                                       true);
            g.setGradientFill (glow);
            g.fillAll();

            // Faint warm gold wash low on the slab, grounding it.
            juce::ColourGradient wash (brass.withAlpha (0.0f), 0.0f, (float) h * 0.6f,
                                       brass.withAlpha (0.08f), 0.0f, (float) h, false);
            g.setGradientFill (wash);
            g.fillAll();
        }

        return img;
    }

    // VOID GOLD (third dot, finished theme Gary approved): the original
    // four depth layers of gold cracks GOING BY through the black
    // void at parallax speeds, wrapping around the panel. That
    // travelling-crack motion is the design and is kept exactly:
    // same layers, counts, speeds, directions and sway.
    // The only change is the zap: each crack keeps its original shape,
    // drawn with mitred frozen joints, and a slow electrical zap
    // travels ALONG the crack as a thin cream filament
    // over several seconds, its brightness fed slowly by the sound
    // energy. No nerves, no stubs, no jitter, no flash, no reach
    // gating -- the cracks never stop going by.
    // Gold is the original palette only (brass/brassHi/goldSpec).
    void paintVoidCracks (juce::Graphics& g, float w, float h,
                          float phase, float scale, float energy)
    {
        struct Layer { float depth, speed, alpha, width; int count; juce::uint32 seed; };
        const Layer layers[] = {
            { 0.25f,  3.0f, 0.05f, 0.45f, 10, 1101 },
            { 0.50f,  7.0f, 0.09f, 0.6f, 8, 2202 },
            { 0.75f, 13.0f, 0.14f, 0.8f, 6, 3303 },
            { 1.00f, 20.0f, 0.22f, 1.0f, 4, 4404 },
        };
        g.saveState();
        g.reduceClipRegion (juce::Rectangle<float> (8.0f, 8.0f, w - 16.0f, h - 16.0f)
                                .toNearestInt());
        for (const auto& layer : layers)
        {
            juce::Random rng ((juce::int64) layer.seed);
            // Parallax drift: near layers travel faster, down-right
            // through the void, wrapping around the panel.
            const float driftX = std::fmod (phase * layer.speed * scale, w);
            const float driftY = std::fmod (phase * layer.speed * 0.45f * scale, h);
            for (int i = 0; i < layer.count; ++i)
            {
                const float x0 = rng.nextFloat() * w;
                const float y0 = rng.nextFloat() * h;
                float dir = 0.5f + rng.nextFloat() * 1.1f;
                const int steps = 14 + rng.nextInt (22);
                const float seg = (7.0f + rng.nextFloat() * 13.0f)
                                  * (0.6f + layer.depth * 0.7f) * scale;
                const float breathe = 0.75f + 0.25f * std::sin (
                    phase * (0.5f + layer.depth) + (float) i * 1.7f);
                // Build once in crack-local space, then tile it at
                // wrapped offsets so travel never pops at an edge.
                juce::Path crack;
                std::vector<juce::Point<float>> pts;
                float px = 0.0f, py = 0.0f;
                crack.startNewSubPath (px, py);
                pts.push_back ({ px, py });
                float d = dir;
                juce::Random walk ((juce::int64) layer.seed * 31 + i);
                for (int step = 0; step < steps; ++step)
                {
                    // Original crack course, unchanged.
                    d += (walk.nextFloat() - 0.5f) * 0.85f;
                    px += std::cos (d) * seg;
                    py += std::sin (d) * seg;
                    crack.lineTo (px, py);
                    pts.push_back ({ px, py });
                    if (walk.nextFloat() < 0.16f) // branch crack
                    {
                        float bx = px, by = py, bd = d + (walk.nextBool() ? 0.8f : -0.8f);
                        crack.startNewSubPath (bx, by);
                        for (int b = 0; b < 5; ++b)
                        {
                            bd += (walk.nextFloat() - 0.5f) * 0.5f;
                            bx += std::cos (bd) * seg * 0.55f;
                            by += std::sin (bd) * seg * 0.55f;
                            crack.lineTo (bx, by);
                        }
                        crack.startNewSubPath (px, py);
                    }
                }
                const float sway = std::sin (phase * 0.35f + (float) i * 2.3f)
                                   * 6.0f * layer.depth * scale;
                // Slow zap: one bright pulse travelling the length
                // of this crack over ~6-8 seconds (near layers a
                // little quicker), each crack offset so they never
                // zap in unison. Sound energy only feeds its
                // brightness, slowly -- it never jumps or flashes.
                const float zapPeriod = 9.0f - layer.depth * 3.0f;
                float zapPos = std::fmod (phase / zapPeriod
                                          + (float) i * 0.37f
                                          + (float) layer.seed * 0.001f, 1.0f);
                if (zapPos < 0.0f) zapPos += 1.0f;
                const float zapFeed = (0.30f + 0.70f * energy)
                                      * (0.35f + 0.65f * layer.depth);
                for (int tx = -1; tx <= 1; ++tx)
                    for (int ty = -1; ty <= 1; ++ty)
                    {
                        const float ox = std::fmod (x0 + driftX + sway, w)
                                         + (float) tx * w - w * 0.5f;
                        const float oy = std::fmod (y0 + driftY, h)
                                         + (float) ty * h - h * 0.5f;
                        auto placed = crack;
                        placed.applyTransform (juce::AffineTransform::translation (ox, oy));
                        if (! placed.getBounds().intersects (
                                juce::Rectangle<float> (0.0f, 0.0f, w, h)))
                            continue;
                        // Depth shadow, glow, then the gold core.
                        g.setColour (juce::Colours::black.withAlpha (0.35f * layer.depth));
                        g.strokePath (placed, juce::PathStrokeType (
                            layer.width * scale * 1.6f, juce::PathStrokeType::curved,
                            juce::PathStrokeType::rounded),
                            juce::AffineTransform::translation (2.5f * layer.depth * scale,
                                                                3.5f * layer.depth * scale));
                        g.setColour (brass.withAlpha (layer.alpha * 0.18f * breathe));
                        g.strokePath (placed, juce::PathStrokeType (
                            layer.width * scale * 1.8f, juce::PathStrokeType::curved,
                            juce::PathStrokeType::rounded));
                        g.setColour ((layer.depth > 0.7f ? goldSpec : brassHi)
                                         .withAlpha (layer.alpha * breathe
                                                     * (0.9f + 0.35f * energy)));
                        // Mitred joints: frozen, not melted.
                        g.strokePath (placed, juce::PathStrokeType (
                            layer.width * scale, juce::PathStrokeType::mitered,
                            juce::PathStrokeType::butt));
                        // The slow zap itself: a soft gold halo and
                        // a thin cream filament, brightest where the
                        // travelling pulse currently sits on the crack.
                        if (pts.size() > 1)
                        {
                            for (size_t j = 0; j + 1 < pts.size(); ++j)
                            {
                                const float t = ((float) j + 0.5f)
                                                / (float) (pts.size() - 1);
                                float dist = std::abs (t - zapPos);
                                dist = std::min (dist, 1.0f - dist);
                                const float zap = std::exp (
                                    -(dist * dist) / (0.09f * 0.09f)) * zapFeed;
                                if (zap < 0.02f)
                                    continue;
                                const auto a = pts[j] + juce::Point<float> (ox, oy);
                                const auto b = pts[j + 1] + juce::Point<float> (ox, oy);
                                g.setColour (brassHi.withAlpha (
                                    juce::jmin (0.65f, zap * 0.60f)));
                                g.drawLine ({ a, b }, layer.width * scale * 3.2f);
                                g.setColour (cream.withAlpha (
                                    juce::jmin (0.92f, zap * 0.95f)));
                                g.drawLine ({ a, b },
                                            juce::jmax (0.4f * scale,
                                                        layer.width * scale * 0.6f));
                            }
                        }
                    }
            }
        }
        g.restoreState();
    }

    void paintScrew (juce::Graphics& g, juce::Point<float> c, float angle)
    {
        auto r = juce::Rectangle<float> (10.0f, 10.0f).withCentre (c);
        juce::ColourGradient grad (goldSpec, r.getX(), r.getY(),
                                   brassLo, r.getX(), r.getBottom(), false);
        grad.addColour (0.45, brassHi);
        grad.addColour (0.75, brass);
        g.setGradientFill (grad);
        g.fillEllipse (r);
        g.setColour (ink.withAlpha (0.28f));
        g.drawEllipse (r, 0.7f);
        const auto d = juce::Point<float> (std::cos (angle), std::sin (angle)) * 3.2f;
        g.setColour (ink.withAlpha (0.45f));
        g.drawLine ({ c - d, c + d }, 1.2f);
        // Gold specular comes from the gradient; no white dot.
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
    void paintHolster (juce::Graphics& g, juce::Rectangle<float> r, bool voidGold = false)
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
        g.setColour (voidGold ? brass.withAlpha (0.18f)
                              : juce::Colours::white.withAlpha (0.16f));
        g.drawHorizontalLine ((int) (r.getY() + 1.0f), r.getX() + 5.0f, r.getRight() - 5.0f);
        g.setColour (brass.withAlpha (0.65f));
        g.drawRoundedRectangle (r, 5.0f, 1.0f);
        g.setColour (cream.withAlpha (0.10f));
        g.drawRoundedRectangle (r.reduced (1.5f), 4.0f, 0.6f);
    }

    // Toggle box: the boxed plaque, repurposed. Brass-framed dark
    // box with cyber-chamfered corners holding the toggle stack.
    // No figure emblem; the header is wordmark only.
    void paintToggleBox (juce::Graphics& g, juce::Rectangle<float> r, bool voidGold = false)
    {
        g.setColour (ink.withAlpha (0.22f));
        g.fillPath (chamferPath (r.translated (0.0f, 2.0f), 12.0f));
        // Vertical gradient like the balanced rim: a diagonal from
        // goldSpec made the whole left edge read too bright.
        juce::ColourGradient frame (voidGold ? brass : brassHi, r.getX(), r.getY(),
                                    brassLo, r.getX(), r.getBottom(), false);
        frame.addColour (0.35, brass);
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
        g.setColour ((voidGold ? cream : ink).withAlpha (
            active ? (major ? (voidGold ? 0.55f : 0.50f) : (voidGold ? 0.32f : 0.30f)) : 0.18f));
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
    g.setColour (voidGold ? cream.withAlpha (0.14f) : ink.withAlpha (0.12f));
    g.strokePath (track, juce::PathStrokeType (2.6f, juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded));
    g.setColour (brass.withAlpha (active ? 1.0f : 0.35f));
    g.strokePath (value, juce::PathStrokeType (2.6f, juce::PathStrokeType::curved,
                                               juce::PathStrokeType::rounded));

    // Hardware body: brass bezel ring, black knurled cap, cream pointer.
    const float bezelR = arcR - 3.0f;
    auto bezel = juce::Rectangle<float> (bezelR * 2.0f, bezelR * 2.0f).withCentre (centre);
    // Metallic brass: multi-stop gradient, bright specular band
    // upper-left, deep shadow lower-right, faint bounce at the rim.
    // Vertical gradient: a diagonal from goldSpec made the upper-left
    // of every bezel read too bright against the balanced gold.
    juce::ColourGradient brassGrad (voidGold ? brass : brassHi, bezel.getX(), bezel.getY(),
                                    brassLo, bezel.getX(), bezel.getBottom(), false);
    brassGrad.addColour (0.28, voidGold ? brass : brassHi);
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

    const float capR = bezelR - 6.0f;   // thicker gold ring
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

    // Boxed housing: dark plate with cyber-clipped corners and a
    // brass edge, the button face recessed inside it. Same angle
    // language as the toggle box.
    g.setColour (ink.withAlpha (0.20f));
    g.fillPath (chamferPath (housing.translated (0.0f, 1.5f), 9.0f));
    juce::ColourGradient plate (juce::Colour (0xff4a4234), housing.getX(), housing.getY(),
                                juce::Colour (0xff211d16), housing.getX(), housing.getBottom(),
                                false);
    g.setGradientFill (plate);
    g.fillPath (chamferPath (housing, 9.0f));
    g.setColour (brass.withAlpha (on ? 0.95f : 0.60f));
    g.strokePath (chamferPath (housing, 9.0f), juce::PathStrokeType (0.9f));

    auto r = housing.reduced (2.5f);
    juce::ColourGradient grad (juce::Colour (0xff2b2926), r.getX(), r.getY(),
                               juce::Colour (0xff131211), r.getX(), r.getBottom(),
                               false);
    g.setGradientFill (grad);
    g.fillPath (chamferPath (r, 7.0f));
    // Gloss: light pooling on the upper half of the button face.
    {
        juce::ColourGradient gloss (voidGold ? brass.withAlpha (0.08f)
                                                     : juce::Colours::white.withAlpha (0.13f),
                                    r.getX(), r.getY(),
                                    juce::Colours::white.withAlpha (0.0f),
                                    r.getX(), r.getCentreY(), false);
        g.saveState();
        g.reduceClipRegion (chamferPath (r, 7.0f));
        g.setGradientFill (gloss);
        g.fillRect (r.withHeight (r.getHeight() * 0.52f));
        g.restoreState();
    }
    g.setColour (on ? brass.withAlpha (0.65f)
                    : ink.withAlpha (highlighted ? 0.40f : 0.22f));
    g.strokePath (chamferPath (r, 7.0f), juce::PathStrokeType (0.9f));

    auto led = juce::Rectangle<float> (6.0f, 6.0f)
                   .withCentre ({ r.getX() + 15.0f, r.getCentreY() });
    g.setColour (on ? amber : inkSoft);
    g.fillEllipse (led);
    if (on)
    {
        g.setColour (amber.withAlpha (0.28f));
        g.fillEllipse (led.expanded (3.0f));
    }

    g.setColour (on ? cream : juce::Colour (0xffb9b2a2));
    g.setFont (capsFont (11.0f * scale));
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
                                juce::Colour (0xff211d16), housing.getX(), housing.getBottom(),
                                false);
    g.setGradientFill (plate);
    g.fillPath (chamferPath (housing, 9.0f));
    g.setColour (brass.withAlpha (0.60f));
    g.strokePath (chamferPath (housing, 9.0f), juce::PathStrokeType (0.9f));

    auto r = housing.reduced (2.5f);
    juce::ColourGradient grad (juce::Colour (0xff2b2926), r.getX(), r.getY(),
                               juce::Colour (0xff131211), r.getX(), r.getBottom(),
                               false);
    g.setGradientFill (grad);
    g.fillPath (chamferPath (r, 7.0f));
    {
        juce::ColourGradient gloss (voidGold ? brass.withAlpha (0.08f)
                                                     : juce::Colours::white.withAlpha (0.13f),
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
        paintHolster (g, label.getLocalBounds().toFloat().reduced (0.5f), voidGold);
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
    return juce::Font (juce::FontOptions (12.5f * scale));
}

juce::Font GlueMaidLookAndFeel::getLabelFont (juce::Label&)
{
    return juce::Font (juce::FontOptions (12.0f * scale));
}

juce::Font GlueMaidLookAndFeel::getPopupMenuFont()
{
    return juce::Font (juce::FontOptions (13.5f * scale));
}

//==============================================================================
GlueMaidAudioProcessorEditor::GlueMaidAudioProcessorEditor (GlueMaidAudioProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p)
{
    // Reopen on the dot the user left selected (persisted in
    // plugin state); a fresh instance starts on matte white.
    selectedDot = audioProcessor.getEditorDot();
    lookAndFeel.voidGold = isVoidGold();
    setLookAndFeel (&lookAndFeel);
    setResizable (true, true);
    setResizeLimits (800, 521, 1440, 938);
    getConstrainer()->setFixedAspectRatio (960.0 / 625.0);
    setSize (960, 625);

    setupKnob (glue,   "Glue",   " %",
               "Macro: threshold, ratio and knee move together. More Glue, more cohesion.");
    setupKnob (scHp,   "SC HP",  " Hz",
               "Sidechain high-pass: keeps bass weight from pumping the detector.");
    setupKnob (mix,    "Mix",    " %",
               "Parallel blend. Pull back for New York style glue under the dry signal.");
    setupKnob (range,  "Range",  "",
               "Range: ceiling on main-path gain reduction. FULL is "
               "unlimited; pull it in to -6 dB and the glue can never "
               "reduce more than 6 dB, however hard it is driven. "
               "CRUSH underneath is not capped.");
    setupKnob (output, "Output", " dB",
               "Output trim after makeup, mix and before the clip ceiling.");

    // CRUSH first in the button stack, above Punch, Soft, Clip
    // and Smart Glue.
    setupToggle (crush,  "Crush",
                 "Crush: a parallel crushed path (lower threshold, "
                 "faster attack, firmer ratio) blended underneath the "
                 "main glue for density, transients preserved. With "
                 "Smart Glue on, the pattern adapts the blend.");
    setupToggle (punch,  "Punch",
                 "Slower attack and higher detector high-pass: transients and low end pass through.");
    setupToggle (soft,   "Soft",
                 "Wider knee, lower ratio, slower timing: gentler, vintage-leaning glue.");
    setupToggle (clip,   "Clip",
                 "Zero-latency ADAA tanh ceiling at 0 dBFS. Unity gain on quiet material.");
    setupToggle (feedback, "Feedback",
                 "Feedback: detector senses the post-gain-reduction "
                 "signal (SSL/API OLD topology) -- softer effective "
                 "ratio, program-dependent grab. Off is the approved "
                 "feedforward detector.");
    // Smart Glue replaces the old bypass button. Bypass itself is
    // a host command only (the DAW's own bypass), never a button
    // taking panel space from the sound.
    setupToggle (smartGlue, "Smart Glue",
                 "Smart Glue: reads the pattern the glue is reacting to "
                 "(crest, density, gain-reduction rhythm) and adapts the "
                 "glue to it -- steady, dense material glued firmer, "
                 "punchy, sparse material left alive. The pattern meter "
                 "below shows the classification.");
    smartGlue.onClick = [this] { repaint (patternBounds.expanded (4)); };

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
    aRange = std::make_unique<Attach> (apvts, GlueMaidAudioProcessor::IDs::range, range);
    aOut  = std::make_unique<Attach> (apvts, GlueMaidAudioProcessor::IDs::output, output);

    aCrush  = std::make_unique<BAttach> (apvts, GlueMaidAudioProcessor::IDs::crush, crush);
    aPunch  = std::make_unique<BAttach> (apvts, GlueMaidAudioProcessor::IDs::punch, punch);
    aSoft   = std::make_unique<BAttach> (apvts, GlueMaidAudioProcessor::IDs::soft, soft);
    aClip   = std::make_unique<BAttach> (apvts, GlueMaidAudioProcessor::IDs::clip, clip);
    aFeedback = std::make_unique<BAttach> (apvts, GlueMaidAudioProcessor::IDs::feedback, feedback);
    aSmartGlue = std::make_unique<BAttach> (apvts, GlueMaidAudioProcessor::IDs::smartGlue, smartGlue);

    // SliderAttachment installs its own ink formatter; restore ours.
    for (auto* s : { &glue, &scHp, &mix })
        s->textFromValueFunction = [] (double v) { return juce::String (v, 0); };
    output.textFromValueFunction = [] (double v) { return juce::String (v, 1); };
    range.textFromValueFunction = [] (double v)
    {
        return v <= -69.95 ? juce::String ("FULL")
                           : juce::String (v, 1) + " dB";
    };
    // Typed Range entry must round-trip what the box displays:
    // "FULL", "-6", "-6 dB" and "-6dB" all parse; a bare
    // positive magnitude ("6") means a 6 dB cap, matching how
    // the control is spoken about. Unparseable text keeps the
    // current value instead of jumping to 0 (no compression).
    range.valueFromTextFunction = [this] (const juce::String& text)
    {
        auto t = text.trim().toUpperCase()
                     .replace (juce::String::charToString (0x2212), "-");
        if (t == "FULL" || t == "FULL DB" || t.isEmpty())
            return t.isEmpty() ? range.getValue() : -70.0;
        if (t.endsWith ("DB"))
            t = t.dropLastCharacters (2).trim();
        if (! t.containsOnly ("0123456789.+-"))
            return range.getValue();
        double v = t.getDoubleValue();
        if (v > 0.0)
            v = -v;
        return juce::jlimit (-70.0, 0.0, v);
    };
    for (auto* s : { &glue, &scHp, &mix, &range, &output })
        s->updateText();

    grHistory.assign (240, 0.0f);
    // Drain display queues accumulated while no editor was open.
    // The SPSC rings drop new items when full, so without this
    // the reopened editor would generate its trace and pattern
    // from the OLDEST queued blocks -- history that is not
    // happening (audit 2026-12-21: 1024 stale GR blocks queued
    // at reopen after editor-closed playback).
    {
        GlueMaidAudioProcessor::GrBlock staleBlock;
        while (audioProcessor.grHistoryQueue.pop (staleBlock)) {}
        float staleSample = 0.0f;
        while (audioProcessor.spectrumQueue.pop (staleSample)) {}
    }
    spectrumLevelsDb.fill (-72.0f);
    spectrumPeaksDb.fill (-72.0f);
    spectrumPeakHold.fill (0);
    // The live equalizer is a Void Gold feature specifically.
    // The editor opens on the matte white dot, so the audio
    // thread is not asked to feed the spectrum ring until the
    // Void Gold third dot is selected; matte white and warm
    // show the clean gain-reduction trace with no bars.
    audioProcessor.spectrumDisplayWanted.store (isVoidGold(),
                                                std::memory_order_relaxed);
    startTimerHz (20);
}

GlueMaidAudioProcessorEditor::~GlueMaidAudioProcessorEditor()
{
    audioProcessor.spectrumDisplayWanted.store (false,
                                                std::memory_order_relaxed);
    setLookAndFeel (nullptr);
}

float GlueMaidAudioProcessorEditor::spectrumBandCentreHz (int band)
{
    // 56 log-spaced bands, 20 Hz to 20 kHz (three decades).
    const float t = ((float) band + 0.5f) / (float) spectrumBands;
    return 20.0f * std::pow (1000.0f, t);
}

void GlueMaidAudioProcessorEditor::updateSpectrum()
{
    // Drain the lock-free SPSC feed into the editor-side ring.
    float sample = 0.0f;
    int freshSamples = 0;
    while (audioProcessor.spectrumQueue.pop (sample))
    {
        ++freshSamples;
        spectrumRing[(size_t) spectrumRingWrite] = sample;
        spectrumRingWrite = (spectrumRingWrite + 1)
                            % (int) spectrumRing.size();
        spectrumRingCount = juce::jmin (spectrumRingCount + 1,
                                        (int) spectrumRing.size());
    }

    std::array<float, spectrumBands> targetDb;
    targetDb.fill (-72.0f);

    // No new audio since the last tick: a brief gap (host block
    // longer than the UI tick) holds the bars; only a sustained
    // gap (host stopped, over ~200 ms) decays to the floor,
    // exactly as silence does, instead of freezing at the last
    // sound forever. Decaying on every missed tick made the
    // bars dip and jump back alternately.
    if (freshSamples > 0)
        spectrumMissedTicks = 0;
    else if (++spectrumMissedTicks <= 4)
        targetDb = spectrumLevelsDb;
    if (freshSamples > 0 && spectrumRingCount >= spectrumFftSize)
    {
        // Latest 4096 output samples, Hann-windowed, FFT on this
        // editor timer thread -- never on the audio thread.
        const int start = (spectrumRingWrite - spectrumFftSize
                           + (int) spectrumRing.size())
                          % (int) spectrumRing.size();
        for (int i = 0; i < spectrumFftSize; ++i)
            spectrumFftData[(size_t) i] =
                spectrumRing[(size_t) ((start + i)
                                       % (int) spectrumRing.size())];
        std::fill (spectrumFftData.begin() + spectrumFftSize,
                   spectrumFftData.end(), 0.0f);
        spectrumWindow.multiplyWithWindowingTable (spectrumFftData.data(),
                                                   (size_t) spectrumFftSize);
        spectrumFft.performFrequencyOnlyForwardTransform (
            spectrumFftData.data());

        const float binHz = spectrumSampleRate / (float) spectrumFftSize;
        for (int band = 0; band < spectrumBands; ++band)
        {
            const float lo = 20.0f * std::pow (1000.0f,
                                 (float) band / (float) spectrumBands);
            const float hi = 20.0f * std::pow (1000.0f,
                                 (float) (band + 1) / (float) spectrumBands);
            // Bins whose centre frequency falls inside the band,
            // so neighbouring low bands never share the same bin
            // and a tone peaks in the band that contains it. A
            // band narrower than one bin takes its nearest bin.
            int binLo = juce::jmax (1, (int) std::ceil (lo / binHz));
            int binHi = juce::jmin (spectrumFftSize / 2 - 1,
                                    (int) std::floor (hi / binHz));
            if (binHi < binLo)
                binLo = binHi = juce::jlimit (1, spectrumFftSize / 2 - 1,
                    (int) std::round (spectrumBandCentreHz (band) / binHz));
            float peakMag = 0.0f;
            for (int bin = binLo; bin <= binHi; ++bin)
                peakMag = juce::jmax (peakMag,
                                      spectrumFftData[(size_t) bin]);
            // Bands narrower than one FFT bin (deep bass) take the
            // magnitude interpolated at the band centre, so every
            // bar is live and a tone peaks in its own band.
            {
                const float pos = spectrumBandCentreHz (band) / binHz;
                const int b0 = juce::jlimit (1, spectrumFftSize / 2 - 2,
                                             (int) std::floor (pos));
                const float frac = juce::jlimit (0.0f, 1.0f, pos - (float) b0);
                const float interp = spectrumFftData[(size_t) b0]
                    + frac * (spectrumFftData[(size_t) b0 + 1]
                              - spectrumFftData[(size_t) b0]);
                peakMag = juce::jmax (peakMag, interp);
            }
            // Hann coherent gain is 0.5, so a sine of amplitude A
            // peaks near A * N / 4 in the magnitude spectrum.
            const float amp = peakMag * 4.0f / (float) spectrumFftSize;
            targetDb[(size_t) band] = juce::jlimit (-72.0f, 3.0f,
                20.0f * std::log10 (std::max (amp, 1.0e-6f)));
        }
    }

    // Fast attack, slower release at the 20 Hz editor rate, with
    // peak caps that hold briefly then fall. Silence decays every
    // band to the -72 dB floor: no fake bars.
    for (int band = 0; band < spectrumBands; ++band)
    {
        float& level = spectrumLevelsDb[(size_t) band];
        const float target = targetDb[(size_t) band];
        level += (target > level ? 0.65f : 0.18f) * (target - level);
        float& peak = spectrumPeaksDb[(size_t) band];
        int& hold = spectrumPeakHold[(size_t) band];
        if (level >= peak)
        {
            peak = level;
            hold = 10; // ~0.5 s hold at 20 Hz
        }
        else if (hold > 0)
            --hold;
        else
            peak = juce::jmax (level, peak - 0.45f); // ~9 dB/s fall
    }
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
    const int boxW = (name == "Output" || name == "Range") ? 82 : (name == "SC HP" ? 74 : 66);
    s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, boxW, 22);
    s.setTextValueSuffix (suffix);
    const int decimals = (name == "Output" || name == "Range") ? 1 : 0;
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
    if (marbleCache.getWidth() != getWidth() || marbleCache.getHeight() != getHeight()
        || marbleCacheVoid != isVoidGold())
    {
        marbleCache = makeMarble (getWidth(), getHeight(), isVoidGold());
        marbleCacheVoid = isVoidGold();
    }
    g.drawImageAt (marbleCache, 0, 0);
    if (isVoidGold())
        paintVoidCracks (g, (float) getWidth(), (float) getHeight(),
                         voidPhase, uiScale, voidEnergy);

    // Brass trim frame, double rule, corner screws.
    // One soft bevelled edge, CARVE style, not a drawn triple outline.
    auto frame = getLocalBounds().toFloat().reduced (6.0f);
    g.setColour (ink.withAlpha (0.18f));
    g.drawRoundedRectangle (frame.translated (0.0f, 1.0f), 12.0f, 1.6f);
    // Metallic gold trim: vertical multi-stop gradient rule.
    {
        juce::ColourGradient goldRule (isVoidGold() ? brassHi : goldSpec, 0.0f, frame.getY(),
                                       brassLo, 0.0f, frame.getBottom(), false);
        goldRule.addColour (0.30, brassHi);
        goldRule.addColour (0.55, brass);
        goldRule.addColour (0.85, brassLo);
        g.setGradientFill (goldRule);
        g.drawRoundedRectangle (frame, 12.0f, 1.8f);
        g.setColour (brass.withAlpha (0.55f));
        g.drawRoundedRectangle (frame.reduced (3.0f), 10.0f, 0.8f);
    }

    const float screwInset = 20.0f * uiScale;
    paintScrew (g, { screwInset, screwInset }, 0.6f);
    paintScrew (g, { (float) getWidth() - screwInset, screwInset }, 2.1f);
    paintScrew (g, { screwInset, (float) getHeight() - screwInset }, 1.4f);
    paintScrew (g, { (float) getWidth() - screwInset,
                     (float) getHeight() - screwInset }, 2.8f);

    // Sculpted control field: a whisper of inset shading and
    // hairline group grooves, integrated into the marble.
    {
        auto field = knobRowBounds.toFloat().expanded (10.0f, 4.0f);
        g.setColour (isVoidGold() ? juce::Colours::black.withAlpha (0.12f)
                                  : juce::Colours::white.withAlpha (0.06f));
        g.fillRoundedRectangle (field, 12.0f);
        g.setColour (isVoidGold() ? brass.withAlpha (0.10f) : ink.withAlpha (0.06f));
        g.drawRoundedRectangle (field, 12.0f, 0.8f);
        g.setColour (isVoidGold() ? brass.withAlpha (0.22f) : ink.withAlpha (0.12f));
        // Separation line centred in the clear gap between the
        // OUTPUT dial's tick ring and the toggle box, so it can
        // never overlap the ticks at any size.
        const float tickEdge = (float) output.getBounds().getCentreX() + 64.0f * uiScale;
        const float boxEdge = (float) punch.getX() - 10.0f * uiScale;
        const float gx = (tickEdge + boxEdge) * 0.5f;
        // Stop at the button panel's foot so the line never crosses
        // the pattern meter row under it.
        g.drawVerticalLine ((int) gx, field.getY() + 14.0f,
                            (float) smartGlue.getBottom() + 4.0f * uiScale);
    }

    {
        auto box = crush.getBounds().getUnion (smartGlue.getBounds())
                       .toFloat().expanded (10.0f, 10.0f);
        paintToggleBox (g, box, isVoidGold());
    }

    paintHeader (g);
    paintDisplay (g);
    paintBackdropDots (g);
    paintPatternMeter (g);
    paintStats (g);
    paintKnobLabels (g);

    // Engraved footer, CARVE style.
    g.setColour (isVoidGold() ? brassHi.withAlpha (0.85f) : inkSoft);
    g.setFont (capsFont (9.5f * uiScale));
    g.drawText (
       #if defined (GLUEMAID_PLUS) && GLUEMAID_PLUS
                juce::String ("TIZWILDIN  |  GLUEMAID ")
                    + (selectedDot == 2 ? "VOID GOLD"
                       : selectedDot == 1 ? "GOLD PLATE" : "MATTE WHITE")
                    + "  1.0.0 ALPHA",
       #else
                "TIZWILDIN  |  GLUEMAID LITE  1.0.0 ALPHA",
       #endif
                getLocalBounds().removeFromBottom ((int) (22.0f * uiScale)),
                juce::Justification::centred);

    // Host-command bypass has no button, but if the DAW bypasses
    // the plugin the panel still says so honestly.
    if (audioProcessor.apvts.getRawParameterValue (
            GlueMaidAudioProcessor::IDs::bypass)->load() > 0.5f)
    {
        // Dim with black, never cream marble: a cream wash turns
        // the black display flat grey and reads as broken rendering.
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillRect (getLocalBounds().withTrimmedTop (headerBounds.getBottom()));
        g.setColour (crimson);
        g.setFont (capsFont (13.0f * uiScale));
        g.drawText ("HOST BYPASS",
                    juce::Rectangle<int> (0, headerBounds.getBottom(),
                                          getWidth(), (int) (18.0f * uiScale)),
                    juce::Justification::centred);
    }
}

void GlueMaidAudioProcessorEditor::paintHeader (juce::Graphics& g)
{
    // Series identity is the boxed MAID wordmark itself, no figure.
    // Brass-framed dark plaque, cyber-chamfered like the toggle box,
    // holding GLUE in cream and MAID in amber over the series line.
    // Every Maid Audio plugin carries this same boxed wordmark,
    // only the first word changes: Glue, Mix, Bass, Chain, Multi.
    auto box = juce::Rectangle<float> (362.0f * uiScale, 56.0f * uiScale)
                   .withPosition ((float) headerBounds.getX(),
                                  (float) headerBounds.getCentreY() - 28.0f * uiScale);
    g.setColour (ink.withAlpha (0.22f));
    g.fillPath (chamferPath (box.translated (0.0f, 2.0f), 12.0f));
    // Vertical gradient, same balanced treatment as the toggle box:
    // a diagonal from goldSpec made the left edge too bright.
    juce::ColourGradient frame (isVoidGold() ? brass : brassHi, box.getX(), box.getY(),
                                brassLo, box.getX(), box.getBottom(), false);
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

    auto text = inset.reduced (16.0f * uiScale, 6.0f * uiScale);
    auto f = capsFont (24.5f * uiScale);
    f.setExtraKerningFactor (0.18f);
    g.setFont (f);
    const float glueW = textWidth (f, "GLUE");
    auto titleRow = text.removeFromTop (30.0f * uiScale);
    g.setColour (cream);
    g.drawText ("GLUE", titleRow.withWidth (glueW + 6.0f).toNearestInt(),
                juce::Justification::centredLeft);
    g.setColour (amber);
    g.drawText ("MAID",
                titleRow.withTrimmedLeft ((int) glueW + 2).toNearestInt(),
                juce::Justification::centredLeft);
    // Edition spot next to the title (Gary, 2026-12-21). Lite:
    // LITE in translucent grey, smaller than the wordmark and
    // never competing with the gold, readable on the dark plaque
    // in all three colours. Full/Plus version: the active theme
    // words occupy that same spot instead, in the original gold,
    // with no LITE word -- MATTE WHITE on the first dot, GOLD
    // PLATE on the second (the planned full gold plate treatment;
    // the words are ready, the plate visual is not built yet),
    // VOID GOLD on the third. The switch is the
    // GLUEMAID_PLUS build flag (CMake option, default OFF); it
    // changes only this title spot today and must not ship as a
    // Plus build until the real Plus features exist
    // (docs/ROADMAP.md).
    {
        const float maidW = textWidth (f, "MAID");
        auto editionFont = capsFont (14.5f * uiScale);
        editionFont.setExtraKerningFactor (0.24f);
        g.setFont (editionFont);
       #if defined (GLUEMAID_PLUS) && GLUEMAID_PLUS
        g.setColour (amber);
        const char* editionWord = selectedDot == 2 ? "VOID GOLD"
                                : selectedDot == 1 ? "GOLD PLATE"
                                                   : "MATTE WHITE";
       #else
        g.setColour (juce::Colour (0xffc9c9c9).withAlpha (0.62f));
        const char* editionWord = "LITE";
       #endif
        auto editionRow = titleRow.withTrimmedLeft (
                              (int) (glueW + maidW + 16.0f * uiScale))
                              .withTrimmedTop ((int) (7.0f * uiScale));
        g.drawText (editionWord, editionRow.toNearestInt(),
                    juce::Justification::centredLeft);
    }

    g.setColour (brassHi.withAlpha (0.9f));
    g.setFont (capsFont (9.0f * uiScale));
    g.drawText ("MAID AUDIO SERIES  |  BUS GLUE COMPRESSOR",
                text.toNearestInt(), juce::Justification::centredLeft);
}

void GlueMaidAudioProcessorEditor::paintDisplay (juce::Graphics& g)
{
    auto r = displayBounds.toFloat();

    // Exact deep-GR glow (reference still): gold backlight halo
    // spilling just past the rim, breathing on the 3.2 s pulse,
    // shining on hover, stronger as gain reduction deepens.
    // Cream Lite dots only; Void Gold has its own backdrop.
    if (! isVoidGold())
    {
        const float pulse = 0.52f + 0.36f * (0.5f + 0.5f * std::sin (glowPulse));
        const float strength = pulse * (0.55f + 0.75f * glowHeat
                                        + (displayHovered ? 0.65f : 0.0f));
        for (int i = 6; i >= 1; --i)
        {
            const float a = juce::jlimit (0.0f, 1.0f,
                                strength * (float) (7 - i) * 6.0f / 255.0f);
            g.setGradientFill (originalGold (r.getY(), r.getBottom(), a));
            g.fillRoundedRectangle (r.expanded ((float) i * 3.0f * uiScale),
                                    14.0f * uiScale);
        }
    }

    // Tapered gold gloss rim around the main visualization: a
    // slim machined bezel, a touch deeper along the top edge
    // (7px), narrowing down the sides (4px) and finishing fine
    // at the bottom (3px). The gradient starts at the mid gold,
    // not the specular, so the top face reads as brushed gold
    // rather than a thick bright band; only a whisper of gloss
    // sits on it.
    auto rim = juce::Rectangle<float> (r.getX() - 4.0f, r.getY() - 7.0f,
                                       r.getWidth() + 8.0f,
                                       r.getHeight() + 10.0f);
    g.setColour (ink.withAlpha (0.14f));
    g.fillRoundedRectangle (rim.translated (0.0f, 2.0f), 13.0f);
    {
        if (isVoidGold())
        {
            juce::ColourGradient goldRim (brass, 0.0f, rim.getY(),
                                          brassLo, 0.0f, rim.getBottom(), false);
            goldRim.addColour (0.08, brass);
            goldRim.addColour (0.45, brass);
            goldRim.addColour (0.85, brassLo);
            goldRim.addColour (1.0, juce::Colour (0xff9a7a45));
            g.setGradientFill (goldRim);
        }
        else
            g.setGradientFill (originalGold (rim.getY(), rim.getBottom()));
        g.fillRoundedRectangle (rim, 13.0f);
    }
    // Faint gloss on the top face only, gone before the glass.
    {
        juce::ColourGradient gloss (isVoidGold() ? brass.withAlpha (0.07f)
                                                 : juce::Colours::white.withAlpha (0.12f),
                                    0.0f, rim.getY(),
                                    juce::Colours::white.withAlpha (0.0f),
                                    0.0f, r.getY(), false);
        g.saveState();
        juce::Path clip; clip.addRoundedRectangle (rim, 13.0f);
        g.reduceClipRegion (clip);
        g.setGradientFill (gloss);
        g.fillRect (rim.withHeight (7.0f));
        g.restoreState();
    }
    g.setColour (brassLo.withAlpha (0.45f));
    g.drawRoundedRectangle (rim, 13.0f, 0.8f);
    g.setColour (goldSpec.withAlpha (0.28f));
    g.drawRoundedRectangle (rim.reduced (1.2f), 11.8f, 0.6f);

    // Glass set into the rim, with a fine gold inner edge.
    g.setColour (ink.withAlpha (0.35f));
    g.fillRoundedRectangle (r.translated (0.0f, 1.0f), 10.0f);
    g.setColour (display);
    g.fillRoundedRectangle (r, 10.0f);

    // Exact deep-GR heating inside the glass, warm dot only:
    // dark glass tinted warm brown, strongest at the top, tan
    // fill/trace untouched (drawn after this), gold lit rim
    // around the glass. Matte white dot: glass stays properly black.
    if (selectedDot == 1)
    {
        g.saveState();
        juce::Path glassClip; glassClip.addRoundedRectangle (r, 10.0f);
        g.reduceClipRegion (glassClip);
        const float heat = juce::jlimit (0.0f, 1.0f,
                              0.25f + 0.75f * glowHeat
                              + (displayHovered ? 0.20f : 0.0f));
        juce::ColourGradient tint (juce::Colour (0xff281408).withAlpha (0.85f * heat),
                                   0.0f, r.getY(),
                                   juce::Colour (0xff170b05).withAlpha (0.85f * heat),
                                   0.0f, r.getBottom(), false);
        g.setGradientFill (tint);
        g.fillRect (r);
        g.restoreState();

        // Gold lit rim, exact preview strokes scaled by heat,
        // in the original gold gradient (not flat brassHi, which
        // read as a different, paler gold on the warm colour).
        const float rimHeat = 0.35f + 0.65f * glowHeat;
        for (auto [w, a] : { std::pair { 7.0f, 70.0f },
                             std::pair { 5.0f, 120.0f },
                             std::pair { 3.0f, 230.0f } })
        {
            const float alpha = juce::jlimit (0.0f, 1.0f,
                                              a / 255.0f * rimHeat);
            g.setGradientFill (originalGold (r.getY(), r.getBottom(), alpha));
            g.drawRoundedRectangle (r.expanded (1.0f), 11.0f, w * uiScale);
        }
    }

    g.setColour (brassHi.withAlpha (0.45f));
    g.drawRoundedRectangle (r, 10.0f, 0.9f);
    g.setColour (brassHi.withAlpha (0.22f));
    g.drawRoundedRectangle (r.reduced (2.5f), 8.5f, 0.7f);
    // Glass gloss: even top-light pooling, fading vertically.
    {
        juce::ColourGradient glass (isVoidGold() ? brass.withAlpha (0.05f)
                                                 : juce::Colours::white.withAlpha (0.10f),
                                    0.0f, r.getY(),
                                    juce::Colours::white.withAlpha (0.0f),
                                    0.0f, r.getY() + r.getHeight() * 0.38f, false);
        g.saveState();
        juce::Path clip; clip.addRoundedRectangle (r, 10.0f);
        g.reduceClipRegion (clip);
        g.setGradientFill (glass);
        g.fillRect (r.withHeight (r.getHeight() * 0.38f));
        g.restoreState();
    }

    auto plot = r.reduced (14.0f, 10.0f).withTrimmedLeft (30.0f).withTrimmedTop (20.0f).withTrimmedBottom (46.0f);
    const float maxGr = 12.0f;
    auto yFor = [&] (float grDb)
    {
        return plot.getY() + plot.getHeight()
               * juce::jlimit (0.0f, 1.0f, grDb / maxGr);
    };

    g.setFont (juce::Font (juce::FontOptions (9.0f * uiScale)));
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

    // Live spectrum equalizer behind the gain-reduction trace,
    // Void Gold specifically: 56 log-frequency bars of the real
    // output audio in the original gold, clipped to the plot so
    // the trace, labels and readouts stay fully legible above
    // it. Level maps -72 dBFS at the plot foot to 0 dBFS at the
    // plot top. Matte white and warm never paint the bars; they
    // keep the clean gain-reduction trace exactly as before.
    if (isVoidGold())
    {
        g.saveState();
        juce::Path plotClip;
        plotClip.addRoundedRectangle (r, 10.0f);
        g.reduceClipRegion (plotClip);
        const float slotW = plot.getWidth() / (float) spectrumBands;
        const float barW = juce::jmax (2.0f, slotW * 0.62f);
        auto yForDb = [&] (float db)
        {
            const float t = juce::jlimit (0.0f, 1.0f, (db + 72.0f) / 72.0f);
            return plot.getBottom() - t * plot.getHeight();
        };
        for (int band = 0; band < spectrumBands; ++band)
        {
            const float cx = plot.getX() + slotW * ((float) band + 0.5f);
            const float top = yForDb (spectrumLevelsDb[(size_t) band]);
            if (top < plot.getBottom() - 1.0f)
            {
                juce::Rectangle<float> bar (cx - barW * 0.5f, top,
                                            barW, plot.getBottom() - top);
                g.setGradientFill (originalGold (plot.getY(),
                                                 plot.getBottom(), 0.34f));
                g.fillRoundedRectangle (bar, 1.5f * uiScale);
                g.setColour (brassHi.withAlpha (0.38f));
                g.fillRect (bar.withHeight (juce::jmin (2.0f, bar.getHeight())));
            }
            const float peakY = yForDb (spectrumPeaksDb[(size_t) band]);
            if (peakY < plot.getBottom() - 1.0f)
            {
                g.setColour (amber.withAlpha (0.55f));
                g.fillRect (juce::Rectangle<float> (cx - barW * 0.5f, peakY,
                                                    barW, 1.6f * uiScale));
            }
        }
        g.restoreState();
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
        juce::ColourGradient fillGrad (amber.withAlpha (0.30f), 0.0f, plot.getY(),
                                       amber.withAlpha (0.04f), 0.0f, plot.getBottom(),
                                       false);
        g.setGradientFill (fillGrad);
        g.fillPath (fill);
        g.setColour (amber);
        g.strokePath (trace, juce::PathStrokeType (1.8f, juce::PathStrokeType::curved,
                                                   juce::PathStrokeType::rounded));
    }

    g.setColour (brassHi.withAlpha (0.9f));
    g.setFont (capsFont (9.5f * uiScale));
    g.drawText ("GAIN REDUCTION",
                juce::Rectangle<float> (plot.getX(), r.getY() + 6.0f, 200.0f, 13.0f)
                    .toNearestInt(),
                juce::Justification::centredLeft);

    // GR number in its own holster, sized to the widest reading
    // ("-12.0 dB") plus padding so it never clips or swims.
    const auto grFont = juce::Font (juce::FontOptions (15.0f * uiScale, juce::Font::bold));
    const float grBoxW = textWidth (grFont, "-12.0 dB") + 20.0f;
    auto grBox = juce::Rectangle<float> (grBoxW, 24.0f * uiScale)
                     .withRightX (r.getRight() - 10.0f)
                     .withY (r.getY() + 7.0f);
    paintHolster (g, grBox, isVoidGold());
    g.setColour (grDisplayDb > 0.05f ? amber : juce::Colour (0xff8f8878));
    g.setFont (grFont);
    g.drawText ((grDisplayDb > 0.05f ? "-" : "") + juce::String (grDisplayDb, 1) + " dB",
                grBox.toNearestInt(), juce::Justification::centred);

}

juce::Rectangle<float> GlueMaidAudioProcessorEditor::backdropDotBounds (int dot) const
{
    // Under the visualizer's left corner, in the existing gap, in
    // order: matte white circle first, warm circle second, Void Gold
    // third. Shifted 6 units left when Range became the fifth
    // knob, so the third dot's selection ring clears the GLUE
    // label; order, size and height are unchanged.
    const float d = 11.0f * uiScale;
    const float cx = (float) displayBounds.getX()
                     + (2.0f + 20.0f * (float) dot) * uiScale;
    const float cy = (float) displayBounds.getBottom() + 18.0f * uiScale;
    return { cx - d * 0.5f, cy - d * 0.5f, d, d };
}

void GlueMaidAudioProcessorEditor::paintBackdropDots (juce::Graphics& g)
{
    for (int i = 0; i < 3; ++i)
    {
        const bool selected = i == selectedDot;
        auto dot = backdropDotBounds (i);
        // Selection follows dot order exactly: the selected dot,
        // whichever of the three it is, is ringed in the original
        // gold. Gold, never orange.
        if (selected)
        {
            auto ring = dot.expanded (3.0f * uiScale);
            g.setGradientFill (originalGold (ring.getY(), ring.getBottom()));
            g.drawEllipse (ring, 2.0f * uiScale);
        }
        if (i == 0)
        {
            // First dot: matte white with a soft 3D dome, warm
            // like the gold button colour but white -- cream
            // highlight upper-left, warm stone shadow lower-right,
            // no gloss shine. It is the Lite face's own colour.
            g.setColour (ink.withAlpha (0.28f));
            g.fillEllipse (dot.translated (0.0f, 1.0f * uiScale));
            juce::ColourGradient dome (juce::Colour (0xfffffbf2),
                                       dot.getX(), dot.getY(),
                                       juce::Colour (0xffc9ae7d),
                                       dot.getRight(), dot.getBottom(), false);
            dome.addColour (0.45, juce::Colour (0xfff5efdd));
            dome.addColour (0.80, juce::Colour (0xffdec9a0));
            g.setGradientFill (dome);
            g.fillEllipse (dot);
            // Soft top light pooling, matte: a faint warm-white
            // cap, never a specular dot.
            g.saveState();
            juce::Path clip; clip.addEllipse (dot);
            g.reduceClipRegion (clip);
            juce::ColourGradient cap (juce::Colours::white.withAlpha (0.55f),
                                      0.0f, dot.getY(),
                                      juce::Colours::white.withAlpha (0.0f),
                                      0.0f, dot.getCentreY(), false);
            g.setGradientFill (cap);
            g.fillRect (dot.withHeight (dot.getHeight() * 0.55f));
            // Warm stone shadow gathering at the foot of the dome.
            juce::ColourGradient foot (juce::Colour (0xff8a6d1f).withAlpha (0.0f),
                                       0.0f, dot.getCentreY(),
                                       juce::Colour (0xff8a6d1f).withAlpha (0.35f),
                                       0.0f, dot.getBottom(), false);
            g.setGradientFill (foot);
            g.fillRect (dot.withTrimmedTop (dot.getHeight() * 0.5f));
            g.restoreState();
        }
        else if (i == 1)
        {
            g.setGradientFill (originalGold (dot.getY(), dot.getBottom()));
            g.fillEllipse (dot);
        }
        else
        {
            g.setColour (juce::Colour (0xff0d0b09));
            g.fillEllipse (dot);
        }
        if (i == 2)
        {
            // Void Gold dot: a gold crack frozen across the black.
            g.saveState();
            juce::Path clip; clip.addEllipse (dot);
            g.reduceClipRegion (clip);
            g.setColour (brassHi.withAlpha (0.95f));
            const auto c = dot.getCentre();
            const float u = uiScale;
            juce::Path crack;
            crack.startNewSubPath (c.x - 4.5f * u, c.y + 3.5f * u);
            crack.lineTo (c.x - 1.0f * u, c.y + 0.5f * u);
            crack.lineTo (c.x + 1.5f * u, c.y + 2.0f * u);
            crack.lineTo (c.x + 4.5f * u, c.y - 3.5f * u);
            g.strokePath (crack, juce::PathStrokeType (1.1f * u,
                                                       juce::PathStrokeType::mitered,
                                                       juce::PathStrokeType::butt));
            g.restoreState();
        }
        g.setColour (selected ? brassLo
                              : brassLo.withAlpha (hoveredDot == i ? 1.0f : 0.55f));
        g.drawEllipse (dot, 1.0f * uiScale);
    }
}

void GlueMaidAudioProcessorEditor::mouseDown (const juce::MouseEvent& e)
{
    for (int i = 0; i < 3; ++i)
        if (backdropDotBounds (i).expanded (4.0f * uiScale).contains (e.position))
        {
            selectedDot = i;
            audioProcessor.setEditorDot (i);
            lookAndFeel.voidGold = isVoidGold();
            // The live equalizer belongs to Void Gold only. Feed
            // and analysis start when the third dot is selected
            // and stop on matte white or warm; stale display
            // samples and bars are cleared on every switch so a
            // previous theme can never leak into the next one.
            audioProcessor.spectrumDisplayWanted.store (isVoidGold(),
                                                        std::memory_order_relaxed);
            float staleSample = 0.0f;
            while (audioProcessor.spectrumQueue.pop (staleSample))
            {
            }
            spectrumRingWrite = 0;
            spectrumRingCount = 0;
            spectrumLevelsDb.fill (-72.0f);
            spectrumPeaksDb.fill (-72.0f);
            spectrumPeakHold.fill (0);
            spectrumMissedTicks = 0;
            repaint();
            return;
        }
}

void GlueMaidAudioProcessorEditor::mouseMove (const juce::MouseEvent& e)
{
    const bool overDisplay = displayBounds.toFloat().contains (e.position);
    int dot = -1;
    for (int i = 0; i < 3; ++i)
        if (backdropDotBounds (i).expanded (4.0f * uiScale).contains (e.position))
            dot = i;
    if (overDisplay != displayHovered || dot != hoveredDot)
    {
        displayHovered = overDisplay;
        hoveredDot = dot;
        setMouseCursor (dot >= 0 ? juce::MouseCursor::PointingHandCursor
                                 : juce::MouseCursor::NormalCursor);
        repaint (displayBounds.expanded (22));
    }
}

void GlueMaidAudioProcessorEditor::mouseExit (const juce::MouseEvent&)
{
    displayHovered = false;
    hoveredDot = -1;
    repaint (displayBounds.expanded (22));
}

// Pattern analyzer: why the glue reacts the way it does. Bars are
// the real gain-reduction pattern of the last ~4.5 seconds (18 bins,
// peak per bin). With Smart Glue on, the meter also classifies
// that pattern from crest factor, transient density and the
// regularity (autocorrelation) of the gain-reduction rhythm --
// the same pattern Smart Glue adapts the DSP to in the
// processor, so the meter shows why the glue is reacting as it
// is. Smart Glue off is the plain pattern and the plain glue.
void GlueMaidAudioProcessorEditor::updatePatternAnalysis()
{
    const int n = (int) grHistory.size();
    if (n < 40)
        return;

    // Transient density: sharp gain-reduction rises in the last
    // 5 seconds (100 ticks at 20 Hz).
    int rises = 0;
    float mean = 0.0f;
    for (int i = n - 100; i < n; ++i)
    {
        mean += grHistory[(size_t) i];
        if (i > n - 100 && grHistory[(size_t) i] - grHistory[(size_t) i - 1] > 0.35f)
            ++rises;
    }
    mean /= 100.0f;
    patternActivity = juce::jlimit (0.0f, 1.0f, (float) rises / 10.0f);

    // Regularity: strongest autocorrelation of the demeaned GR
    // rhythm at musical lags (0.25-2 s), normalised 0..1.
    float energy = 0.0f;
    for (int i = n - 160; i < n; ++i)
    {
        const float d = grHistory[(size_t) i] - mean;
        energy += d * d;
    }
    float best = 0.0f;
    if (energy > 1.0e-4f)
        for (int lag = 5; lag <= 40; ++lag)
        {
            float acc = 0.0f;
            for (int i = n - 160 + lag; i < n; ++i)
                acc += (grHistory[(size_t) i] - mean)
                     * (grHistory[(size_t) i - lag] - mean);
            best = std::max (best, acc / energy);
        }
    patternRegularity = juce::jlimit (0.0f, 1.0f, best);

    // Classification with hysteresis, audited 2026-12-21. The
    // original thresholds hindered in three measured ways:
    // PUNCHY required crest above 4, which real punchy material
    // (crest estimate ~2.4) never reached; sparse material
    // flickered STEADY/SILENT in every gap between notes; and
    // SPARSE was unreachable while note onsets kept transient
    // density high. Now SILENT requires two sustained seconds
    // below -50 dB, PUNCHY uses the measured feature region
    // (high transient density, regular rhythm, crest above
    // 2.2, not already dense), SPARSE reads the smoothed
    // quiet-time share, and any new label must persist for
    // eight ticks (0.4 s) before it replaces the old one, so
    // the meter never flickers or oscillates on changing
    // material. The DSP steering itself is continuous and
    // smoothed in the processor; this only steadies the label.
    patternSilentTicks = inDb < -50.0f ? patternSilentTicks + 1 : 0;
    patternQuietFraction += 0.02f * ((inDb < -40.0f ? 1.0f : 0.0f)
                                     - patternQuietFraction);

    juce::String candidate;
    if (patternSilentTicks >= 40)
        candidate = "SILENT";
    else if (grAvgDisplayDb > 4.0f)
        candidate = "DENSE";
    else if (patternActivity >= 0.8f && patternRegularity >= 0.65f
             && crestVal >= 2.2f)
        candidate = "PUNCHY";
    else if (patternQuietFraction > 0.35f
             || (patternActivity < 0.12f && crestVal < 3.0f))
        candidate = "SPARSE";
    else
        candidate = "STEADY";

    if (candidate == patternClass)
    {
        patternCandidate.clear();
        patternCandidateTicks = 0;
    }
    else if (candidate == patternCandidate)
    {
        if (++patternCandidateTicks >= 8)
        {
            patternClass = candidate;
            patternCandidate.clear();
            patternCandidateTicks = 0;
        }
    }
    else
    {
        patternCandidate = candidate;
        patternCandidateTicks = 1;
    }
}

void GlueMaidAudioProcessorEditor::paintPatternMeter (juce::Graphics& g)
{
    auto r = patternBounds.toFloat();
    if (r.isEmpty())
        return;
    paintHolster (g, r, isVoidGold());

    const bool smart = smartGlue.getToggleState();
    const auto grey = juce::Colour (0xff8f8f8f);
    auto inner = r.reduced (6.0f * uiScale, 3.0f * uiScale);
    auto labelRow = inner.removeFromTop (9.0f * uiScale);
    g.setColour (smart ? brassHi.withAlpha (0.9f) : grey.withAlpha (0.75f));
    g.setFont (capsFont (7.5f * uiScale));
    g.drawText ("PATTERN", labelRow.toNearestInt(),
                juce::Justification::centredLeft);
    // Smart Glue off: the analyzer is not steering anything, so
    // the meter greys out and reads N/A instead of a live class.
    g.setColour (smart ? amber : grey.withAlpha (0.85f));
    g.drawText (smart ? patternClass : "N/A", labelRow.toNearestInt(),
                juce::Justification::centredRight);

    // 18 pattern bars playing like a proper equalizer: genuine
    // gain-reduction history over the last ~4.5 seconds, gold
    // heating with depth. Each bar blends its bin's mean depth
    // with its peak (65/35) on a fixed 2-8.5 dB display window,
    // so the heights dance visibly with the real pattern and
    // dense material no longer saturates every bar to full
    // height the way the old peak-only scaling did. No
    // auto-normalisation: silence stays low and deeper glue
    // honestly reads taller. Smart
    // Glue on adds a regularity tick under the bars (how
    // metronomic the pattern is); Smart Glue off greys the
    // same genuine bars and reads N/A.
    const int bins = 18;
    const int span = juce::jmin ((int) grHistory.size(), 90);
    const float barAreaH = inner.getHeight() - (smart ? 4.0f * uiScale : 0.0f);
    const float bw = inner.getWidth() / (float) bins;
    for (int b = 0; b < bins; ++b)
    {
        const int start = (int) grHistory.size() - span
                          + span * b / bins;
        const int end = (int) grHistory.size() - span
                        + span * (b + 1) / bins;
        float peak = 0.0f;
        float sum = 0.0f;
        for (int i = start; i < end; ++i)
        {
            peak = std::max (peak, grHistory[(size_t) i]);
            sum += grHistory[(size_t) i];
        }
        const float mean = end > start ? sum / (float) (end - start) : 0.0f;
        const float depthDb = 0.65f * mean + 0.35f * peak;
        const float h = juce::jmax (0.08f,
                                    std::pow (juce::jlimit (0.0f, 1.0f,
                                                            (depthDb - 2.0f)
                                                                / 6.5f),
                                              0.85f))
                        * barAreaH;
        auto bar = juce::Rectangle<float> (inner.getX() + bw * (float) b + 1.0f,
                                           inner.getBottom()
                                               - (smart ? 4.0f * uiScale : 0.0f)
                                               - h,
                                           bw - 2.0f, h);
        const float heat = juce::jlimit (0.0f, 1.0f, peak / 7.0f);
        g.setColour (smart ? brassLo.interpolatedWith (amber, heat)
                                 .withAlpha (0.45f + 0.55f * heat)
                           : grey.withAlpha (0.28f));
        g.fillRoundedRectangle (bar, 1.0f);
    }
    if (smart)
    {
        auto track = juce::Rectangle<float> (inner.getX(),
                                             inner.getBottom() - 2.5f * uiScale,
                                             inner.getWidth(), 2.0f * uiScale);
        g.setColour (cream.withAlpha (0.14f));
        g.fillRoundedRectangle (track, 1.0f);
        g.setColour (brassHi.withAlpha (0.9f));
        g.fillRoundedRectangle (track.withWidth (track.getWidth()
                                                 * patternRegularity), 1.0f);
    }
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
        { "GR AVG", (grAvgDisplayDb > 0.005f ? "-" : "")
                        + juce::String (grAvgDisplayDb, 2) + " dB", "-24.00 dB" },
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
        g.setFont (capsFont (9.0f * uiScale));
        g.drawText (stats[i].label,
                    cell.withTrimmedTop (3.0f).withHeight (11.0f).toNearestInt(),
                    juce::Justification::centred);
        const auto valueFont = juce::Font (juce::FontOptions (13.0f * uiScale, juce::Font::bold));
        const float boxW = juce::jmin (cell.getWidth() - 16.0f,
                                       textWidth (valueFont, stats[i].widest) + 22.0f);
        auto box = juce::Rectangle<float> (boxW, 21.0f * uiScale)
                       .withCentre ({ cell.getCentreX(),
                                      r.getY() + 25.0f * uiScale });
        paintHolster (g, box, isVoidGold());
        g.setColour (cream);
        g.setFont (valueFont);
        g.drawText (stats[i].value, box.toNearestInt(),
                    juce::Justification::centred);
    }
}

void GlueMaidAudioProcessorEditor::paintKnobLabels (juce::Graphics& g)
{
    for (auto* s : { &glue, &scHp, &mix, &range, &output })
    {
        auto r = s->getBounds();
        auto label = juce::Rectangle<int> (r.getX(), r.getY() - (int) (21.0f * uiScale),
                                           r.getWidth(), (int) (15.0f * uiScale));
        g.setFont (capsFont (11.0f * uiScale));
        g.setColour (isVoidGold() ? juce::Colours::black.withAlpha (0.65f)
                                  : juce::Colours::white.withAlpha (0.35f));
        g.drawText (s->getName().toUpperCase(), label.translated (0, 1),
                    juce::Justification::centred);
        g.setColour (isVoidGold() ? cream.withAlpha (0.92f) : ink.withAlpha (0.85f));
        g.drawText (s->getName().toUpperCase(), label,
                    juce::Justification::centred);
    }
}

void GlueMaidAudioProcessorEditor::resized()
{
    // Proportional layout: every dimension below is in 960x625 design
    // units multiplied by uiScale, so the panel the user approved at
    // design size is the panel they get at 800x521 and at 1440x938 —
    // no squeezed knob row at minimum size, no fixed-height display
    // floating in dead marble at maximum size. Generous margins keep
    // every box clear of the corner screws at every size.
    uiScale = (float) getWidth() / 960.0f;
    lookAndFeel.scale = uiScale;
    auto S = [this] (float design) { return juce::roundToInt (design * uiScale); };

    auto r = getLocalBounds().reduced (S (36.0f), S (30.0f));
    r.removeFromBottom (S (22.0f));               // engraved footer

    // Header panel a bit higher, and room above the display for
    // the slim top face of its tapered gold rim (7px + air).
    headerBounds = r.removeFromTop (S (58.0f));
    presetBox.setBounds (headerBounds.removeFromRight (S (156.0f))
                             .withSizeKeepingCentre (S (156.0f), S (30.0f)));

    r.removeFromTop (S (18.0f));
    displayBounds = r.removeFromTop (S (276.0f));
    statsBounds = displayBounds.withTrimmedTop (displayBounds.getHeight() - S (40.0f));

    r.removeFromTop (S (12.0f));
    knobRowBounds = r;

    auto toggleCol = r.removeFromRight (S (128.0f));
    const int toggleColX = toggleCol.getX();
    // Six uniform buttons, CRUSH first above Punch, Soft, Clip,
    // Feedback and Smart Glue. Tightened to 20 high, 4 gap, 8 top
    // so the stack occupies exactly the approved footprint
    // (8 + 6*24 = 152 = 12 + 5*28) and the pattern meter, display,
    // knobs and panel size do not move.
    toggleCol.removeFromTop (S (8.0f));
    for (auto* b : { &crush, &punch, &soft, &clip, &feedback, &smartGlue })
    {
        b->setBounds (toggleCol.removeFromTop (S (20.0f)));
        toggleCol.removeFromTop (S (4.0f));
    }
    // Pattern analyzer meter near the bottom in the footer
    // section, clean under the button boxed area: same column
    // and width as the buttons above it (never widened left
    // into the OUTPUT readout). Gary asked for it a bit lower:
    // its base sits 12 design units above the panel foot, four
    // units lower than before, still with clean air between
    // the meter and the brass frame rim below it, and the
    // column ends before the corner screw and clear of the
    // centred engraved footer text at every size (all
    // proportional). Never back onto the rim.
    patternBounds = { toggleColX,
                      getHeight() - S (12.0f) - S (32.0f),
                      S (128.0f), S (32.0f) };

    r.removeFromRight (S (14.0f));
    // Five knobs now: Glue, SC HP, Mix, Range, Output. The row
    // width is unchanged and knob diameter is height-limited, so
    // the approved panel keeps its size, dots, button column and
    // pattern meter exactly where they were.
    const int kw = r.getWidth() / 5;
    for (auto* s : { &glue, &scHp, &mix, &range, &output })
    {
        auto cell = r.removeFromLeft (kw).reduced (S (10.0f), 0);
        cell.removeFromTop (S (22.0f));           // engraved label space
        s->setBounds (cell);
        // Value holster scales with the panel, still sized to the
        // widest number the knob can show.
        const int boxW = (s == &output || s == &range) ? S (82.0f)
                       : (s == &scHp ? S (74.0f) : S (66.0f));
        s->setTextBoxStyle (juce::Slider::TextBoxBelow, false,
                            boxW, S (22.0f));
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
    const bool haveFrame = audioProcessor.meters.acquire (frame);
    if (haveFrame)
    {
        meterMissedTicks = 0;
        inDb = toDb (frame.inRms);
        outDb = toDb (frame.outRms);
        crestVal = frame.crest;
        grDisplayDb = frame.grDb;
        if (frame.sampleRate > 0.0f)
            spectrumSampleRate = frame.sampleRate;
    }
    else if (++meterMissedTicks > 4)
    {
        // No new audio block for over ~200 ms (host stopped or
        // bypassed at the graph level): decay every readout
        // toward rest instead of freezing the last frame, so
        // the trace, pattern bars and classification settle to
        // silence rather than showing history that is not
        // happening. A brief gap (host block longer than the
        // 50 ms UI tick, a UI hitch) holds the last frame
        // instead: decaying on every single missed tick made
        // the trace alternate real/decayed point by point, a
        // regular sawtooth that read as spiky and broken even
        // though the gain reduction itself was smooth. Flowing
        // silence still publishes frames and takes the branch
        // above, unchanged.
        inDb += 0.25f * (-120.0f - inDb);
        outDb += 0.25f * (-120.0f - outDb);
        grDisplayDb *= 0.75f;
        if (grDisplayDb < 0.01f)
            grDisplayDb = 0.0f;
        crestVal += 0.25f * (0.0f - crestVal);
    }
    // FFT analysis runs only while Void Gold is selected; the
    // matte white and warm themes do no spectrum work at all.
    if (isVoidGold())
        updateSpectrum();

    // Drain the SPSC block-rate GR stream and keep the peak since the
    // last tick, so short gain-reduction transients between UI frames
    // still register on the history trace.
    // Slow average (tau ~2 s at 20 Hz) so GR AVG reads as an average,
    // not a copy of the instantaneous block value.
    grAvgDisplayDb += 0.025f * (grDisplayDb - grAvgDisplayDb);

    // Keep the preset selector honest if the host changes program.
    const int programId = audioProcessor.getCurrentProgram() + 1;
    if (presetBox.getSelectedId() != programId)
        presetBox.setSelectedId (programId, juce::dontSendNotification);

    // Generate history points from AUDIO TIME, not tick count.
    // The old generation pushed exactly one point per editor tick:
    // the peak of whatever blocks happened to arrive since the last
    // tick, or a held/decayed repeat when none had. That fabricated
    // the trace -- real/decayed alternation drew the sawtooth, and
    // after Smart Glue the repeated held values and collapsed peaks
    // drew the straight line, while the true gain reduction moved
    // underneath. Now each point is the mean GR over an exact 50 ms
    // of audio; the remainder carries to the next tick, a tick with
    // no new audio emits nothing, and a tick after a burst emits as
    // many points as the audio contains.
    float grPeak = grDisplayDb;
    {
        const int windowSamples = juce::jmax (1, (int) (spectrumSampleRate / 20.0f));
        GlueMaidAudioProcessor::GrBlock block;
        bool haveGrSamples = false;
        while (audioProcessor.grHistoryQueue.pop (block))
        {
            haveGrSamples = true;
            grPeak = std::max (grPeak, block.grDb);
            int remaining = block.numSamples;
            while (remaining > 0)
            {
                const int take = juce::jmin (remaining,
                                             windowSamples - grWindowSamples);
                grWindowSum += (double) block.grDb * (double) take;
                grWindowSamples += take;
                remaining -= take;
                if (grWindowSamples >= windowSamples)
                {
                    grHistory.pop_front();
                    grHistory.push_back ((float) (grWindowSum / (double) windowSamples));
                    grWindowSum = 0.0;
                    grWindowSamples = 0;
                }
            }
        }
        // Sustained host stop only: no audio is arriving, so settle
        // the trace to silence at tick rate. A brief gap emits no
        // point at all -- the trace waits for real audio instead of
        // repeating a held value.
        if (! haveFrame && ! haveGrSamples && meterMissedTicks > 4)
        {
            grHistory.pop_front();
            grHistory.push_back (grDisplayDb);
        }
    }
    updatePatternAnalysis();

    // Glow heat follows smoothed gain-reduction depth; pulse is
    // the card backlight's 3.2 s breathing cycle at 20 Hz.
    const float heatTarget = juce::jlimit (0.0f, 1.0f, grAvgDisplayDb / 6.0f);
    glowHeat += 0.08f * (heatTarget - glowHeat);
    glowPulse += juce::MathConstants<float>::twoPi * 0.05f / 3.2f;
    if (glowPulse > juce::MathConstants<float>::twoPi)
        glowPulse -= juce::MathConstants<float>::twoPi;

    // Void Gold slow sound feed: energy follows level + GR depth
    // with a ~1-3 second time constant, so the zap brightness and
    // the crack travel ease with the music instead of jumping on
    // hits. Cracks always go by: travel eases 0.75x..1.25x.
    {
        const float level = juce::jlimit (0.0f, 1.0f, (inDb + 42.0f) / 36.0f);
        const float grDepth = juce::jlimit (0.0f, 1.0f, grPeak / 8.0f);
        const float target = juce::jlimit (0.0f, 1.0f,
                                           level * 0.75f + grDepth * 0.45f);
        voidEnergy += (target > voidEnergy ? 0.04f : 0.015f)
                      * (target - voidEnergy);
    }
    voidPhase += 0.05f * (0.75f + 0.5f * voidEnergy);

    if (isVoidGold())
        repaint();
    else
    {
        repaint (displayBounds.expanded (22));
        repaint (statsBounds);
        repaint (patternBounds.expanded (4));
    }
}
