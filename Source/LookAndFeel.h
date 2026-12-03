#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_gui_basics/juce_gui_basics.h>

// Interface palette in the spirit of modern analogue/modular plugins.
namespace tmTheme
{
// Palette taken from the Grok reference renders: near-black warm charcoal,
// pewter metal, bone-white lettering. All values are sampled from the artwork.
const juce::Colour bg          { 0xff111110 };   // page behind everything
const juce::Colour panel       { 0xff1a1917 };   // enamel plate
const juce::Colour panelHi     { 0xff242220 };   // raised plate, combos, cards
const juce::Colour stroke      { 0xff35322e };   // hairline edges, seams
const juce::Colour text        { 0xffd9d2c5 };   // bone-white lettering
const juce::Colour textDim     { 0xff8d867a };   // secondary, units, captions

// Module accents, desaturated the way the reference metal is:
const juce::Colour tremColour  { 0xffb9a06a };   // brass, worn gold plating
const juce::Colour panColour   { 0xff8d9899 };   // pewter, cool steel
const juce::Colour polColour   { 0xff9a705c };   // oxidised copper, old blood

const juce::Colour dopplerColour { 0xff9a705c }; // Doppler uses the copper accent
const juce::Colour warn        { 0xffb5543d };   // warning, dried red
const juce::Colour metalHi     { 0xffb6afa2 };   // highlight rim on metal
const juce::Colour metalLo     { 0xff0d0c0b };   // shadow side of metal
}

// -----------------------------------------------------------------------------
//  Custom LookAndFeel: flat knobs, compact labels, dark menus.
// -----------------------------------------------------------------------------
class TMLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    TMLookAndFeel()
    {
        setColour (juce::Slider::rotarySliderFillColourId,   tmTheme::text);
        setColour (juce::Slider::rotarySliderOutlineColourId, tmTheme::stroke);
        setColour (juce::Slider::thumbColourId,               tmTheme::text);
        setColour (juce::Slider::textBoxTextColourId,         tmTheme::text);
        setColour (juce::Slider::textBoxOutlineColourId,      juce::Colours::transparentBlack);
        setColour (juce::Slider::textBoxBackgroundColourId,   juce::Colours::transparentBlack);
        setColour (juce::Label::textColourId,                 tmTheme::text);
        setColour (juce::ComboBox::backgroundColourId,        tmTheme::panelHi);
        setColour (juce::ComboBox::textColourId,              tmTheme::text);
        setColour (juce::ComboBox::outlineColourId,           tmTheme::stroke);
        setColour (juce::ComboBox::arrowColourId,             tmTheme::textDim);

        setColour (juce::ToggleButton::textColourId,          tmTheme::text);
        setColour (juce::ToggleButton::tickColourId,          tmTheme::text);
        setColour (juce::ToggleButton::tickDisabledColourId,  tmTheme::textDim);

        setColour (juce::PopupMenu::backgroundColourId,       tmTheme::panel);
        setColour (juce::PopupMenu::textColourId,             tmTheme::text);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, tmTheme::panelHi);
        setColour (juce::PopupMenu::highlightedTextColourId,  tmTheme::text);

        setColour (juce::TextButton::buttonColourId,          tmTheme::panelHi);
        setColour (juce::TextButton::textColourOffId,         tmTheme::text);

        setColour (juce::TooltipWindow::backgroundColourId,   tmTheme::panel);
        setColour (juce::TooltipWindow::textColourId,         tmTheme::text);
        setColour (juce::TooltipWindow::outlineColourId,      tmTheme::stroke);
    }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h,
                           float pos, float startAngle, float endAngle,
                           juce::Slider& slider) override
    {
        const auto cx = x + w * 0.5f;
        const auto cy = y + h * 0.5f;
        const auto r  = juce::jmin (w, h) * 0.5f - 2.0f;
        const auto arcThickness = juce::jmax (2.0f, r * 0.16f);
        const auto accent = slider.findColour (juce::Slider::rotarySliderFillColourId);
        const auto angle = startAngle + pos * (endAngle - startAngle);

        juce::Path bg;
        bg.addCentredArc (cx, cy, r - arcThickness * 0.5f, r - arcThickness * 0.5f, 0.0f,
                          startAngle, endAngle, true);
        g.setColour (slider.findColour (juce::Slider::rotarySliderOutlineColourId));
        g.strokePath (bg, juce::PathStrokeType (arcThickness, juce::PathStrokeType::curved,
                                                juce::PathStrokeType::rounded));

        juce::Path fg;
        fg.addCentredArc (cx, cy, r - arcThickness * 0.5f, r - arcThickness * 0.5f, 0.0f,
                          startAngle, angle, true);
        g.setColour (accent);
        g.strokePath (fg, juce::PathStrokeType (arcThickness, juce::PathStrokeType::curved,
                                                juce::PathStrokeType::rounded));

        // Pointer
        juce::Path pointer;
        const float px = cx + std::sin (angle) * (r - arcThickness * 1.6f);
        const float py = cy - std::cos (angle) * (r - arcThickness * 1.6f);
        g.setColour (tmTheme::text);
        g.fillEllipse (px - 2.0f, py - 2.0f, 4.0f, 4.0f);
    }

    // The toggle draws ONLY the switch. No text from Button —
    // labels are separate components nearby. This guarantees no stray
    // character can appear in place of the name.
    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b,
                           bool /*hover*/, bool /*down*/) override
    {
        auto area = b.getLocalBounds().toFloat();
        const auto h = area.getHeight();
        const auto offset = 2.5f;

        g.setColour (tmTheme::stroke);
        g.fillRoundedRectangle (area, h * 0.5f);

        if (b.getToggleState())
        {
            g.setColour (b.findColour (juce::ToggleButton::tickColourId));
            g.fillRoundedRectangle (area, h * 0.5f);
            g.setColour (tmTheme::bg);
            g.fillEllipse (area.getRight() - h + offset, offset, h - 2 * offset, h - 2 * offset);
        }
        else
        {
            g.setColour (tmTheme::textDim);
            g.fillEllipse (offset, offset, h - 2 * offset, h - 2 * offset);
        }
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
        as.append (tipText, f, tmTheme::text);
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
        g.setColour (tmTheme::panelHi);
        g.fillRoundedRectangle (0.0f, 0.0f, (float) w, (float) h, 4.0f);
        g.setColour (tmTheme::stroke);
        g.drawRoundedRectangle (0.5f, 0.5f, (float) w - 1.0f, (float) h - 1.0f, 4.0f, 1.0f);

        juce::AttributedString as;
        as.append (text, juce::Font (juce::FontOptions ("DejaVu Sans", 11.0f, juce::Font::plain)),
                   tmTheme::text);
        as.setWordWrap (juce::AttributedString::byWord);
        juce::TextLayout tl;
        tl.createLayout (as, (float) juce::jmax (10, w - 14));
        tl.draw (g, juce::Rectangle<float> (7.0f, 5.0f, (float) (w - 14), (float) (h - 10)));
    }
};
