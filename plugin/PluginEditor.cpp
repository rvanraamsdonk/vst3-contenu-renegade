#include "PluginEditor.h"
#include "FontData.h"
#include "contenu/ui/Theme.h"

namespace
{
// Panel colours (the instrument) and Contenu tokens (the top bar: dark theme, LCD, keys, amber = live).
const juce::Colour panelBlack (0xff171717);
const juce::Colour legend (0xfff2f0ea);
const juce::Colour capBlue (0xff2d6fd2);

namespace cn
{
const juce::Colour background (0xff232427), panel (0xff2d2f33), text (0xffecedee), muted (0xff9da0a4);
const juce::Colour rule (0xff3a3c40), accent (0xfff2913a), selection (0xff4a3a2a);
const juce::Colour keyTop (0xff3b3e42), keyBottom (0xff2d2f33), keyBorder (0xff111214), keyShadow (0xff0c0d0e);
const juce::Colour keyText (0xffd5d7da), ledOff (0xff4a4c50);
const juce::Colour lcdBg (0xff222325), lcdText (0xfff59a45), lcdBright (0xffffb466), lcdDim (0xffa88f74);
}

constexpr int topBar = RenegadeEditor::barHeight;
constexpr int panelHeight = RenegadeEditor::panelHeight;
const juce::Rectangle<int> lcdArea (266, 6, 484, 28);
constexpr int presetBoxWidth = 216, firstUserPresetId = 1000;

enum class Face { sans, bold, display, mono, title };

juce::Font uiFont (float size, Face face = Face::bold, float kerning = 0.0f)
{
    juce::SharedResourcePointer<RenegadeFonts> f;
    const auto& tf = face == Face::sans ? f->sans : face == Face::display ? f->display : face == Face::mono ? f->mono : face == Face::title ? f->title : f->sansBold;
    return juce::Font (juce::FontOptions (tf).withHeight (size)).withExtraKerningFactor (kerning);
}

juce::Font panelFont (float size) { return uiFont (size * 1.08f, Face::bold, 0.02f); }

// The wide lettering the panel uses for section names.
juce::Font titleFont (float size) { return uiFont (size * 1.12f, Face::title, 0.02f); }

// Title lettering, thickened to the bold weight of the original panel.
void drawTitle (juce::Graphics& g, const juce::String& text, juce::Rectangle<float> area, juce::Justification just, float size)
{
    juce::GlyphArrangement glyphs;
    glyphs.addFittedText (titleFont (size), text, area.getX(), area.getY(), area.getWidth(), area.getHeight(), just, 1, 1.0f);
    juce::Path path;
    glyphs.createPath (path);
    g.fillPath (path);
    g.strokePath (path, juce::PathStrokeType (size * 0.075f));
}

void softShadow (juce::Graphics& g, juce::Rectangle<float> area, float alpha)
{
    juce::ColourGradient grad (juce::Colours::black.withAlpha (alpha), area.getCentreX(), area.getCentreY(),
                               juce::Colours::transparentBlack, area.getRight(), area.getCentreY(), true);
    grad.addColour (0.55, juce::Colours::black.withAlpha (alpha * 0.7f));
    g.setGradientFill (grad);
    g.fillEllipse (area);
}

// Chrome: bright top, dark band below the middle, reflected light at the bottom.
void chrome (juce::Graphics& g, juce::Rectangle<float> area, bool round, float corner = 2.0f)
{
    juce::ColourGradient grad (juce::Colour (0xfffdfdfb), area.getX(), area.getY(),
                               juce::Colour (0xff9c9c9a), area.getX(), area.getBottom(), false);
    grad.addColour (0.35, juce::Colour (0xffd9d9d6));
    grad.addColour (0.62, juce::Colour (0xff6f6f6d));
    grad.addColour (0.85, juce::Colour (0xffb4b4b1));
    g.setGradientFill (grad);
    if (round) g.fillEllipse (area); else g.fillRoundedRectangle (area, corner);
}

// Spun aluminium: two bright lobes that stay put while the knob turns.
void spunCap (juce::Graphics& g, juce::Point<float> centre, float r)
{
    const int n = 72;
    const float step = juce::MathConstants<float>::twoPi / (float) n;
    for (int i = 0; i < n; ++i)
    {
        const float a0 = (float) i * step, mid = a0 + step * 0.5f;
        float l = 0.5f + 0.5f * std::cos (2.0f * (mid - juce::MathConstants<float>::pi * 1.75f));
        l = std::pow (l, 1.6f);
        juce::Path p;
        p.addPieSegment (centre.x - r, centre.y - r, r * 2.0f, r * 2.0f, a0, a0 + step + 0.03f, 0.0f);
        g.setColour (juce::Colour (0xff7e7e7c).interpolatedWith (juce::Colour (0xfffcfcfa), l));
        g.fillPath (p);
    }
    const auto area = juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (centre);
    juce::ColourGradient dish (juce::Colours::transparentBlack, centre.x, centre.y, juce::Colours::black.withAlpha (0.28f), centre.x + r, centre.y, true);
    dish.addColour (0.7, juce::Colours::transparentBlack);
    g.setGradientFill (dish);
    g.fillEllipse (area);
    g.setColour (juce::Colours::black.withAlpha (0.10f));
    for (float k = 0.25f; k < 0.95f; k += 0.14f)
        g.drawEllipse (area.reduced (r * (1.0f - k)), 0.5f);
    g.setColour (juce::Colour (0xff2a2a2a));
    g.drawEllipse (area, 0.8f);
    g.setColour (juce::Colours::white.withAlpha (0.55f));
    g.drawEllipse (area.reduced (1.0f), 0.5f);
}

// A recessed slot or well cut into the panel.
void recess (juce::Graphics& g, juce::Rectangle<float> area, float corner)
{
    g.setColour (juce::Colours::white.withAlpha (0.13f));
    g.fillRoundedRectangle (area.translated (0.0f, 1.0f).expanded (0.6f), corner);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff000000), area.getX(), area.getY(),
                                             juce::Colour (0xff101010), area.getX(), area.getBottom(), false));
    g.fillRoundedRectangle (area, corner);
    g.setColour (juce::Colour (0xff2e2e2e));
    g.drawRoundedRectangle (area, corner, 0.7f);
}

// A Contenu deck key: small hardware key, optional LED.
class DeckKey : public juce::Component
{
public:
    enum Kind { caption, plain, previous, next, menu, gear };
    DeckKey (Kind k, juce::String t = {}) : kind (k), label (std::move (t)) { setMouseCursor (juce::MouseCursor::PointingHandCursor); }

    void setLit (bool on) { if (lit != on) { lit = on; repaint(); } }
    std::function<void()> onClick;

    void paint (juce::Graphics& g) override
    {
        if (kind == menu)
        {
            // three short bars straight on the bar, no key face: the plugin's own menu
            g.setColour (cn::text.withAlpha (down ? 0.9f : 0.6f));
            for (int i = 0; i < 3; ++i)
                g.fillRoundedRectangle (5.0f, 5.0f + (float) i * 5.5f, (float) getWidth() - 10.0f, 2.2f, 1.0f);
            return;
        }
        auto face = getLocalBounds().toFloat().reduced (1.0f).withTrimmedBottom (2.0f);
        g.setColour (cn::keyShadow);
        g.fillRoundedRectangle (face.translated (0.0f, 2.0f), 5.0f);
        if (down) face = face.translated (0.0f, 1.0f);
        g.setGradientFill (juce::ColourGradient (cn::keyTop, 0.0f, face.getY(), cn::keyBottom, 0.0f, face.getBottom(), false));
        g.fillRoundedRectangle (face, 5.0f);
        g.setColour (cn::keyBorder);
        g.drawRoundedRectangle (face, 5.0f, 1.0f);
        g.setColour (juce::Colours::white.withAlpha (0.08f));
        g.drawLine (face.getX() + 5.0f, face.getY() + 1.2f, face.getRight() - 5.0f, face.getY() + 1.2f, 1.0f);

        if (kind == plain)
        {
            g.setColour (cn::keyText);
            g.setFont (uiFont (10.5f, Face::bold, 0.08f));
            g.drawText (label, face, juce::Justification::centred);
        }
        else if (kind == caption)
        {
            const auto led = juce::Rectangle<float> (6.0f, 6.0f).withCentre ({ face.getX() + 11.0f, face.getCentreY() });
            if (lit)
            {
                g.setColour (cn::accent.withAlpha (0.3f));
                g.fillEllipse (led.expanded (3.0f));
            }
            g.setColour (lit ? cn::accent : cn::ledOff);
            g.fillEllipse (led);
            g.setColour (cn::keyText);
            g.setFont (uiFont (10.5f, Face::bold, 0.08f));
            g.drawText (label, face.withTrimmedLeft (18.0f), juce::Justification::centred);
        }
        else if (kind == gear)
        {
            // the settings cog (docs: Origin's settings standard): 8 teeth, amber while the sheet is open
            const auto c = face.getCentre();
            juce::Path cog;
            const int teeth = 8;
            for (int i = 0; i < teeth * 4; ++i)
            {
                const float a = (float) i / (float) (teeth * 4) * juce::MathConstants<float>::twoPi - 0.2f;
                const float radius = (i % 4) < 2 ? 7.2f : 5.2f;
                const juce::Point<float> pt (c.x + radius * std::sin (a), c.y - radius * std::cos (a));
                if (i == 0) cog.startNewSubPath (pt); else cog.lineTo (pt);
            }
            cog.closeSubPath();
            cog.addEllipse (c.x - 2.4f, c.y - 2.4f, 4.8f, 4.8f);
            cog.setUsingNonZeroWinding (false);
            g.setColour (lit ? cn::accent : cn::keyText);
            g.fillPath (cog);
        }
        else
        {
            const auto c = face.getCentre();
            const float d = kind == previous ? -1.0f : 1.0f;
            juce::Path p;
            p.addTriangle (c.x + d * 4.0f, c.y, c.x - d * 3.0f, c.y - 4.5f, c.x - d * 3.0f, c.y + 4.5f);
            g.setColour (cn::keyText);
            g.fillPath (p);
        }
    }

    void mouseDown (const juce::MouseEvent&) override { down = true; repaint(); }
    void mouseUp (const juce::MouseEvent& e) override
    {
        down = false; repaint();
        if (contains (e.getPosition()) && onClick) onClick();
    }

private:
    Kind kind;
    juce::String label;
    bool lit = false, down = false;
};

// The Contenu mark: a ring open to the right with a dot in the middle.
void drawMark (juce::Graphics& g, juce::Rectangle<float> box, juce::Colour colour)
{
    const float size = juce::jmin (box.getWidth(), box.getHeight());
    const auto c = box.getCentre();
    const float gap = juce::MathConstants<float>::pi * 40.0f / 180.0f;
    juce::Path arc;
    arc.addCentredArc (c.x, c.y, size * 0.34f, size * 0.34f, 0.0f, juce::MathConstants<float>::halfPi + gap,
                       juce::MathConstants<float>::halfPi + juce::MathConstants<float>::twoPi - gap, true);
    g.setColour (colour);
    g.strokePath (arc, juce::PathStrokeType (size * 0.13f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.fillEllipse (juce::Rectangle<float> (size * 0.26f, size * 0.26f).withCentre (c));
}
} // namespace

//==============================================================================
RenegadeFonts::RenegadeFonts()
    : sans (juce::Typeface::createSystemTypefaceFor (FontData::InterRegular_ttf, FontData::InterRegular_ttfSize)),
      sansBold (juce::Typeface::createSystemTypefaceFor (FontData::InterSemiBold_ttf, FontData::InterSemiBold_ttfSize)),
      display (juce::Typeface::createSystemTypefaceFor (FontData::InterDisplaySemiBold_ttf, FontData::InterDisplaySemiBold_ttfSize)),
      mono (juce::Typeface::createSystemTypefaceFor (FontData::JetBrainsMonoMedium_ttf, FontData::JetBrainsMonoMedium_ttfSize)),
      title (juce::Typeface::createSystemTypefaceFor (FontData::MichromaRegular_ttf, FontData::MichromaRegular_ttfSize))
{
}

PanelLookAndFeel::PanelLookAndFeel()
{
    setColour (juce::ComboBox::textColourId, cn::lcdBright);
    setColour (juce::PopupMenu::backgroundColourId, cn::panel);
    setColour (juce::PopupMenu::textColourId, cn::text);
    setColour (juce::PopupMenu::headerTextColourId, cn::muted);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, cn::selection);
    setColour (juce::PopupMenu::highlightedTextColourId, cn::text);
}

void PanelLookAndFeel::drawComboBox (juce::Graphics& g, int width, int height, bool, int, int, int, int, juce::ComboBox&)
{
    juce::Path arrow;
    const float cx = (float) width - 9.0f, cy = (float) height * 0.5f;
    arrow.addTriangle (cx - 4.0f, cy - 2.0f, cx + 4.0f, cy - 2.0f, cx, cy + 3.0f);
    g.setColour (cn::lcdDim);
    g.fillPath (arrow);
}

juce::Font PanelLookAndFeel::getComboBoxFont (juce::ComboBox&) { return uiFont (13.5f, Face::mono); }

void PanelLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& label)
{
    label.setBounds (0, 0, box.getWidth() - 18, box.getHeight());
    label.setFont (getComboBoxFont (box));
}

juce::Font PanelLookAndFeel::getPopupMenuFont() { return uiFont (14.0f, Face::sans); }

void PanelLookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int width, int height)
{
    g.fillAll (cn::panel);
    g.setColour (cn::keyBorder);
    g.drawRect (0, 0, width, height);
}

void PanelLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height, float pos,
                                         float startAngle, float endAngle, juce::Slider&)
{
    const auto bounds = juce::Rectangle<int> (x, y, width, height).toFloat();
    const auto centre = bounds.getCentre();
    const float radius = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f - 14.0f;
    const float angle = startAngle + pos * (endAngle - startAngle);
    auto circle = [centre] (float r) { return juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (centre); };

    g.setColour (legend);
    for (int i = 0; i <= 10; ++i)
    {
        const float a = startAngle + (float) i / 10.0f * (endAngle - startAngle);
        const auto dir = juce::Point<float> (std::sin (a), -std::cos (a));
        g.drawLine ({ centre + dir * (radius + 2.5f), centre + dir * (radius + (i % 5 == 0 ? 7.5f : 5.5f)) }, i % 5 == 0 ? 1.6f : 1.0f);
    }

    // shadow thrown down and to the right
    softShadow (g, circle (radius * 1.25f).translated (radius * 0.14f, radius * 0.3f), 0.8f);

    // flared skirt: glossy black, with the light catching it top left and a little bottom right
    juce::ColourGradient skirt (juce::Colour (0xff2c2c2c), centre.x - radius * 0.5f, centre.y - radius,
                                juce::Colour (0xff040404), centre.x + radius * 0.4f, centre.y + radius, false);
    g.setGradientFill (skirt);
    g.fillEllipse (circle (radius));
    const int n = 90;
    const float step = juce::MathConstants<float>::twoPi / (float) n;
    for (int i = 0; i < n; ++i)
    {
        const float a = ((float) i + 0.5f) * step;
        const float main = std::pow (juce::jmax (0.0f, std::cos (a - juce::MathConstants<float>::pi * 1.75f)), 10.0f);
        const float back = std::pow (juce::jmax (0.0f, std::cos (a - juce::MathConstants<float>::pi * 0.75f)), 10.0f);
        const float alpha = main * 0.42f + back * 0.16f;
        if (alpha < 0.01f) continue;
        juce::Path wedge;
        wedge.addPieSegment (circle (radius * 0.97f), (float) i * step, (float) (i + 1) * step + 0.02f, 0.66f);
        g.setColour (juce::Colours::white.withAlpha (alpha));
        g.fillPath (wedge);
    }
    g.setColour (juce::Colours::black);
    g.drawEllipse (circle (radius), 0.8f);

    // the tapered body the cap sits on
    const float body = radius * 0.62f;
    softShadow (g, circle (body * 1.2f).translated (body * 0.1f, body * 0.22f), 0.75f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff383838), centre.x - body * 0.6f, centre.y - body,
                                             juce::Colour (0xff070707), centre.x + body * 0.5f, centre.y + body, false));
    g.fillEllipse (circle (body));
    g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.4f), centre.x - body, centre.y - body,
                                             juce::Colours::transparentWhite, centre.x + body * 0.2f, centre.y + body * 0.2f, false));
    g.drawEllipse (circle (body - 0.5f), 0.9f);

    // spun aluminium cap with its pointer line
    const auto dir = juce::Point<float> (std::sin (angle), -std::cos (angle));
    const float cap = radius * 0.52f;
    spunCap (g, centre, cap);
    g.setColour (juce::Colour (0xff141414));
    g.drawLine ({ centre + dir * (cap * 0.12f), centre + dir * (cap * 0.97f) }, 1.8f);
}

void PanelLookAndFeel::drawLinearSlider (juce::Graphics& g, int x, int y, int width, int height, float sliderPos,
                                         float, float, juce::Slider::SliderStyle, juce::Slider&)
{
    const float cx = (float) x + (float) width * 0.5f;
    recess (g, juce::Rectangle<float> (cx - 2.0f, (float) y - 4.0f, 4.0f, (float) height + 8.0f), 2.0f);

    // seen from straight above: only the top of the round stem shows, a metal rim around the blue cap
    const juce::Point<float> c (cx, sliderPos);
    const float r = 7.4f;
    auto circle = [c] (float radius) { return juce::Rectangle<float> (radius * 2.0f, radius * 2.0f).withCentre (c); };
    softShadow (g, circle (r * 1.75f).translated (2.5f, 5.0f), 0.8f);
    softShadow (g, circle (r * 1.25f).translated (0.5f, 1.5f), 0.7f);

    juce::ColourGradient rim (juce::Colour (0xfffafaf7), c.x - r * 0.7f, c.y - r * 0.7f, juce::Colour (0xff575755), c.x + r * 0.7f, c.y + r * 0.7f, false);
    rim.addColour (0.45, juce::Colour (0xffc4c4c0));
    g.setGradientFill (rim);
    g.fillEllipse (circle (r));
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.drawEllipse (circle (r), 0.6f);
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.drawEllipse (circle (r - 1.9f), 0.7f);

    // domed blue cap: bright where the light falls, deep at the far edge
    const float rb = r - 2.1f;
    juce::ColourGradient cap (capBlue.brighter (0.9f), c.x - rb * 0.45f, c.y - rb * 0.5f, capBlue.darker (0.75f), c.x + rb * 0.9f, c.y + rb * 0.9f, true);
    cap.addColour (0.45, capBlue);
    g.setGradientFill (cap);
    g.fillEllipse (circle (rb));
    g.setColour (juce::Colours::white.withAlpha (0.92f));
    g.drawLine (c.x - rb + 1.2f, c.y, c.x + rb - 1.2f, c.y, 1.2f);
    g.setColour (juce::Colours::white.withAlpha (0.5f));
    g.fillEllipse (c.x - rb * 0.55f, c.y - rb * 0.7f, rb * 0.6f, rb * 0.32f);
}

//==============================================================================
LeverSwitch::LeverSwitch (juce::RangedAudioParameter& param, int numPositions)
    : parameter (param), positions (numPositions),
      attachment (param, [this] (float v) { current = juce::roundToInt (v); repaint(); if (onChange) onChange(); })
{
    attachment.sendInitialUpdate();
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void LeverSwitch::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const auto pivot = b.getCentre();
    recess (g, juce::Rectangle<float> (b.getWidth() - 10.0f, 11.0f).withCentre (pivot), 3.0f);

    const float t = positions > 1 ? (float) current / (float) (positions - 1) : 0.0f;
    const float dx = (t - 0.5f) * 2.0f * (b.getWidth() * 0.5f - 11.5f);
    const float r = 5.6f;
    const juce::Point<float> tip (pivot.x + dx, pivot.y);

    // the stem leans to the chosen side; in the middle it points straight at you
    softShadow (g, juce::Rectangle<float> (std::abs (dx) + 20.0f, 14.0f).withCentre ({ pivot.x + dx * 0.5f + 2.0f, pivot.y + 5.0f }), 0.65f);
    if (std::abs (dx) >= 0.5f)
    {
        juce::Path stem;
        stem.startNewSubPath (pivot);
        stem.lineTo (tip);
        juce::ColourGradient metal (juce::Colour (0xfff2f2ef), 0.0f, pivot.y - r, juce::Colour (0xff585856), 0.0f, pivot.y + r, false);
        metal.addColour (0.35, juce::Colour (0xffcfcfcb));
        metal.addColour (0.7, juce::Colour (0xff8c8c89));
        g.setGradientFill (metal);
        g.strokePath (stem, juce::PathStrokeType (r * 2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }
    const auto face = juce::Rectangle<float> (r * 2.0f, r * 2.0f).withCentre (tip);
    juce::ColourGradient end (juce::Colour (0xffffffff), tip.x - 1.5f, tip.y - 2.0f, juce::Colour (0xff8a8a87), tip.x + r, tip.y + r, true);
    g.setGradientFill (end);
    g.fillEllipse (face);
    g.setColour (juce::Colours::black.withAlpha (0.35f));
    g.drawEllipse (face, 0.5f);
}

void LeverSwitch::pick (const juce::MouseEvent& e)
{
    const float t = juce::jlimit (0.0f, 1.0f, ((float) e.x - 8.0f) / juce::jmax (1.0f, (float) getWidth() - 16.0f));
    const int index = juce::roundToInt (t * (float) (positions - 1));
    if (index != current)
        attachment.setValueAsCompleteGesture ((float) index);
}

void LeverSwitch::mouseDown (const juce::MouseEvent& e)
{
    if (positions == 2 && ! e.mouseWasDraggedSinceMouseDown())
    {
        attachment.setValueAsCompleteGesture (current == 0 ? 1.0f : 0.0f);
        return;
    }
    pick (e);
}

void LeverSwitch::mouseDrag (const juce::MouseEvent& e)
{
    if (positions > 2) pick (e);
}

//==============================================================================
WheelControl::WheelControl (juce::RangedAudioParameter& param, bool springsBack, std::function<float()> extra)
    : parameter (param), spring (springsBack), extraValue (std::move (extra)),
      attachment (param, [this] (float v) { value = v; repaint(); if (onChange) onChange(); })
{
    attachment.sendInitialUpdate();
}

float WheelControl::shown() const
{
    const auto range = parameter.getNormalisableRange();
    return juce::jlimit (range.start, range.end, value + (extraValue ? extraValue() : 0.0f));
}

void WheelControl::refresh()
{
    const float s = shown();
    if (std::abs (s - lastShown) > 0.002f) repaint();
}

void WheelControl::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    recess (g, b.reduced (0.5f, 1.0f), 5.0f);

    // a cylinder seen from the front: it curves away at the top and bottom
    const auto wheel = b.reduced (5.0f, 5.0f);
    juce::ColourGradient body (juce::Colour (0xff2c2a22), 0.0f, wheel.getY(), juce::Colour (0xff24221c), 0.0f, wheel.getBottom(), false);
    body.addColour (0.18, juce::Colour (0xff8d8873));
    body.addColour (0.42, juce::Colour (0xfff6f1df));
    body.addColour (0.60, juce::Colour (0xffe2dcc8));
    body.addColour (0.85, juce::Colour (0xff7d7865));
    g.setGradientFill (body);
    g.fillRoundedRectangle (wheel, 2.5f);

    const auto range = parameter.getNormalisableRange();
    lastShown = shown();
    const float norm = (lastShown - range.start) / (range.end - range.start);

    g.saveState();
    g.reduceClipRegion (wheel.toNearestInt());
    const float R = wheel.getHeight() * 0.5f, cy = wheel.getCentreY();
    const float ribStep = 0.16f, turn = (norm - 0.5f) * 1.5f;
    const float phase = std::fmod (turn, ribStep);
    for (float a = -1.5f + phase; a < 1.5f; a += ribStep)
    {
        const float yy = cy - R * std::sin (a), facing = std::cos (a);
        g.setColour (juce::Colour (0xff4a4636).withAlpha (0.25f + 0.5f * facing));
        g.drawLine (wheel.getX() + 1.0f, yy, wheel.getRight() - 1.0f, yy, 0.6f + 1.2f * facing);
        g.setColour (juce::Colours::white.withAlpha (0.35f * facing));
        g.drawLine (wheel.getX() + 1.0f, yy + 1.2f * facing, wheel.getRight() - 1.0f, yy + 1.2f * facing, 0.5f);
    }
    // finger notch
    const float na = juce::jlimit (-1.3f, 1.3f, turn), ny = cy - R * std::sin (na), nh = 2.0f + 5.0f * std::cos (na);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff0c0c0a), 0.0f, ny - nh * 0.5f, juce::Colour (0xff4b4739), 0.0f, ny + nh * 0.5f, false));
    g.fillRoundedRectangle (wheel.getX() + 3.0f, ny - nh * 0.5f, wheel.getWidth() - 6.0f, nh, 1.5f);
    // side shading
    g.setGradientFill (juce::ColourGradient (juce::Colours::black.withAlpha (0.35f), wheel.getX(), 0.0f, juce::Colours::transparentBlack, wheel.getX() + 5.0f, 0.0f, false));
    g.fillRect (wheel);
    g.setGradientFill (juce::ColourGradient (juce::Colours::black.withAlpha (0.35f), wheel.getRight(), 0.0f, juce::Colours::transparentBlack, wheel.getRight() - 5.0f, 0.0f, false));
    g.fillRect (wheel);
    g.restoreState();
}

void WheelControl::mouseDown (const juce::MouseEvent&)
{
    dragStart = value;
    attachment.beginGesture();
}

void WheelControl::mouseDrag (const juce::MouseEvent& e)
{
    const auto range = parameter.getNormalisableRange();
    const float delta = (float) -e.getDistanceFromDragStartY() / juce::jmax (1.0f, (float) getHeight() - 16.0f) * (range.end - range.start);
    attachment.setValueAsPartOfGesture (juce::jlimit (range.start, range.end, dragStart + delta));
}

void WheelControl::mouseUp (const juce::MouseEvent&)
{
    if (spring) attachment.setValueAsPartOfGesture (0.0f);
    attachment.endGesture();
}

namespace
{
//==============================================================================
// Settings that are not on the instrument's panel: one row per parameter (layout: Origin's settings standard).
class SettingRow : public juce::Component
{
public:
    SettingRow (juce::RangedAudioParameter& p, juce::String n, juce::LookAndFeel& menus)
        : param (p), name (std::move (n)), menuLook (menus),
          isChoice (dynamic_cast<juce::AudioParameterChoice*> (&p) != nullptr), isSwitch (dynamic_cast<juce::AudioParameterBool*> (&p) != nullptr),
          attachment (p, [this] (float v) { value = v; repaint(); })
    {
        attachment.sendInitialUpdate();
        setMouseCursor (isChoice || isSwitch ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::LeftRightResizeCursor);
    }

    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat().reduced (14.0f, 0.0f);
        const float norm = param.convertTo0to1 (value);
        g.setColour (cn::text);
        g.setFont (uiFont (9.5f, Face::bold, 0.1f));
        g.drawText (name, r.withTrimmedBottom (5.0f), juce::Justification::centredLeft);
        g.setColour (isSwitch && norm < 0.5f ? cn::muted : cn::lcdBright);
        g.setFont (uiFont (11.5f, Face::mono));
        g.drawText (param.getText (norm, 24).toUpperCase(), r.withTrimmedBottom (5.0f), juce::Justification::centredRight);
        const auto track = juce::Rectangle<float> (r.getX(), r.getBottom() - 6.0f, r.getWidth(), 2.0f);
        g.setColour (cn::rule);
        g.fillRoundedRectangle (track, 1.0f);
        if (! isChoice && ! isSwitch)
        {
            g.setColour (cn::accent);
            g.fillRoundedRectangle (track.withWidth (track.getWidth() * norm), 1.0f);
        }
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (isSwitch)
            attachment.setValueAsCompleteGesture (value > 0.5f ? 0.0f : 1.0f);
        else if (isChoice)
        {
            juce::PopupMenu menu;
            menu.setLookAndFeel (&menuLook);
            const auto& choices = static_cast<juce::AudioParameterChoice&> (param).choices;
            for (int i = 0; i < choices.size(); ++i)
                menu.addItem (i + 1, choices[i], true, i == juce::roundToInt (value));
            juce::Component::SafePointer<SettingRow> safe (this);
            menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this).withMinimumWidth (140),
                                [safe] (int result) { if (result > 0 && safe != nullptr) safe->attachment.setValueAsCompleteGesture ((float) (result - 1)); });
        }
        else
        {
            startNorm = param.convertTo0to1 (value);
            lastX = e.position.x;
            attachment.beginGesture();
            dragging = true;
        }
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (! dragging) return;
        startNorm = juce::jlimit (0.0f, 1.0f, startNorm + (e.position.x - lastX) / juce::jmax (1.0f, (float) getWidth() - 28.0f) * (e.mods.isShiftDown() ? 0.125f : 1.0f));
        lastX = e.position.x;
        attachment.setValueAsPartOfGesture (param.convertFrom0to1 (startNorm));
    }

    void mouseUp (const juce::MouseEvent&) override
    {
        if (dragging) attachment.endGesture();
        dragging = false;
    }

    void mouseDoubleClick (const juce::MouseEvent&) override
    {
        if (! isChoice && ! isSwitch)
            attachment.setValueAsCompleteGesture (param.convertFrom0to1 (param.getDefaultValue()));
    }

private:
    juce::RangedAudioParameter& param;
    juce::String name;
    juce::LookAndFeel& menuLook;
    bool isChoice, isSwitch, dragging = false;
    float value = 0.0f, startNorm = 0.0f, lastX = 0.0f;
    juce::ParameterAttachment attachment;
};

class SettingsSheet : public juce::Component
{
public:
    SettingsSheet (RenegadeProcessor& p, juce::LookAndFeel& menus)
    {
        setComponentID ("settings");
        int y = 34;
        const auto heading = [this, &y] (const char* text) { y += headings.isEmpty() ? 0 : 8; headings.add ({ text, y }); y += 26; };
        const auto row = [this, &p, &menus, &y] (const char* id, const char* name)
        {
            auto* r = rows.add (new SettingRow (*p.apvts.getParameter (id), name, menus));
            r->setBounds (0, y, width, 26);
            addAndMakeVisible (r);
            y += 26;
        };
        heading ("THIS PROGRAM");
        row (ids::velToLoudness, "VELOCITY TO LOUDNESS");
        row (ids::velToFilter, "VELOCITY TO FILTER");
        heading ("INSTRUMENT");
        row (ids::bendRange, "BEND RANGE");
        row (ids::drift, "DRIFT");
        setSize (width, y + 8);
    }

    std::function<void()> onClose;
    static constexpr int width = 296;

    void paint (juce::Graphics& g) override
    {
        const auto r = getLocalBounds().toFloat();
        g.setColour (cn::panel);
        g.fillRoundedRectangle (r, 8.0f);
        g.setColour (cn::keyBorder);
        g.drawRoundedRectangle (r.reduced (0.5f), 8.0f, 1.0f);
        g.setColour (cn::text);
        g.setFont (uiFont (12.0f, Face::display, 0.24f));
        g.drawText ("SETTINGS", juce::Rectangle<float> (14.0f, 0.0f, 200.0f, 32.0f), juce::Justification::centredLeft);
        g.setColour (cn::muted);
        g.drawLine (r.getRight() - 22.0f, 12.0f, r.getRight() - 14.0f, 20.0f, 1.4f);
        g.drawLine (r.getRight() - 22.0f, 20.0f, r.getRight() - 14.0f, 12.0f, 1.4f);
        for (const auto& h : headings)
        {
            g.setColour (cn::accent);
            g.setFont (uiFont (10.5f, Face::bold, 0.16f));
            g.drawText (h.text, juce::Rectangle<float> (14.0f, (float) h.y, 200.0f, 20.0f), juce::Justification::centredLeft);
            g.setColour (cn::accent.withAlpha (0.35f));
            g.fillRect (14.0f, (float) h.y + 21.0f, r.getWidth() - 28.0f, 1.0f);
        }
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        if (e.position.x > (float) getWidth() - 32.0f && e.position.y < 32.0f && onClose) onClose();
    }

private:
    struct Heading { const char* text; int y; };
    juce::Array<Heading> headings;
    juce::OwnedArray<SettingRow> rows;
};
} // namespace

//==============================================================================
class RenegadeEditor::Panel : public juce::Component
{
public:
    Panel (RenegadeProcessor& p, juce::LookAndFeel& menus)
        : proc (p),
          keyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard),
          pitchWheel (*p.apvts.getParameter (ids::bend), true, [&p] { return p.midiBend.load(); }),
          modWheel (*p.apvts.getParameter (ids::mod), false, [&p] { return p.midiMod.load(); }),
          sheet (p, menus)
    {
        setOpaque (true);
        const int py = topBar;

        // Positions follow the original panel, measured from a photo.
        addKnob (ids::tune, 214, py + 61, 68);
        addKnob (ids::glide, 214, py + 202, 68);
        addKnob (ids::rate, 352, py + 66, 68);
        addKnob (ids::interval, 562, py + 204, 68);
        addKnob (ids::kbdTrack, 733, py + 204, 68);
        addKnob (ids::volume, 948, py + 66, 68);

        addFader (ids::attack, 712, py + 40, 64);
        addFader (ids::decay, 867, py + 40, 64);
        addFader (ids::cutoff, 789, py + 175, 68);
        addFader (ids::emphasis, 831, py + 175, 68);
        addFader (ids::contourAmt, 873, py + 175, 68);
        addFader (ids::osc1, 938, py + 178, 65);
        addFader (ids::osc2, 991, py + 178, 65);
        addFader (ids::noise, 1044, py + 178, 65);

        addLever (ids::shape, 3, 313, py + 137, 46);
        addLever (ids::oscMod, 2, 409, py + 137, 46);
        addLever (ids::autoTrig, 2, 313, py + 206, 46);
        addLever (ids::vcfMod, 2, 409, py + 206, 46);
        addLever (ids::sync, 3, 555, py + 66, 46);
        addLever (ids::octave, 3, 484, py + 137, 46);
        addLever (ids::waveform, 2, 639, py + 137, 46);
        addLever (ids::sustain, 2, 792, py + 58, 46);
        addLever (ids::vcaMode, 3, 792, py + 108, 46);

        pitchWheel.setBounds (49, py + 49, 30, 132);
        modWheel.setBounds (129, py + 49, 30, 132);
        pitchWheel.onChange = [this] { showValue (ids::bend); };
        modWheel.onChange = [this] { showValue (ids::mod); };
        addAndMakeVisible (pitchWheel);
        addAndMakeVisible (modWheel);

        refreshPresets();
        presets.onChange = [this]
        {
            const int id = presets.getSelectedId();
            if (id >= firstUserPresetId) proc.loadUserPreset (presets.getText());
            else if (id > 0) proc.setCurrentProgram (id - 1);
            readout = {}; repaint (lcdArea);
        };
        presets.setBounds (lcdArea.getX() + 10, lcdArea.getY() + 1, presetBoxWidth, lcdArea.getHeight() - 2);
        addAndMakeVisible (presets);

        previousKey.setBounds (196, 6, 30, 28);
        nextKey.setBounds (228, 6, 30, 28);
        previousKey.onClick = [this] { stepPreset (-1); };
        nextKey.onClick = [this] { stepPreset (1); };
        addAndMakeVisible (previousKey);
        addAndMakeVisible (nextKey);

        saveKey.setBounds (760, 6, 58, 28);
        saveKey.onClick = [this] { if (onSave) onSave(); };
        addAndMakeVisible (saveKey);
        keysKey.setBounds (824, 6, 68, 28);
        keysKey.onClick = [this] { if (onToggleKeys) onToggleKeys(); };
        addAndMakeVisible (keysKey);
        settingsKey.setBounds (898, 6, 32, 28);
        settingsKey.onClick = [this] { showSettings (! sheet.isVisible()); };
        addAndMakeVisible (settingsKey);
        menuKey.setBounds (RenegadeEditor::baseWidth - 40, 9, 28, 22);   // top right
        menuKey.onClick = [this] { if (onMenu) onMenu (menuKey); };
        addAndMakeVisible (menuKey);

        sheet.setTopLeftPosition (RenegadeEditor::baseWidth - 12 - SettingsSheet::width, topBar + 6);
        sheet.onClose = [this] { showSettings (false); };
        addChildComponent (sheet);
        addMouseListener (this, true); // a click on the panel closes the sheet

        keyboard.setAvailableRange (36, 96);   // five octaves, as the other Contenu instruments
        keyboard.setOctaveForMiddleC (3);      // middle C is C3, as in Cubase
        keyboard.setKeyWidth ((float) RenegadeEditor::baseWidth / 36.0f);
        keyboard.setScrollButtonsVisible (false);
        keyboard.setColour (juce::MidiKeyboardComponent::blackNoteColourId, juce::Colour (0xff101010));
        keyboard.setColour (juce::MidiKeyboardComponent::whiteNoteColourId, juce::Colour (0xfff4f1e8));
        keyboard.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, cn::accent.withAlpha (0.7f));
        keyboard.setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, cn::accent.withAlpha (0.2f));
        keyboard.setColour (juce::MidiKeyboardComponent::keySeparatorLineColourId, juce::Colour (0xff3a3a3a));
        keyboard.setBounds (0, topBar + panelHeight, RenegadeEditor::baseWidth, RenegadeEditor::keysHeight);
        addChildComponent (keyboard);

        ready = true;
    }

    std::function<void()> onToggleKeys, onSave;
    std::function<void (juce::Component&)> onMenu;

    void showSettings (bool on)
    {
        sheet.setVisible (on);
        settingsKey.setLit (on);
        if (on) sheet.toFront (false);
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        auto* c = e.eventComponent;
        if (sheet.isVisible() && c != &sheet && ! sheet.isParentOf (c) && c != &settingsKey)
            showSettings (false);
    }

    // Fills the preset menu: the factory groups, then your own presets, and shows the current one.
    void refreshPresets()
    {
        presets.clear (juce::dontSendNotification);
        for (int i = 0; i < proc.getNumPrograms(); ++i)
        {
            if (const char* heading = rogue::presetGroupStartingAt (i))
                presets.addSectionHeading (heading);
            presets.addItem (proc.getProgramName (i), i + 1);
        }
        const auto mine = RenegadeProcessor::userPresetNames();
        if (! mine.isEmpty())
            presets.addSectionHeading ("Your presets");
        for (int i = 0; i < mine.size(); ++i)
            presets.addItem (mine[i], firstUserPresetId + i);

        const int user = mine.indexOf (proc.currentUserPreset);
        presets.setSelectedId (user >= 0 ? firstUserPresetId + user : proc.getCurrentProgram() + 1, juce::dontSendNotification);
    }

    void setKeysVisible (bool on)
    {
        keyboard.setVisible (on);
        keysKey.setLit (on);
    }

    void tick()
    {
        pitchWheel.refresh();
        modWheel.refresh();
        const float lamp = proc.contourLevel.load();
        if (std::abs (lamp - lampLevel) > 0.01f)
        {
            lampLevel = lamp;
            repaint (1010, topBar + 36, 48, 48);
        }
    }

    void paint (juce::Graphics& g) override
    {
        const float wanted = std::ceil (juce::jlimit (1.0f, 3.0f, g.getInternalContext().getPhysicalPixelScaleFactor()) * 4.0f) / 4.0f;
        if (background.isNull() || std::abs (wanted - backgroundScale) > 0.01f)
            renderBackground (wanted);
        g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
        g.drawImage (background, juce::Rectangle<float> (0.0f, 0.0f, (float) RenegadeEditor::baseWidth, (float) (topBar + panelHeight)));

        // LCD: the last control touched, right of the preset name
        const auto text = lcdArea.withTrimmedLeft (presetBoxWidth + 20).withTrimmedRight (12);
        if (readout.isEmpty())
        {
            g.setColour (cn::lcdDim.withAlpha (0.7f));
            g.setFont (uiFont (9.5f, Face::mono, 0.12f));
            g.drawText ("MONOPHONIC SYNTHESIZER", text, juce::Justification::centredRight);
        }
        else
        {
            g.setColour (cn::lcdText);
            g.setFont (uiFont (12.5f, Face::mono));
            g.drawText (readout, text, juce::Justification::centredRight);
        }

        // contour lamp: amber, the "live" colour
        const juce::Point<float> c (1034.0f, (float) topBar + 60.0f);
        const auto lens = juce::Rectangle<float> (11.0f, 11.0f).withCentre (c);
        const float glow = lampLevel;
        if (glow > 0.02f)
        {
            juce::ColourGradient halo (cn::accent.withAlpha (0.55f * glow), c.x, c.y, cn::accent.withAlpha (0.0f), c.x + 20.0f, c.y, true);
            g.setGradientFill (halo);
            g.fillEllipse (lens.expanded (15.0f));
        }
        juce::ColourGradient lit (juce::Colour (0xff4a2408).interpolatedWith (juce::Colour (0xffffd9a0), glow), c.x - 1.5f, c.y - 2.0f,
                                  juce::Colour (0xff2a1404).interpolatedWith (cn::accent, glow), c.x + 5.0f, c.y + 5.0f, true);
        g.setGradientFill (lit);
        g.fillEllipse (lens);
        g.setColour (juce::Colours::white.withAlpha (0.35f + 0.3f * glow));
        g.fillEllipse (c.x - 3.2f, c.y - 3.6f, 3.4f, 2.4f);
    }

private:
    void stepPreset (int delta)
    {
        const int n = presets.getNumItems();
        if (n > 0)
            presets.setSelectedItemIndex ((presets.getSelectedItemIndex() + delta + n) % n);
    }

    void renderBackground (float scale)
    {
        backgroundScale = scale;
        const int w = RenegadeEditor::baseWidth, h = topBar + panelHeight;
        background = juce::Image (juce::Image::RGB, juce::roundToInt ((float) w * scale), juce::roundToInt ((float) h * scale), false);
        juce::Graphics g (background);
        g.addTransform (juce::AffineTransform::scale (scale));

        // ---- the panel: black textured paint, lit from above
        g.fillAll (panelBlack);
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.06f), 0.0f, (float) topBar,
                                                 juce::Colours::black.withAlpha (0.25f), 0.0f, (float) h, false));
        g.fillRect (0, topBar, w, panelHeight);
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.05f), 180.0f, (float) topBar,
                                                 juce::Colours::transparentWhite, 520.0f, (float) h, false));
        g.fillRect (0, topBar, w, panelHeight);
        g.saveState();
        g.addTransform (juce::AffineTransform::scale (0.5f));
        g.setTiledImageFill (grain(), 0, 0, 1.0f);
        g.fillRect (0, topBar * 2, w * 2, panelHeight * 2);
        g.restoreState();
        for (int side = 0; side < 2; ++side)
        {
            const float x0 = side == 0 ? 0.0f : (float) w, x1 = side == 0 ? 9.0f : (float) w - 9.0f;
            g.setGradientFill (juce::ColourGradient (juce::Colours::black.withAlpha (0.55f), x0, 0.0f, juce::Colours::transparentBlack, x1, 0.0f, false));
            g.fillRect (side == 0 ? 0 : w - 9, topBar, 9, panelHeight);
        }
        g.setGradientFill (juce::ColourGradient (juce::Colours::black.withAlpha (0.6f), 0.0f, (float) h, juce::Colours::transparentBlack, 0.0f, (float) h - 8.0f, false));
        g.fillRect (0, h - 8, w, 8);

        // ---- top bar (Contenu): badge, keys, LCD, maker
        g.setGradientFill (juce::ColourGradient (cn::panel, 0.0f, 0.0f, cn::background, 0.0f, (float) topBar, false));
        g.fillRect (0, 0, w, topBar);
        g.setColour (cn::keyBorder);
        g.fillRect (0, topBar - 1, w, 1);
        g.setGradientFill (juce::ColourGradient (juce::Colours::black.withAlpha (0.55f), 0.0f, (float) topBar, juce::Colours::transparentBlack, 0.0f, (float) topBar + 7.0f, false));
        g.fillRect (0, topBar, w, 7);

        g.setColour (contenu::colours::dots::renegade);
        g.fillEllipse (16.0f, (float) topBar * 0.5f - 4.0f, 8.0f, 8.0f);
        g.setColour (cn::text);
        g.setFont (uiFont (13.5f, Face::display, 0.32f));
        g.drawText ("RENEGADE", 33, 0, 220, topBar, juce::Justification::centredLeft);

        const auto lcd = lcdArea.toFloat();
        g.setColour (juce::Colours::white.withAlpha (0.08f));
        g.fillRoundedRectangle (lcd.translated (0.0f, 1.0f), 7.0f);
        g.setColour (cn::lcdBg);
        g.fillRoundedRectangle (lcd, 7.0f);
        g.setGradientFill (juce::ColourGradient (juce::Colours::black.withAlpha (0.45f), 0.0f, lcd.getY(), juce::Colours::transparentBlack, 0.0f, lcd.getY() + 6.0f, false));
        g.fillRoundedRectangle (lcd, 7.0f);
        g.setColour (cn::keyBorder);
        g.drawRoundedRectangle (lcd, 7.0f, 1.0f);

        // the maker, quiet, right-aligned next to the menu
        {
            const auto quiet = cn::text.withAlpha (0.38f);
            const float right = (float) (RenegadeEditor::baseWidth - 12 - 28 - 10);
            drawMark (g, { right - 76.0f, 11.0f, 18.0f, 18.0f }, quiet);
            g.setColour (quiet);
            g.setFont (uiFont (13.0f, Face::display, 0.02f));
            g.drawText ("contenu", juce::Rectangle<float> (right - 55.0f, 0.0f, 56.0f, (float) topBar - 1.0f), juce::Justification::centredLeft);
        }

        g.setOrigin (0, topBar);

        // ---- section frames
        frame (g, 12, 8, 263, 268, "CONTROLLERS");
        frame (g, 278, 8, 164, 268, "MODULATION");
        frame (g, 445, 8, 236, 268, "OSCILLATORS");
        frame (g, 685, 8, 218, 268, "FILTER");
        frame (g, 906, 8, 182, 268, "MIXER");
        g.setColour (legend);
        g.fillRect (685.0f, 144.2f, 218.0f, 1.6f);
        g.fillRect (917.0f, 144.2f, 159.0f, 1.6f);
        pill (g, "CONTOUR GENERATOR", 794, 145);

        // ---- controllers: maker mark where the original carries its logo, product name bottom left
        contenu::brand::drawMark (g, { 22.0f, 14.0f, 30.0f, 30.0f }, legend, contenu::colours::dots::renegade);
        label (g, "PITCH", 64, 201); label (g, "MOD", 144, 201);
        label (g, "TUNE", 214, 109);
        label (g, "0", 214, 19);
        label (g, "b", 178, 33, 10.0f); label (g, "#", 250, 33, 10.0f);
        for (int side = -1; side <= 1; side += 2)
        {
            // curved arrows from the 0 out to flat and sharp
            juce::Path arc;
            const float a0 = 0.2f * (float) side, a1 = 0.6f * (float) side;
            arc.addCentredArc (214.0f, 61.0f, 43.0f, 43.0f, 0.0f, a0, a1, true);
            g.strokePath (arc, juce::PathStrokeType (1.4f));
            const juce::Point<float> tip (214.0f + 43.0f * std::sin (a1), 61.0f - 43.0f * std::cos (a1));
            juce::Path head;
            head.addTriangle (0.0f, -3.2f, 0.0f, 3.2f, 5.5f, 0.0f);
            g.fillPath (head, juce::AffineTransform::rotation (a1 + (side > 0 ? 0.0f : juce::MathConstants<float>::pi)).translated (tip.x, tip.y));
        }
        label (g, "GLIDE", 214, 250); label (g, "0", 190, 239); label (g, "10", 239, 239);
        {
            juce::GlyphArrangement glyphs;
            glyphs.addLineOfText (titleFont (19.0f), "RENEGADE", 21.0f, 259.0f);
            juce::Path outline; glyphs.createPath (outline);
            g.setColour (legend);
            g.strokePath (outline, juce::PathStrokeType (1.0f));
        }

        // ---- modulation
        label (g, ".3", 322, 100); label (g, "3", 352, 24); label (g, "30", 383, 100);
        label (g, "RATE (Hz)", 352, 112);
        label (g, "SHAPE", 313, 120); label (g, "OSC", 409, 120);
        wave (g, 0, 294, 155); wave (g, 1, 313, 155); wave (g, 2, 333, 155);
        label (g, "OFF", 393, 155); label (g, "ON", 425, 155);
        label (g, "AUTO TRIG", 313, 189); label (g, "VCF", 409, 189);
        label (g, "OFF", 297, 224); label (g, "ON", 329, 224);
        label (g, "OFF", 393, 224); label (g, "ON", 425, 224);

        // ---- oscillators
        g.setColour (legend);
        drawTitle (g, "OSC 1", { 455.0f, 42.0f, 80.0f, 16.0f }, juce::Justification::centredLeft, 11.0f);
        drawTitle (g, "OSC 2", { 455.0f, 176.0f, 80.0f, 16.0f }, juce::Justification::centredLeft, 11.0f);
        label (g, "OFF", 532, 49); label (g, "ON", 555, 49); label (g, "CONTOURED", 603, 49);
        label (g, "SYNC", 555, 85); label (g, "OSC 2 TO OSC 1", 555, 96);
        label (g, "OCTAVE", 484, 109); label (g, "WAVEFORM", 639, 109);
        for (int row = 0; row < 2; ++row)
        {
            const int yy = row == 0 ? 121 : 155;
            label (g, "32'", 463, yy); label (g, "16'", 484, yy); label (g, "8'", 505, yy);
            wave (g, 3, 624, yy + 1); wave (g, row == 0 ? 1 : 4, 655, yy + 1);
        }
        g.setColour (legend);
        g.fillRect (514.0f, 136.0f, 100.0f, 2.0f);
        label (g, "UNISON", 499, 204); label (g, "OCTAVE", 625, 204);
        g.setColour (legend);
        g.fillRect (521.0f, 203.4f, 5.0f, 1.2f); g.fillRect (598.0f, 203.4f, 5.0f, 1.2f);
        label (g, "INTERVAL", 562, 251);

        // ---- contour generator
        label (g, "ATTACK", 714, 23); label (g, "DECAY", 867, 23);
        slotScale (g, 712, 40, 64); slotScale (g, 867, 40, 64);
        label (g, "SUSTAIN", 792, 41); label (g, "OUT", 774, 76); label (g, "IN", 810, 76);
        label (g, "VCA MODE", 792, 92);
        label (g, "CONTOUR", 751, 122); label (g, "KEYED", 792, 128); label (g, "BYPASS", 833, 122);

        // ---- filter
        label (g, "0", 709, 240); label (g, "1", 757, 240);
        label (g, "KEYBOARD", 733, 251); label (g, "TRACK", 733, 261);
        label (g, "CUTOFF", 787, 162, 8.0f); label (g, "EMPHASIS", 832, 162, 8.0f); label (g, "AMT", 874, 162, 8.0f);
        groupScale (g, 774, 884, 175, 68, false, true);

        // ---- master volume and lamp bezel
        g.setColour (legend);
        drawTitle (g, "MASTER", { 898.0f, 108.0f, 100.0f, 12.0f }, juce::Justification::centred, 9.5f);
        drawTitle (g, "VOLUME", { 898.0f, 120.0f, 100.0f, 12.0f }, juce::Justification::centred, 9.5f);
        label (g, "0", 924, 103); label (g, "10", 973, 103);
        softShadow (g, juce::Rectangle<float> (24.0f, 24.0f).withCentre ({ 1035.0f, 62.5f }), 0.6f);
        chrome (g, juce::Rectangle<float> (17.0f, 17.0f).withCentre ({ 1034.0f, 60.0f }), true);
        g.setColour (juce::Colour (0xff0a0a0a));
        g.fillEllipse (juce::Rectangle<float> (12.5f, 12.5f).withCentre ({ 1034.0f, 60.0f }));
        g.setColour (legend);
        drawTitle (g, "CONTOUR", { 984.0f, 108.0f, 100.0f, 12.0f }, juce::Justification::centred, 9.5f);

        // ---- mixer
        label (g, "OSC 1", 938, 162); label (g, "OSC 2", 991, 162); label (g, "NOISE", 1044, 162);
        groupScale (g, 926, 1057, 178, 65, true, true);
        g.setColour (panelBlack);
        g.fillRect (926.0f, 178.0f, 131.0f, 16.0f);
        g.setColour (legend);
        g.drawRect (926.0f, 178.0f, 131.0f, 16.0f, 1.8f);
        drawTitle (g, "OVER", { 938.0f, 178.0f, 53.0f, 16.0f }, juce::Justification::centred, 7.5f);
        drawTitle (g, "DRIVE", { 991.0f, 178.0f, 53.0f, 16.0f }, juce::Justification::centred, 7.5f);
    }

    // Fine grain of the black metal panel, tiled.
    // A software image on purpose: a static image of the native (Direct2D) type keeps JUCE's
    // Direct3D devices alive until the DLL unloads, and releasing them there deadlocks the host
    // (Cubase hung on Quit). Never keep a native-type juce::Image in a static.
    static const juce::Image& grain()
    {
        static const juce::Image tile = []
        {
            juce::Image img (juce::Image::ARGB, 256, 256, true, juce::SoftwareImageType());
            juce::Image::BitmapData data (img, juce::Image::BitmapData::writeOnly);
            juce::Random rng (342);
            for (int y = 0; y < img.getHeight(); ++y)
                for (int x = 0; x < img.getWidth(); ++x)
                {
                    const float v = rng.nextFloat() + rng.nextFloat() - 1.0f; // mostly small, a few specks
                    data.setPixelColour (x, y, v > 0.0f ? juce::Colours::white.withAlpha (v * v * 0.16f)
                                                        : juce::Colours::black.withAlpha (v * v * 0.6f));
                }
            return img;
        }();
        return tile;
    }

    void showValue (const char* id)
    {
        if (! ready) return;
        if (auto* param = proc.apvts.getParameter (id))
        {
            readout = param->getName (64) + ": " + param->getCurrentValueAsText();
            repaint (lcdArea);
        }
    }

    void addSlider (const char* id, juce::Slider::SliderStyle style, juce::Rectangle<int> bounds)
    {
        auto* s = sliders.add (new juce::Slider (style, juce::Slider::NoTextBox));
        s->setBounds (bounds);
        if (auto* param = proc.apvts.getParameter (id))
            s->setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));
        s->onValueChange = [this, id] { showValue (id); };
        s->onDragStart = [this, id] { showValue (id); };
        addAndMakeVisible (s);
        sliderAttachments.add (new juce::AudioProcessorValueTreeState::SliderAttachment (proc.apvts, id, *s));
    }

    void addKnob (const char* id, int cx, int cy, int size)
    {
        addSlider (id, juce::Slider::RotaryHorizontalVerticalDrag, juce::Rectangle<int> (size + 12, size + 12).withCentre ({ cx, cy }));
        sliders.getLast()->setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    }

    void addFader (const char* id, int cx, int top, int height)
    {
        addSlider (id, juce::Slider::LinearVertical, { cx - 18, top - 14, 36, height + 28 });
    }

    void addLever (const char* id, int positions, int cx, int cy, int width)
    {
        auto* l = levers.add (new LeverSwitch (*proc.apvts.getParameter (id), positions));
        l->setBounds (juce::Rectangle<int> (width, 28).withCentre ({ cx, cy + 1 }));
        l->onChange = [this, id] { showValue (id); };
        addAndMakeVisible (l);
    }

    static void frame (juce::Graphics& g, int x, int y, int w, int h, const char* title)
    {
        g.setColour (legend);
        g.drawRoundedRectangle ((float) x, (float) y, (float) w, (float) h, 7.0f, 2.0f);
        if (title != nullptr)
            pill (g, title, x + w / 2, y + h);
    }

    static void pill (juce::Graphics& g, const char* title, int cx, int cy)
    {
        const auto font = titleFont (9.5f);
        g.setFont (font);
        const int tw = juce::GlyphArrangement::getStringWidthInt (font, title) + 26;
        const auto area = juce::Rectangle<int> (tw, 15).withCentre ({ cx, cy });
        g.setColour (legend);
        g.fillRoundedRectangle (area.toFloat(), 5.0f);
        g.setColour (juce::Colour (0xff0a0a0a));
        drawTitle (g, title, area.toFloat(), juce::Justification::centred, 9.5f);
    }

    static void label (juce::Graphics& g, const char* text, int cx, int cy, float size = 8.5f)
    {
        g.setColour (legend);
        g.setFont (panelFont (size));
        g.drawText (text, cx - 50, cy - 7, 100, 14, juce::Justification::centred);
    }

    // 0 triangle, 1 square, 2 sample & hold, 3 sawtooth, 4 narrow pulse
    static void wave (juce::Graphics& g, int kind, int cx, int cy)
    {
        juce::Path p;
        const float x = (float) cx - 7.0f, y = (float) cy, h = 4.0f;
        switch (kind)
        {
            case 0: p.startNewSubPath (x, y + h); p.lineTo (x + 7, y - h); p.lineTo (x + 14, y + h); break;
            case 1: p.startNewSubPath (x, y + h); p.lineTo (x, y - h); p.lineTo (x + 7, y - h); p.lineTo (x + 7, y + h); p.lineTo (x + 14, y + h); p.lineTo (x + 14, y - h); break;
            case 2: p.startNewSubPath (x, y + 1); p.lineTo (x + 4, y + 1); p.lineTo (x + 4, y - h); p.lineTo (x + 8, y - h); p.lineTo (x + 8, y + h); p.lineTo (x + 12, y + h); p.lineTo (x + 12, y - 1); p.lineTo (x + 15, y - 1); break;
            case 3: p.startNewSubPath (x, y + h); p.lineTo (x + 12, y - h); p.lineTo (x + 12, y + h); break;
            default: p.startNewSubPath (x, y + h); p.lineTo (x + 4, y + h); p.lineTo (x + 4, y - h); p.lineTo (x + 7, y - h); p.lineTo (x + 7, y + h); p.lineTo (x + 14, y + h); break;
        }
        g.setColour (legend);
        g.strokePath (p, juce::PathStrokeType (1.3f));
    }

    // Five lines either side of one slot, numbered 10 and 0 on the left.
    static void slotScale (juce::Graphics& g, int cx, int top, int height)
    {
        label (g, "10", cx - 21, top); label (g, "0", cx - 21, top + height);
        g.setColour (legend);
        for (int i = 0; i <= 4; ++i)
        {
            const float yy = (float) top + (float) height * (float) i / 4.0f;
            g.fillRect ((float) cx - 14.0f, yy - 0.6f, 9.0f, 1.2f);
            g.fillRect ((float) cx + 5.0f, yy - 0.6f, 9.0f, 1.2f);
        }
    }

    // Five lines right across a group of slots, numbered 10, 5 and 0.
    static void groupScale (juce::Graphics& g, int x0, int x1, int top, int height, bool numbersLeft, bool numbersRight)
    {
        g.setColour (legend);
        for (int i = 0; i <= 4; ++i)
            g.fillRect ((float) x0, (float) top + (float) height * (float) i / 4.0f - 0.6f, (float) (x1 - x0), 1.2f);
        const char* numbers[] = { "10", "5", "0" };
        for (int i = 0; i < 3; ++i)
        {
            const int yy = top + height * i / 2;
            if (numbersLeft) label (g, numbers[i], x0 - 9, yy);
            if (numbersRight) label (g, numbers[i], x1 + 9, yy);
        }
    }

    RenegadeProcessor& proc;
    juce::OwnedArray<juce::Slider> sliders;
    juce::OwnedArray<juce::AudioProcessorValueTreeState::SliderAttachment> sliderAttachments;
    juce::OwnedArray<LeverSwitch> levers;
    juce::MidiKeyboardComponent keyboard;
    WheelControl pitchWheel, modWheel;
    juce::ComboBox presets;
    DeckKey previousKey { DeckKey::previous }, nextKey { DeckKey::next }, keysKey { DeckKey::caption, "KEYS" },
            saveKey { DeckKey::plain, "SAVE" }, settingsKey { DeckKey::gear }, menuKey { DeckKey::menu };
    SettingsSheet sheet;
    juce::Image background;
    float backgroundScale = 0.0f;
    juce::String readout;
    float lampLevel = 0.0f;
    bool ready = false;
};

//==============================================================================
// What Renegade shows of itself: About box, the standalone app's title bar and settings panel.
static contenu::brand::Product renegadeProduct()
{
    return { "Renegade", "A monophonic synthesizer after a 1981 two-oscillator classic",
             juce::String ("Version ") + JucePlugin_VersionString + "  (" + RENEGADE_COMMIT + ")", contenu::colours::dots::renegade };
}

RenegadeEditor::RenegadeEditor (RenegadeProcessor& p)
    : AudioProcessorEditor (p), processor (p), appWindow (*this, renegadeProduct())
{
    setLookAndFeel (&lookAndFeel);
    panel = std::make_unique<Panel> (p, brandLook);
    panel->onToggleKeys = [this]
    {
        processor.showKeyboard.store (! processor.showKeyboard.load());
        applyLayout();
    };
    panel->onSave = [this] { promptSavePreset(); };
    panel->onMenu = [this] (juce::Component& target) { showMenu (target); };
    addAndMakeVisible (*panel);

    // Size comes in fixed steps from the menu. Host drag-resizing is off: host and plugin can disagree on the
    // resulting size (seen in Cubase with Protean), which cuts the picture off.
    setResizable (false, false);
    applyLayout();
    startTimerHz (30);
}

RenegadeEditor::~RenegadeEditor()
{
    stopTimer();
    panel.reset();
    setLookAndFeel (nullptr);
}

int RenegadeEditor::baseHeight() const
{
    return barHeight + panelHeight + (processor.showKeyboard.load() ? keysHeight : 0);
}

// Sizes the window for the panel with or without the keyboard, keeping the current width.
void RenegadeEditor::applyLayout()
{
    const int h = baseHeight(), w = processor.editorWidth.load();
    panel->setKeysVisible (processor.showKeyboard.load());
    setSize (w, juce::roundToInt ((double) w * h / baseWidth));
    resized();
}

// SAVE: asks for a name and stores the current settings as one of your presets.
void RenegadeEditor::promptSavePreset()
{
    auto* box = new juce::AlertWindow ("Save preset", "Name for this sound:", juce::MessageBoxIconType::NoIcon, this);
    box->setLookAndFeel (&brandLook);
    box->addTextEditor ("name", processor.currentUserPreset.isNotEmpty() ? processor.currentUserPreset : juce::String ("My sound"));
    box->addButton ("Save", 1, juce::KeyPress (juce::KeyPress::returnKey));
    box->addButton ("Cancel", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    juce::Component::SafePointer<RenegadeEditor> safe (this);
    box->enterModalState (true, juce::ModalCallbackFunction::create ([safe, box] (int result)
    {
        if (result == 1 && safe != nullptr && safe->processor.saveUserPreset (box->getTextEditorContents ("name")))
            safe->panel->refreshPresets();
    }), true);
}

namespace
{
void showLicences (juce::Component* centreAround, juce::LookAndFeel* look)
{
    const auto text = juce::String ("Renegade is free software under the GNU General Public License, version 3.\n"
                                    "Source: github.com/rvanraamsdonk/vst3-contenu-renegade\n\n"
                                    "It uses the following third-party components.\n\n"
                                    "JUCE 8 (audio plugin framework, AGPLv3)\n"
                                    "VST is a registered trademark of Steinberg Media Technologies GmbH.\n\n"
                                    "Moog and Rogue are trademarks of their owners. Renegade is not affiliated with or endorsed by them.\n\n"
                                    "------------------------------------------------------------\n"
                                    "Michroma (SIL Open Font License 1.1)\n\n")
                      + juce::String::createStringFromData (FontData::MichromaOFL_txt, FontData::MichromaOFL_txtSize).trim()
                      + "\n\n------------------------------------------------------------\n"
                      + contenu::brand::fontLicences();

    auto* view = new juce::TextEditor();
    juce::ignoreUnused (look);
    view->setMultiLine (true);
    view->setReadOnly (true);
    view->setScrollbarsShown (true);
    view->setFont (juce::FontOptions (contenu::brand::sans()).withHeight (13.0f));
    view->setColour (juce::TextEditor::backgroundColourId, contenu::colours::editorBg);
    view->setColour (juce::TextEditor::textColourId, contenu::colours::text);
    view->setColour (juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
    view->setText (text, false);
    view->setSize (640, 520);

    juce::DialogWindow::LaunchOptions options;
    options.content.setOwned (view);
    options.dialogTitle = "Third-party licences";
    options.dialogBackgroundColour = contenu::colours::editorBg;
    options.componentToCentreAround = centreAround;
    options.useNativeTitleBar = true;
    options.resizable = true;
    options.launchAsync();
}

// "How this was made": a page of background, opened from the About box.
class StoryPanel : public juce::Component
{
public:
    StoryPanel() { setSize (600, 560); }

    void paint (juce::Graphics& g) override
    {
        using namespace contenu;
        g.fillAll (colours::ink);
        auto area = getLocalBounds().toFloat().reduced (36.0f, 30.0f);
        brand::drawMark (g, area.removeFromTop (34.0f).withWidth (34.0f), colours::paper, colours::dots::renegade);
        area.removeFromTop (14.0f);
        g.setColour (colours::paper);
        g.setFont (uiFont (15.0f, Face::display, 0.24f));
        g.drawText ("HOW RENEGADE WAS MADE", area.removeFromTop (22.0f), juce::Justification::left);
        area.removeFromTop (12.0f);

        struct Part { const char* heading; const char* body; };
        static const Part parts[] = {
            { "", "Renegade was not tuned by ear against recordings. It was built from the instrument's own papers: "
                  "the factory service schematic and the specifications in its manuals." },
            { "THE SOUND", "The voice was read from the schematic part by part: the keyboard's resistor string, glide, the two "
                           "oscillators on their shared converter, the pinking network behind the noise, the mixer, the transistor "
                           "ladder filter, the single contour generator and the amplifier, with the values of their components. "
                           "The mixer clips at its supply rails, as the circuit does: that is where the overdrive comes from." },
            { "THE PANEL", "Every slider and lever switch is the instrument's, with its range: tune, glide, the modulation "
                           "routing, interval and sync, the contour and the VCA modes. Lowest key wins and the contour retriggers "
                           "only when all keys are up, as on the hardware." },
            { "THE SOUNDS", "Sixteen presets take their names from the sound charts in the owner's manual, programmed by ear for "
                            "Renegade. Eight starting points and eight more show what else the circuit does." },
            { "THE CHECK", "Tests run with every build and hold the engine to the service manual's figures: tuning, glide and "
                           "contour times, the filter regenerating at 740 Hz, the output level. Where the papers leave a value open, "
                           "the choice is written down in the circuit notes, not hidden." },
        };
        for (const auto& part : parts)
        {
            if (part.heading[0] != 0)
            {
                g.setColour (colours::dots::renegade.brighter (0.5f));
                g.setFont (uiFont (9.5f, Face::bold, 0.18f));
                g.drawText (part.heading, area.removeFromTop (16.0f), juce::Justification::left);
                area.removeFromTop (3.0f);
            }
            juce::AttributedString text;
            text.setLineSpacing (4.5f);
            text.append (part.body, uiFont (13.0f, Face::sans), part.heading[0] != 0 ? colours::inkMuted.brighter (0.25f) : colours::paper);
            juce::TextLayout layout;
            layout.createLayout (text, area.getWidth());
            layout.draw (g, area.withHeight (layout.getHeight()));
            area.removeFromTop (layout.getHeight() + 13.0f);
        }
        g.setColour (colours::inkMuted);
        g.setFont (uiFont (11.0f, Face::sans));
        g.drawText ("Made by Contenu, working with Claude. Not affiliated with or endorsed by Moog Music.", area.removeFromBottom (16.0f),
                    juce::Justification::left);
    }
};

void showStory (juce::Component* centreAround)
{
    juce::DialogWindow::LaunchOptions options;
    options.content.setOwned (new StoryPanel());
    options.dialogTitle = "How Renegade was made";
    options.dialogBackgroundColour = contenu::colours::ink;
    options.componentToCentreAround = centreAround;
    options.useNativeTitleBar = true;
    options.resizable = false;
    options.launchAsync();
}
} // namespace

std::unique_ptr<juce::Component> createRenegadeStoryPanel() { return std::make_unique<StoryPanel>(); }

// The owner's manual (PDF): installed next to the plugin by build.cmd, or in the product's data folder
// (build.sh on the Mac); from a build folder, the one in the repository's docs. (Settings standard.)
static juce::File findManual()
{
    const juce::String name ("Renegade-Manual.pdf");
    auto folder = juce::File::getSpecialLocation (juce::File::currentExecutableFile).getParentDirectory();
    for (int level = 0; level < 6 && folder.isDirectory(); ++level)
    {
        for (const auto& candidate : { folder.getChildFile (name), folder.getChildFile ("docs").getChildFile (name) })
            if (candidate.existsAsFile())
                return candidate;
        if (folder.isRoot()) break;
        folder = folder.getParentDirectory();
    }
    return RenegadeProcessor::userPresetFolder().getSiblingFile (name);
}

RenegadeEditor::DarkTheme::DarkTheme() { contenu::colours::applyTheme (true); }

bool RenegadeEditor::sizeFits (int percent) const
{
    if (const auto* display = juce::Desktop::getInstance().getDisplays().getDisplayForRect (getScreenBounds()))
        return baseWidth * percent / 100 <= display->userArea.getWidth()
            && baseHeight() * percent / 100 <= display->userArea.getHeight();
    return true;
}

// The menu, top right (settings standard): presets, size, audio settings (standalone), manual, About. Nothing that has a key or a pad.
void RenegadeEditor::showMenu (juce::Component& target)
{
    juce::Component::SafePointer<RenegadeEditor> safe (this);
    auto& p = processor;

    juce::PopupMenu size;
    size.setLookAndFeel (&brandLook);
    for (int percent : { 75, 100, 125, 150, 200 })
        size.addItem (juce::String (percent) + "%", sizeFits (percent), std::abs (getWidth() - baseWidth * percent / 100) < 4,
                      [safe, percent] { if (safe != nullptr) { safe->processor.editorWidth.store (baseWidth * percent / 100); safe->applyLayout(); } });

    juce::PopupMenu menu;
    menu.setLookAndFeel (&brandLook);
    menu.addItem (p.currentUserPreset.isNotEmpty() ? "Delete preset \"" + p.currentUserPreset + "\"..." : juce::String ("Delete preset..."),
                  p.currentUserPreset.isNotEmpty(), false, [safe]
    {
        if (safe == nullptr) return;
        juce::AlertWindow::showOkCancelBox (juce::MessageBoxIconType::QuestionIcon, "Delete preset",
            "\"" + safe->processor.currentUserPreset + "\" is deleted. This cannot be undone.", "Delete", "Cancel", safe.getComponent(),
            juce::ModalCallbackFunction::create ([safe] (int ok)
            {
                if (ok != 0 && safe != nullptr)
                {
                    safe->processor.deleteUserPreset (safe->processor.currentUserPreset);
                    safe->panel->refreshPresets();
                }
            }));
    });
    menu.addItem ("Open presets folder", [] { RenegadeProcessor::userPresetFolder().createDirectory(); RenegadeProcessor::userPresetFolder().revealToUser(); });
    menu.addSeparator();
    menu.addSubMenu ("Size", size);
    menu.addSeparator();
    contenu::standalone::addMenuItems (menu, renegadeProduct(), this); // the standalone app only
    menu.addSeparator();
    menu.addItem ("Owner's manual", [safe]
    {
        if (const auto manual = findManual(); manual.existsAsFile()) manual.startAsProcess();
        else if (safe != nullptr)
            juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::InfoIcon, "Owner's manual",
                                                    "The owner's manual is not installed. build.cmd or build.sh puts it next to the plugin.", "OK", safe.getComponent());
    });
    menu.addItem ("About Renegade", [safe]
    {
        if (safe == nullptr) return;
        contenu::brand::showAbout (renegadeProduct(), safe.getComponent(), [safe] { showLicences (safe.getComponent(), safe != nullptr ? &safe->brandLook : nullptr); },
                                   [safe] { showStory (safe.getComponent()); });
    });

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (target));
}

void RenegadeEditor::resized()
{
    if (panel == nullptr) return;
    const float scale = (float) getWidth() / (float) baseWidth;
    panel->setTransform (juce::AffineTransform::scale (scale));
    panel->setBounds (0, 0, baseWidth, baseHeight());
    processor.editorWidth.store (getWidth());
}

void RenegadeEditor::timerCallback() { panel->tick(); }
