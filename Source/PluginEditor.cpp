#include "PluginEditor.h"
using juce::Colour; using R = juce::Rectangle<float>; using P = juce::Point<float>;
namespace Col = juce::Colours;
static const float pi = juce::MathConstants<float>::pi;

void IronLook::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                 float start, float end, juce::Slider& s)
{
    const P c ((float) x + w * 0.5f, (float) y + h * 0.5f);
    const float r = w * 0.5f - 16, angle = start + pos * (end - start);
    g.setColour (Col::grey.brighter());
    for (int i = 0; i <= 10; ++i)
    {
        const float a = start + (end - start) * i / 10.0f;
        g.drawLine ({ c.getPointOnCircumference (r + 7, a), c.getPointOnCircumference (r + 15, a) }, 2.5f);
    }
    auto disc = [&] (float radius, Colour top, Colour bottom, P offset = {})
    {
        g.setGradientFill ({ top, c.x - radius * 0.6f, c.y - radius, bottom, c.x + radius * 0.6f, c.y + radius, false });
        g.fillEllipse (R (radius * 2, radius * 2).withCentre (c + offset));
    };
    const P low (c.x + 6, c.y + 10);
    g.setGradientFill ({ Col::black.withAlpha (0.8f), low.x, low.y, Col::transparentBlack, low.x + r + 12, low.y, true });
    g.fillEllipse (R (r * 2 + 24, r * 2 + 24).withCentre (low));
    disc (r, Colour (0xff9a9da3), Colour (0xff0c0d0f));
    for (int i = 0; i < 64; ++i)
    {
        const float a = angle + i * pi / 32.0f;
        g.setColour (i % 2 == 0 ? Col::white.withAlpha (0.28f) : Col::black.withAlpha (0.5f));
        g.drawLine ({ c.getPointOnCircumference (r * 0.84f, a), c.getPointOnCircumference (r - 1, a) }, 2.0f);
    }
    const auto cap = s.findColour (juce::Slider::rotarySliderFillColourId);
    disc (r * 0.82f, Col::black, Col::white.withAlpha (0.5f));
    disc (r * 0.77f, cap.brighter (0.6f), cap.darker (1.2f));
    disc (r * 0.62f, cap.darker (0.4f), cap.brighter (0.25f));
    disc (r * 0.58f, cap.brighter (0.1f), cap.darker (0.5f));
    g.setGradientFill ({ Col::white.withAlpha (0.4f), c.x, c.y - r * 0.55f, Col::transparentWhite, c.x, c.y, false });
    g.fillEllipse (c.x - r * 0.42f, c.y - r * 0.55f, r * 0.84f, r * 0.5f);
    const juce::Line<float> mark (c.getPointOnCircumference (r * 0.2f, angle), c.getPointOnCircumference (r * 0.76f, angle));
    g.setColour (Col::black.withAlpha (0.6f)); g.drawLine ({ mark.getStart().translated (1, 3), mark.getEnd().translated (1, 3) }, 5.0f);
    g.setColour (Col::white); g.drawLine (mark, 5.0f);
}

Panel::Panel (IronProcessor& p) : iron (p)
{
    setLookAndFeel (&look);
    struct K { int id, x, y, size; juce::uint32 colour; };
    const K list[] { { NGAIN, 175, 320, 190, 0xffa81d24 }, { TRIM, 345, 329, 112, 0xff66798c }, { PMIX, 457, 329, 112, 0xff66798c },
        { HIGH, 149, 532, 112, 0xffa81d24 }, { MID, 298, 532, 112, 0xff2a67b0 }, { LOW, 443, 532, 112, 0xff9a9da2 },
        { PEAK, 647, 532, 134, 0xff151515 }, { CGAIN, 885, 532, 134, 0xff151515 }, { SPEED, 1117, 522, 112, 0xffb9bcc0 },
        { WOW, 1266, 522, 112, 0xffb9bcc0 }, { SAT, 1409, 522, 112, 0xffb9bcc0 },
        { IN, 149, 803, 150, 0xffaeb1b6 }, { OUT, 1146, 803, 150, 0xffaeb1b6 } };
    for (auto& k : list)
    {
        auto* s = knobs.add (new juce::Slider (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox));
        s->setColour (juce::Slider::rotarySliderFillColourId, Colour (k.colour));
        s->setBounds (k.x - k.size / 2, k.y - k.size / 2, k.size, k.size);
        s->setPopupDisplayEnabled (true, false, this);
        s->setBufferedToImage (true);
        addAndMakeVisible (s);
        links.add (new juce::AudioProcessorValueTreeState::SliderAttachment (p.state, info[k.id].id, *s));
        s->setDoubleClickReturnValue (true, info[k.id].def);
    }
    presets.addItemList ({ "Vocal Warm", "Init", "Rap Punch" }, 1);
    presets.setTextWhenNothingSelected ("Elegir");
    presets.setBounds (704, 32, 272, 48);
    presets.onChange = [this] { preset (presets.getSelectedId()); };
    addAndMakeVisible (presets);
    setSize (1536, 1024);
    startTimerHz (30);
}

void Panel::preset (int id)
{
    if (id < 1) return;
    const float v[3][12] { { 0, 10, -3, 2, 1, 2, 4, 2, 0, 0.1f, 0.35f, 0 },
                           { 0, 0, 0, 0, 0, 0, 3, 1, 0, 0.15f, 0.3f, 0 },
                           { 0, 16, -6, 4, 3, 2, 6, 3, 1, 0.05f, 0.5f, -1 } };
    for (int i = 0; i < 12; ++i)
    {
        auto* param = iron.state.getParameter (info[i].id);
        param->setValueNotifyingHost (param->convertTo0to1 (v[id - 1][i]));
    }
    iron.state.getParameter (info[PMIX].id)->setValueNotifyingHost (1.0f);
}

void Panel::mouseUp (const juce::MouseEvent& e)
{
    const R buttons[] { { 332, 148, 145, 52 }, { 828, 148, 148, 52 }, { 1326, 148, 140, 52 } };
    for (int i = 0; i < 3; ++i)
        if (buttons[i].contains (e.position))
        {
            auto* param = iron.state.getParameter (info[NON + i].id);
            param->beginChangeGesture();
            param->setValueNotifyingHost (param->getValue() > 0.5f ? 0.0f : 1.0f);
            param->endChangeGesture();
        }
    if (R (980, 32, 42, 48).contains (e.position)) presets.setSelectedId ((presets.getSelectedId() + 1) % 3 + 1);
    if (R (1022, 32, 42, 48).contains (e.position)) presets.setSelectedId (presets.getSelectedId() % 3 + 1);
}

void Panel::timerCallback()
{
    auto db = [] (float v) { return juce::Decibels::gainToDecibels (v, -60.0f); };
    for (int c = 0; c < 2; ++c)
    {
        in[c] = juce::jmax (db (iron.inPeak[c]), in[c] - 1.5f);
        out[c] = juce::jmax (db (iron.outPeak[c]), out[c] - 1.5f);
    }
    gr += 0.35f * (iron.reduction - gr);
    vu += 0.3f * (juce::jlimit (-20.0f, 3.0f, db (iron.rms) + 18.0f) - vu);
    for (int i = 0; i < 3; ++i)
        glow[i] += 0.25f * (iron.state.getRawParameterValue (info[NON + i].id)->load() - glow[i]);
    if (out[0] > -50 && glow[2] > 0.5f) spin += 0.1f;
    repaint();
}

static void text (juce::Graphics& g, const juce::String& s, float x, float y, float size, Colour colour)
{
    g.setFont (juce::FontOptions (size, juce::Font::bold));
    g.setColour (colour.getBrightness() > 0.5f ? Col::black.withAlpha (0.7f) : Col::white.withAlpha (0.6f));
    g.drawText (s, R (x - 199, y - size + 2, 400, size * 2), juce::Justification::centred);
    g.setColour (colour);
    g.drawText (s, R (x - 200, y - size, 400, size * 2), juce::Justification::centred);
}

static void box (juce::Graphics& g, R r, Colour c, float corner = 6)
{
    g.setGradientFill ({ c.brighter (0.12f), r.getX(), r.getY(), c.darker (0.25f), r.getX(), r.getBottom(), false });
    g.fillRoundedRectangle (r, corner);
    g.setColour (Col::white.withAlpha (0.18f));
    g.drawRoundedRectangle (r, corner, 2);
}

static void brushed (juce::Graphics& g, R r, float corner)
{
    juce::Graphics::ScopedSaveState save (g);
    juce::Path clip; clip.addRoundedRectangle (r, corner);
    g.reduceClipRegion (clip);
    juce::Random random ((int) (r.getX() * 31 + r.getY()));
    for (float y = r.getY(); y < r.getBottom(); y += 1.0f)
    {
        g.setColour ((random.nextBool() ? Col::white : Col::black).withAlpha (random.nextFloat() * 0.07f));
        g.fillRect (r.getX(), y, r.getWidth(), 1.0f);
    }
    for (int i = 0; i < (int) (r.getWidth() * r.getHeight() / 90); ++i)
    {
        g.setColour ((random.nextBool() ? Col::white : Col::black).withAlpha (0.08f));
        g.fillRect (r.getX() + random.nextFloat() * r.getWidth(), r.getY() + random.nextFloat() * r.getHeight(), 2.0f, 1.0f);
    }
    g.setGradientFill ({ Col::white.withAlpha (0.12f), r.getX(), r.getY(), Col::black.withAlpha (0.28f), r.getRight(), r.getBottom(), false });
    g.fillRect (r);
}

static void plate (juce::Graphics& g, R r, Colour c, float corner = 6)
{
    for (int i = 8; i > 0; --i)
    {
        g.setColour (Col::black.withAlpha (0.08f));
        g.fillRoundedRectangle (r.expanded ((float) i).translated (0, 4), corner + i);
    }
    box (g, r, c, corner);
    brushed (g, r, corner);
    g.setColour (Col::black.withAlpha (0.6f)); g.drawRoundedRectangle (r.reduced (3), corner, 1.5f);
}

static void screw (juce::Graphics& g, float x, float y)
{
    box (g, { x - 10, y - 10, 20, 20 }, Colour (0xff8d9096), 10);
    g.setColour (Col::black);
    g.drawLine (x - 6, y + 4, x + 6, y - 4, 2.5f);
}

// Medidor VU con escala no lineal
static void meterFace (juce::Graphics& g, R r, const juce::String& name)
{
    box (g, r.expanded (22), Colour (0xff1b1b1d));
    g.setGradientFill ({ Colour (0xffffd48a), r.getCentreX(), r.getCentreY(), Colour (0xffb9772f), r.getX(), r.getY(), true });
    g.fillRect (r);
    const float marks[] { -20, -10, -7, -5, -3, 0, 1, 3 };
    const float angles[] { -0.82f, -0.55f, -0.37f, -0.18f, 0.07f, 0.4f, 0.58f, 0.82f };
    const P pivot (r.getCentreX(), r.getBottom() + 70);
    const float radius = r.getHeight() + 15;
    for (int i = 0; i < 8; ++i)
    {
        const auto colour = i > 5 ? Colour (0xffc01810) : Colour (0xff2a1a0c);
        g.setColour (colour);
        g.drawLine ({ pivot.getPointOnCircumference (radius, angles[i]), pivot.getPointOnCircumference (radius + 17, angles[i]) }, 2.5f);
        const auto at = pivot.getPointOnCircumference (radius + 32, angles[i]);
        text (g, juce::String ((int) marks[i]), at.x, at.y, 19, colour);
    }
    juce::Path arc;
    arc.addCentredArc (pivot.x, pivot.y, radius, radius, 0, -0.82f, 0.4f, true);
    g.setColour (Colour (0xff2a1a0c)); g.strokePath (arc, juce::PathStrokeType (3));
    juce::Path hot;
    hot.addCentredArc (pivot.x, pivot.y, radius + 6, radius + 6, 0, 0.4f, 0.82f, true);
    g.setColour (Colour (0xffc01810)); g.strokePath (hot, juce::PathStrokeType (13));
    text (g, name, r.getCentreX(), r.getBottom() - 34, 25, Colour (0xff3a1d0a));

}

static void needle (juce::Graphics& g, R r, float value)
{
    const float marks[] { -20, -10, -7, -5, -3, 0, 1, 3 };
    const float angles[] { -0.82f, -0.55f, -0.37f, -0.18f, 0.07f, 0.4f, 0.58f, 0.82f };
    const P pivot (r.getCentreX(), r.getBottom() + 70);
    const float length = r.getHeight() + 35;
    float a = angles[0];
    for (int i = 0; i < 7; ++i)
        if (value > marks[i])
            a = juce::jmap (juce::jmin (value, marks[i + 1]), marks[i], marks[i + 1], angles[i], angles[i + 1]);
    juce::Graphics::ScopedSaveState save (g);
    g.reduceClipRegion (r.toNearestInt());
    g.setColour (Col::black.withAlpha (0.25f));
    g.drawLine ({ pivot.translated (7, 5), pivot.getPointOnCircumference (length, a).translated (7, 5) }, 4);
    g.setColour (Colour (0xff120a04));
    g.drawLine ({ pivot, pivot.getPointOnCircumference (length, a) }, 3);
    g.fillEllipse (r.getCentreX() - 46, r.getBottom() - 16, 92, 46);
    // reflejo del cristal
    juce::Path glass;
    glass.addQuadrilateral (r.getX(), r.getY(), r.getX() + r.getWidth() * 0.55f, r.getY(),
                            r.getX() + r.getWidth() * 0.3f, r.getBottom(), r.getX(), r.getBottom());
    g.setColour (Col::white.withAlpha (0.1f)); g.fillPath (glass);
    g.setGradientFill ({ Col::black.withAlpha (0.55f), r.getX(), r.getY(), Col::transparentBlack, r.getX(), r.getY() + 34, false });
    g.fillRect (r);
}

void Panel::drawStatic (juce::Graphics& g)
{
    g.fillAll (Colour (0xff111112));
    plate (g, { 18, 6, 1500, 100 }, Colour (0xff1d1d1f), 14);
    for (float x : { 38.0f, 1498.0f }) { screw (g, x, 30); screw (g, x, 88); screw (g, x, 940); }
    const Colour silver (0xffd5d2cc), ink (0xff16161a);
    text (g, "KAIBEATS", 147, 58, 40, silver);
    text (g, "IRON TAPE", 431, 46, 46, silver);
    text (g, juce::String::fromUTF8 ("PREAMP \xe2\x80\xa2 COMPRESSOR \xe2\x80\xa2 TAPE"), 431, 78, 18, silver);
    text (g, "Preset:", 658, 56, 22, silver);
    for (float x : { 980.0f, 1022.0f }) box (g, { x, 32, 40, 48 }, Colour (0xff26262a));
    text (g, "<", 1000, 56, 24, silver); text (g, ">", 1042, 56, 24, silver);

    plate (g, { 52, 114, 464, 556 }, Colour (0xff17304f));
    plate (g, { 522, 114, 496, 560 }, Colour (0xffbfbdb8));
    plate (g, { 1024, 114, 462, 556 }, Colour (0xff18181a));
    for (float x : { 70.0f, 497.0f, 541.0f, 999.0f, 1044.0f, 1467.0f }) { screw (g, x, 134); screw (g, x, 650); }

    text (g, "73 PREAMP", 160, 170, 32, Col::white);
    text (g, "1073 STYLE", 134, 204, 22, silver);
    text (g, "OPTO 2A", 652, 168, 36, Colour (0xffb3141c));
    text (g, "LEVELING AMPLIFIER", 638, 198, 17, ink);
    text (g, "TAPE 800", 1130, 166, 32, Col::white);
    text (g, "TAPE EMULATION", 1125, 217, 18, silver);

    const float bx[] { 355, 851, 1349 };
    for (int i = 0; i < 3; ++i)
    {
        box (g, { bx[i] + 6, 159, 116, 30 }, Colour (0xff55565a), 14);
        text (g, "BYPASS", bx[i] + 70, 174, 19, Col::white);
    }

    text (g, "-20", 95, 410, 22, silver); text (g, "+70", 255, 410, 22, silver);
    text (g, "GAIN", 175, 440, 26, silver);
    text (g, "-18", 307, 392, 17, silver); text (g, "+18", 383, 392, 17, silver);
    text (g, "TRIM", 345, 421, 22, silver);
    text (g, "0", 419, 392, 17, silver); text (g, "100", 497, 392, 17, silver);
    text (g, "MIX", 457, 421, 22, silver);
    const char* eq[] { "HIGH", "MID", "LOW" };
    for (int i = 0; i < 3; ++i) text (g, eq[i], 149 + i * 148.0f, 607, 22, silver);
    text (g, "PEAK REDUCTION", 647, 626, 23, ink); text (g, "GAIN", 885, 626, 23, ink);
    text (g, "15 ips", 1072, 573, 17, silver); text (g, "30 ips", 1162, 573, 17, silver);
    text (g, "TAPE SPEED", 1117, 611, 21, silver);
    text (g, "WOW & FLUTTER", 1266, 611, 19, silver);
    text (g, "TAPE SAT", 1409, 611, 21, silver);

    meterFace (g, { 608, 270, 320, 138 }, "GR");

    // Carretes
    box (g, { 1058, 250, 406, 204 }, Colour (0xff2b2c2f));
    for (float x : { 1154.0f, 1370.0f })
    {
        box (g, { x - 101, 251, 202, 202 }, Colour (0xffa7a9ac), 101);
    }

    // Sección master
    plate (g, { 20, 678, 34, 232 }, Colour (0xff7a4a26)); plate (g, { 1484, 678, 34, 232 }, Colour (0xff7a4a26));
    plate (g, { 54, 678, 1428, 232 }, Colour (0xff151517));
    text (g, "INPUT", 156, 718, 22, silver); text (g, "OUTPUT", 1142, 716, 22, silver);
    text (g, "-24", 92, 882, 20, silver); text (g, "+24 dB", 212, 882, 17, silver);
    text (g, "-24", 1081, 882, 20, silver); text (g, "+24 dB", 1205, 882, 17, silver);
    const Colour gold (0xffd9a866);
    juce::Path wave;
    wave.startNewSubPath (400, 750);
    for (P p : { P (420, 750), P (428, 728), P (437, 773), P (445, 737), P (453, 750), P (476, 750) }) wave.lineTo (p);
    g.setColour (gold); g.strokePath (wave, juce::PathStrokeType (3));
    text (g, "IRON TAPE", 438, 808, 44, gold); text (g, "KAIBEATS", 438, 850, 20, gold);
    meterFace (g, { 612, 718, 354, 150 }, "VU");

    plate (g, { 18, 918, 1500, 48 }, Colour (0xff1d1d1f));
    text (g, juce::String::fromUTF8 ("K A I B E A T S  \xe2\x80\xa2  A N A L O G   C H A N N E L"), 768, 942, 17, Col::grey);
}

void Panel::paint (juce::Graphics& g)
{
    if (cache.isNull())
    {
        cache = juce::Image (juce::Image::ARGB, 1536, 1024, true);
        juce::Graphics layer (cache);
        drawStatic (layer);
    }
    g.drawImageAt (cache, 0, 0);

    // Interruptores de palanca y LED (encendido = modulo activo)
    const float bx[] { 355, 851, 1349 };
    for (int i = 0; i < 3; ++i)
    {
        const P base (bx[i], 174);
        g.setGradientFill ({ Col::red.withAlpha (0.7f * glow[i]), base.x + 128, base.y, Col::transparentBlack, base.x + 160, base.y, true });
        g.fillEllipse (base.x + 96, base.y - 32, 64, 64);
        box (g, { base.x + 119, base.y - 9, 18, 18 }, Colour (0xff3a0d0a).interpolatedWith (Colour (0xffff5a3a), glow[i]), 9);
        box (g, { base.x - 25, base.y - 25, 50, 50 }, Colour (0xffb4b6ba), 25);
        box (g, { base.x - 15, base.y - 15, 30, 30 }, Colour (0xff35373b), 15);
        const P tip (base.x, base.y + 22 - 44 * glow[i]);
        g.setColour (Col::black.withAlpha (0.45f)); g.drawLine ({ base.translated (5, 7), tip.translated (7, 10) }, 13);
        g.setColour (Colour (0xffd9dbdf)); g.drawLine ({ base, tip }, 11);
        box (g, { tip.x - 11, tip.y - 11, 22, 22 }, Colour (0xffe4e5e8), 11);
    }
    needle (g, { 608, 270, 320, 138 }, -gr);
    needle (g, { 612, 718, 354, 150 }, vu);

    for (float x : { 1154.0f, 1370.0f })
    {
        g.setColour (Colour (0xff3a2215));
        g.fillEllipse (x - 76, 276, 152, 152);
        g.setColour (Colour (0xffb9bbbf));
        for (int i = 0; i < 3; ++i)
        {
            const float a = spin + i * 2 * pi / 3;
            g.drawLine ({ { x, 352 }, P (x, 352).getPointOnCircumference (92, a) }, 30);
        }
        g.drawEllipse (x - 93, 259, 186, 186, 12);
        box (g, { x - 34, 318, 68, 68 }, Colour (0xffc5c7ca), 34);
        for (int i = 0; i < 3; ++i)
        {
            const auto at = P (x, 352).getPointOnCircumference (21, spin + i * 2 * pi / 3 + 1.0f);
            g.setColour (Col::black); g.fillEllipse (at.x - 5, at.y - 5, 10, 10);
        }
        screw (g, x, 352);
    }

    for (int m = 0; m < 2; ++m)
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < 12; ++i)
            {
                const float level = m == 0 ? in[c] : out[c];
                const bool lit = level > -44.0f + i * 4.0f;
                const auto colour = i == 11 ? Col::red : i > 8 ? Col::orange : Colour (0xff7dff2a);
                const R led ((m == 0 ? 244.0f : 1236.0f) + c * 16, 858.0f - i * 12, 12, 9);
                if (lit) { g.setColour (colour.withAlpha (0.25f)); g.fillRoundedRectangle (led.expanded (4), 4); }
                g.setColour (colour.withMultipliedBrightness (lit ? 1.0f : 0.18f));
                g.fillRoundedRectangle (led, 2);
            }
}

IronEditor::IronEditor (IronProcessor& p) : AudioProcessorEditor (p), panel (p)
{
    addAndMakeVisible (panel);
    panel.setTransform (juce::AffineTransform::scale (0.65f));
    setSize (998, 634); // 1536 x 975 al 65 %
}
