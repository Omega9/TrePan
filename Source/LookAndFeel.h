#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

// Interface palette. Two schemes share one set of names so every drawing site
// stays independent of which one is active; switch with tmTheme::setOriginal().
namespace tmTheme
{
struct Scheme
{
    juce::Colour bg, panel, panelHi, stroke, text, textDim;
    juce::Colour tremColour, panColour, polColour, dopplerColour;
    juce::Colour warn, metalHi, metalLo;
};

// Reference palette: warm charcoal, pewter and brass, bone-white lettering.
inline const Scheme& agedScheme()
{
    static const Scheme s
    {
        juce::Colour (0xff111110), juce::Colour (0xff1a1917),
        juce::Colour (0xff242220), juce::Colour (0xff35322e),
        juce::Colour (0xffd9d2c5), juce::Colour (0xff8d867a),
        juce::Colour (0xffb9a06a), juce::Colour (0xff8d9899),
        juce::Colour (0xff9a705c), juce::Colour (0xff9a705c),
        juce::Colour (0xffb5543d), juce::Colour (0xffb6afa2),
        juce::Colour (0xff0d0c0b)
    };
    return s;
}

// Original palette from 1.0: cold blue-grey with bright module accents.
inline const Scheme& originalScheme()
{
    static const Scheme s
    {
        juce::Colour (0xff14161a), juce::Colour (0xff1b1e24),
        juce::Colour (0xff23272f), juce::Colour (0xff2e343e),
        juce::Colour (0xffe6eaf2), juce::Colour (0xff8b95a7),
        juce::Colour (0xff4fe08a), juce::Colour (0xff4fb8f0),
        juce::Colour (0xfff0b84f), juce::Colour (0xffe0a24a),
        juce::Colour (0xffe85555), juce::Colour (0xffe6eaf2),
        juce::Colour (0xff101216)
    };
    return s;
}

inline bool& usingOriginal()
{
    static bool original = false;
    return original;
}

inline const Scheme& activeScheme()
{
    return usingOriginal() ? originalScheme() : agedScheme();
}

// Switches the palette and reports the new state.
inline bool toggleScheme()
{
    usingOriginal() = ! usingOriginal();
    return usingOriginal();
}

// Accessors keep call sites unchanged: they read the currently active scheme.
inline juce::Colour bg()            { return activeScheme().bg; }
inline juce::Colour panel()         { return activeScheme().panel; }
inline juce::Colour panelHi()       { return activeScheme().panelHi; }
inline juce::Colour stroke()        { return activeScheme().stroke; }
inline juce::Colour text()          { return activeScheme().text; }
inline juce::Colour textDim()       { return activeScheme().textDim; }
inline juce::Colour tremColour()    { return activeScheme().tremColour; }
inline juce::Colour panColour()     { return activeScheme().panColour; }
inline juce::Colour polColour()     { return activeScheme().polColour; }
inline juce::Colour dopplerColour() { return activeScheme().dopplerColour; }
inline juce::Colour warn()          { return activeScheme().warn; }
inline juce::Colour metalHi()       { return activeScheme().metalHi; }
inline juce::Colour metalLo()       { return activeScheme().metalLo; }
}


// -----------------------------------------------------------------------------
//  Shared drawing helpers: aged enamel plates and the trepan glyph.
// -----------------------------------------------------------------------------
namespace tmTheme
{
inline void paintPlate (juce::Graphics& g, juce::Rectangle<float> r, float corner = 9.0f)
{
    juce::ColourGradient gr (panel().brighter (0.05f), r.getX(), r.getY(),
                             panel().darker (0.12f), r.getX(), r.getBottom(), false);
    g.setGradientFill (gr);
    g.fillRoundedRectangle (r, corner);

    g.setColour (stroke().withAlpha (0.9f));
    g.drawRoundedRectangle (r.reduced (0.5f), corner, 1.0f);

    // Faint top highlight, as on a worn enamel edge.
    g.setColour (metalHi().withAlpha (0.06f));
    g.drawRoundedRectangle (r.reduced (1.5f), corner - 1.0f, 1.0f);

    // Grime settling in the lower corners.
    g.setColour (juce::Colours::black.withAlpha (0.10f));
    g.fillEllipse (r.getX() - r.getWidth() * 0.18f, r.getBottom() - r.getHeight() * 0.42f,
                   r.getWidth() * 0.55f, r.getHeight() * 0.50f);
    g.setColour (juce::Colours::black.withAlpha (0.07f));
    g.fillEllipse (r.getRight() - r.getWidth() * 0.42f, r.getBottom() - r.getHeight() * 0.30f,
                   r.getWidth() * 0.50f, r.getHeight() * 0.38f);
}

// The trepan: a short cylinder with saw teeth, a stem and a cap, engraved.
inline void drawTrepanGlyph (juce::Graphics& g, juce::Rectangle<float> r, juce::Colour c)
{
    const float w = r.getWidth(), h = r.getHeight();
    const float cx = r.getCentreX();
    const float bodyW = w * 0.54f, bodyH = h * 0.44f;
    const float bodyTop = r.getY() + h * 0.30f;

    juce::Path body;
    body.addRoundedRectangle (cx - bodyW * 0.5f, bodyTop, bodyW, bodyH, 2.0f);

    juce::Path stem;
    stem.addRoundedRectangle (cx - w * 0.055f, r.getY() + h * 0.12f, w * 0.11f, h * 0.20f, 1.0f);
    stem.addEllipse (cx - w * 0.11f, r.getY() + h * 0.04f, w * 0.22f, h * 0.09f);

    juce::Path teeth;
    const int count = 7;
    const float tw = bodyW / (float) count;
    for (int i = 0; i < count; ++i)
    {
        const float x0 = cx - bodyW * 0.5f + (float) i * tw;
        teeth.startNewSubPath (x0, bodyTop + bodyH);
        teeth.lineTo (x0 + tw * 0.5f, bodyTop + bodyH + h * 0.09f);
        teeth.lineTo (x0 + tw, bodyTop + bodyH);
        teeth.closeSubPath();
    }

    g.setColour (c);
    g.fillPath (body);
    g.fillPath (stem);
    g.fillPath (teeth);

    // Engraved bands across the cylinder.
    g.setColour (c.withAlpha (0.45f));
    g.drawHorizontalLine ((int) (bodyTop + bodyH * 0.30f), cx - bodyW * 0.5f + 2.0f, cx + bodyW * 0.5f - 2.0f);
    g.drawHorizontalLine ((int) (bodyTop + bodyH * 0.62f), cx - bodyW * 0.5f + 2.0f, cx + bodyW * 0.5f - 2.0f);
}
} // namespace tmTheme

// -----------------------------------------------------------------------------
//  Custom LookAndFeel: flat knobs, compact labels, dark menus.
// -----------------------------------------------------------------------------
class TMLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    TMLookAndFeel() { refreshPalette(); }

    // Re-applies every colour from the active scheme.
    void refreshPalette()
    {
        setColour (juce::Slider::rotarySliderFillColourId,   tmTheme::text());
        setColour (juce::Slider::rotarySliderOutlineColourId, tmTheme::stroke());
        setColour (juce::Slider::thumbColourId,               tmTheme::text());
        setColour (juce::Slider::textBoxTextColourId,         tmTheme::text());
        setColour (juce::Slider::textBoxOutlineColourId,      juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxBackgroundColourId,   juce::Colours::transparentBlack);
        setColour (juce::TooltipWindow::textColourId,         tmTheme::text());
        setColour (juce::Label::textColourId,                 tmTheme::text());
        setColour (juce::ComboBox::backgroundColourId,        tmTheme::panelHi());
        setColour (juce::ComboBox::textColourId,              tmTheme::text());
        setColour (juce::ComboBox::outlineColourId,           tmTheme::stroke());
        setColour (juce::ComboBox::arrowColourId,             tmTheme::textDim());

        setColour (juce::ToggleButton::textColourId,          tmTheme::text());
        setColour (juce::ToggleButton::tickColourId,          tmTheme::text());
        setColour (juce::ToggleButton::tickDisabledColourId,  tmTheme::textDim());

        setColour (juce::PopupMenu::backgroundColourId,       tmTheme::panel());
        setColour (juce::PopupMenu::textColourId,             tmTheme::text());
        setColour (juce::PopupMenu::highlightedBackgroundColourId, tmTheme::panelHi());
        setColour (juce::PopupMenu::highlightedTextColourId,  tmTheme::text());

        setColour (juce::TextButton::buttonColourId,          tmTheme::panelHi());
        setColour (juce::TextButton::textColourOffId,         tmTheme::text());

        setColour (juce::TooltipWindow::backgroundColourId,   tmTheme::panel());
        setColour (juce::TooltipWindow::textColourId,         tmTheme::text());
        setColour (juce::TooltipWindow::outlineColourId,      tmTheme::stroke());

        // The value bubble while dragging a knob comes from BubbleComponent.
        // Its own colour ids have to be set or JUCE falls back to blue.
        setColour (juce::BubbleComponent::backgroundColourId, tmTheme::panelHi());
        setColour (juce::BubbleComponent::outlineColourId,    tmTheme::stroke().brighter (0.25f));
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h,
                           float pos, float startAngle, float endAngle,
                           juce::Slider& slider) override
    {
        const auto cx = x + w * 0.5f;
        const auto cy = y + h * 0.5f;
        const auto r  = juce::jmin (w, h) * 0.5f - 2.0f;
        const auto accent = slider.findColour (juce::Slider::rotarySliderFillColourId);
        const auto outline = slider.findColour (juce::Slider::rotarySliderOutlineColourId);
        const auto angle = startAngle + pos * (endAngle - startAngle);

        const float arcW  = juce::jmax (2.0f, r * 0.13f);
        const float arcR  = r - arcW * 0.5f;

        // --- Track: recessed groove.
        juce::Path bg;
        bg.addCentredArc (cx, cy, arcR, arcR, 0.0f, startAngle, endAngle, true);
        g.setColour (tmTheme::metalLo().withAlpha (0.85f));
        g.strokePath (bg, juce::PathStrokeType (arcW, juce::PathStrokeType::curved,
                                                juce::PathStrokeType::rounded));

        // --- Filled arc: worn metal, light along its top edge only.
        juce::Path fg;
        fg.addCentredArc (cx, cy, arcR, arcR, 0.0f, startAngle, angle, true);
        g.setColour (accent.withMultipliedAlpha (0.95f));
        g.strokePath (fg, juce::PathStrokeType (arcW, juce::PathStrokeType::curved,
                                                juce::PathStrokeType::rounded));
        g.setColour (tmTheme::metalHi().withAlpha (0.30f));
        g.strokePath (fg, juce::PathStrokeType (arcW * 0.35f, juce::PathStrokeType::curved,
                                                juce::PathStrokeType::rounded));

        // --- Body: recessed pewter disc with a highlight rim and a dark well.
        const float bodyR = arcR - arcW * 1.35f;
        if (bodyR > 3.0f)
        {
            const auto body = juce::Rectangle<float> (cx - bodyR, cy - bodyR,
                                                      bodyR * 2.0f, bodyR * 2.0f);

            juce::ColourGradient metal (tmTheme::metalHi().withAlpha (0.16f),
                                        body.getX(), body.getY(),
                                        tmTheme::metalLo().withAlpha (0.55f),
                                        body.getRight(), body.getBottom(), false);
            g.setGradientFill (metal);
            g.fillEllipse (body);

            g.setColour (tmTheme::stroke().brighter (0.12f));
            g.drawEllipse (body.reduced (0.5f), 1.0f);

            // Inner well, so the cap reads as turned metal, not a flat circle.
            const auto well = body.reduced (bodyR * 0.30f);
            g.setColour (tmTheme::metalLo().withAlpha (0.35f));
            g.fillEllipse (well);

            // Specular arc on the upper-left edge.
            juce::Path spec;
            spec.addCentredArc (cx, cy, bodyR - 0.8f, bodyR - 0.8f, 0.0f,
                                juce::MathConstants<float>::pi * 1.05f,
                                juce::MathConstants<float>::pi * 1.55f, true);
            g.setColour (tmTheme::metalHi().withAlpha (0.42f));
            g.strokePath (spec, juce::PathStrokeType (1.4f, juce::PathStrokeType::curved,
                                                      juce::PathStrokeType::rounded));
        }

        // --- Pointer: a short engraved notch, not a dot.
        const float pOut = bodyR * 0.96f;
        const float pIn  = bodyR * 0.42f;
        const float px0 = cx + std::sin (angle) * pIn;
        const float py0 = cy - std::cos (angle) * pIn;
        const float px1 = cx + std::sin (angle) * pOut;
        const float py1 = cy - std::cos (angle) * pOut;

        g.setColour (tmTheme::metalLo().withAlpha (0.45f));
        g.drawLine (px0 + 1.0f, py0 + 1.0f, px1 + 1.0f, py1 + 1.0f, 2.4f);
        g.setColour (tmTheme::text());
        g.drawLine (px0, py0, px1, py1, 2.0f);
    }

    // The toggle draws ONLY the switch. No text from Button —
    // labels are separate components nearby. This guarantees no stray
    // character can appear in place of the name.
    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b,
                           bool hover, bool /*down*/) override
    {
        auto area = b.getLocalBounds().toFloat().reduced (0.5f);
        const float h = area.getHeight();
        const float r = h * 0.5f;

        // Recessed slot.
        g.setColour (tmTheme::metalLo().withAlpha (0.75f));
        g.fillRoundedRectangle (area, r);
        g.setColour (tmTheme::stroke().brighter (hover ? 0.30f : 0.10f));
        g.drawRoundedRectangle (area, r, 1.0f);

        // Rocker: a turned metal knob that slides across the slot.
        const float knobR = r - 2.0f;
        const bool on = b.getToggleState();
        const float knobX = on ? area.getRight() - r : area.getX() + r;
        const juce::Rectangle<float> knob (knobX - knobR, area.getCentreY() - knobR,
                                           knobR * 2.0f, knobR * 2.0f);

        juce::ColourGradient kg (tmTheme::metalHi().withAlpha (0.55f), knob.getX(), knob.getY(),
                                 tmTheme::metalLo().withAlpha (0.85f), knob.getRight(), knob.getBottom(),
                                 false);
        g.setGradientFill (kg);
        g.fillEllipse (knob);
        g.setColour (on ? b.findColour (juce::ToggleButton::tickColourId)
                        : tmTheme::textDim().withAlpha (0.5f));
        g.drawEllipse (knob.reduced (0.5f), 1.0f);

        // Dim indicator dot on the lit side.
        if (on)
        {
            g.setColour (tmTheme::tremColour().withAlpha (0.65f));
            g.fillEllipse (area.getRight() - 4.0f, area.getCentreY() - 1.5f, 3.0f, 3.0f);
        }
    }

    void drawComboBox (juce::Graphics& g, int width, int height, bool /*down*/,
                       int /*buttonX*/, int /*buttonY*/, int /*buttonW*/, int /*buttonH*/,
                       juce::ComboBox& box) override
    {
        auto r = juce::Rectangle<float> (0.0f, 0.0f, (float) width, (float) height).reduced (0.5f);
        g.setColour (tmTheme::metalLo().withAlpha (0.55f));
        g.fillRoundedRectangle (r, 3.0f);
        g.setColour (tmTheme::stroke().brighter (box.hasKeyboardFocus (false) ? 0.35f : 0.10f));
        g.drawRoundedRectangle (r, 3.0f, 1.0f);

        // Small metal triangle.
        juce::Path tri;
        const float tx = (float) width - 11.0f, ty = (float) height * 0.5f;
        tri.addTriangle (tx, ty - 2.0f, tx + 6.0f, ty - 2.0f, tx + 3.0f, ty + 2.0f);
        g.setColour (tmTheme::textDim());
        g.fillPath (tri);
    }

    juce::Font getComboBoxFont (juce::ComboBox&) override
    {
        return juce::Font (juce::FontOptions (13.0f));
    }
    juce::Font getPopupMenuFont() override
    {
        return juce::Font (juce::FontOptions (13.0f));
    }
    juce::Font getLabelFont (juce::Label&) override
    {
        return juce::Font (juce::FontOptions (13.0f));
    }

    // Compact tooltip: small font, tight padding, no oversized box.
    juce::Rectangle<int> getTooltipBounds (const juce::String& tipText,
                                           juce::Point<int> screenPos,
                                           juce::Rectangle<int> parentArea) override
    {
        const juce::Font f (juce::FontOptions ("DejaVu Sans", 11.0f, juce::Font::plain));
        const int maxW = juce::jmin (320, juce::jmax (80, parentArea.getWidth() - 20));
        juce::AttributedString as;
        as.append (tipText, f, tmTheme::text());
        as.setWordWrap (juce::AttributedString::byWord);
        juce::TextLayout tl;
        tl.createLayout (as, (float) maxW);

        const int w = juce::jlimit (40, maxW, (int) std::ceil (tl.getWidth()) + 14);
        const int h = (int) std::ceil (tl.getHeight()) + 10;

        auto r = juce::Rectangle<int> (screenPos.x > parentArea.getRight() - w - 8
                                           ? screenPos.x - w - 8 : screenPos.x + 12,
                                       screenPos.y + 20 - parentArea.getY(),
                                       w, h);
        r.setPosition (juce::jlimit (0, juce::jmax (0, parentArea.getRight() - w), r.getX()),
                       juce::jlimit (0, juce::jmax (0, parentArea.getBottom() - h), r.getY()));
        return r;
    }

    void drawTooltip (juce::Graphics& g, const juce::String& text,
                      int w, int h) override
    {
        g.setColour (tmTheme::panelHi());
        g.fillRoundedRectangle (0.0f, 0.0f, (float) w, (float) h, 4.0f);
        g.setColour (tmTheme::stroke());
        g.drawRoundedRectangle (0.5f, 0.5f, (float) w - 1.0f, (float) h - 1.0f, 4.0f, 1.0f);

        juce::AttributedString as;
        as.append (text, juce::Font (juce::FontOptions ("DejaVu Sans", 11.0f, juce::Font::plain)),
                   tmTheme::text());
        as.setWordWrap (juce::AttributedString::byWord);
        juce::TextLayout tl;
        tl.createLayout (as, (float) juce::jmax (10, w - 14));
        tl.draw (g, juce::Rectangle<float> (7.0f, 5.0f, (float) (w - 14), (float) (h - 10)));
    }
};
