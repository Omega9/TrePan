#pragma once

#include "PluginProcessor.h"
#include "LookAndFeel.h"
#include <SurgeUI/LFOView.h>
#include <SurgeUI/AboutCard.h>
#include <SurgeUI/DiceButton.h>
#include <BinaryData.h>

// =============================================================================
//  TrePan graphical user interface.
//  Three sections (Tremolo / Auto-Pan / Doppler) with their own LFO views,
//  plus a shared stage above them: the dot moves across the panorama (Auto-Pan)
//  and pulses with level (Tremolo). The path line shows the pan law.
// =============================================================================
class TrePanEditor final : public juce::AudioProcessorEditor,
                                 private juce::Timer
{
public:
    explicit TrePanEditor (TrePanProcessor&);
    ~TrePanEditor() override = default;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    // Shared visualiser: the pan-law path and the moving dot.
    class StageView final : public juce::Component
    {
    public:
        explicit StageView (TrePanProcessor& p) : proc (p) {}
        void paint (juce::Graphics&) override;

        // State pushed from the editor timer.
        struct Live
        {
            float panPos   = 0.0f;   // [-1;1]
            float tremGain = 1.0f;   // [0;1]
            float dopValue = 0.0f;   // [-1;1] Doppler LFO, drives the dot size
            bool  tremOn   = true;
            bool  panOn    = true;
            bool  dopOn    = false;
        };
        void setLive (const Live& l) { live = l; repaint (); }

    private:
        TrePanProcessor& proc;
        Live live;
    };

    // LFO view for one module:
    // waveform (Random as steps) and the current phase.
    class MeterView final : public juce::Component
    {
    public:
        explicit MeterView (TrePanProcessor& p) : proc (p) {}
        void paint (juce::Graphics&) override;
    private:
        TrePanProcessor& proc;
        float smoothL = 0.0f, smoothR = 0.0f;
    };

    struct Dial
    {
        juce::Slider      slider;
        juce::Label       label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attach;
    };

    void setupDial (Dial&, const juce::String& id, const juce::String& name, juce::Colour accent);
    void layoutDial (Dial&, juce::Rectangle<int>);
    void makeLabel (juce::Label&, const juce::String& text);
    void refreshRateLabel (int module);
    void commitRate (int module);   // Rate knob -> Hz or division
    void toggleAbout();
    void refreshColours();

    // Right click on the About card switches the palette; the card
    // itself closes on any click, so that one close is suppressed.
    void mouseDown (const juce::MouseEvent&) override;
    bool suppressCloseOnce = false;
    void rollRandom();

    void timerCallback() override;

    TrePanProcessor& processor;
    TMLookAndFeel lnf;

    // The drill, cut out and embedded as WebP (alpha preserved, ~65 % smaller
    // than the equivalent PNG).
    static const juce::Image& drillImage()
    {
        static const juce::Image img = juce::ImageCache::getFromMemory (
            BinaryData::drill_96_webp, BinaryData::drill_96_webpSize);
        return img;
    }

    // One routine draws the drill and the wordmark, used by the header button
    // and by the About card, so the two can never differ.
    static void paintLogoBlock (juce::Graphics& g, juce::Rectangle<float> b,
                                juce::Colour c, bool brightGlyph)
    {
        // Plain left-to-right flow: glyph, one space, wordmark. Nothing is
        // overlapped or shifted back, so the two simply sit side by side.
        const auto font = juce::Font (juce::FontOptions ("DejaVu Serif",
                                                         juce::jlimit (30.0f, 50.0f,
                                                                       b.getHeight() * 0.72f),
                                                         juce::Font::bold));

        // Measured against the reference: the drill is roughly one text cap
        // height wide, and the gap to the wordmark is about a third of it.
        const juce::String word ("TrePan");
        const float glyphH = juce::jlimit (30.0f, 62.0f, b.getHeight() * 0.95f);
        const float aspect = drillImage().isValid()
                               ? (float) drillImage().getWidth() / (float) juce::jmax (1, drillImage().getHeight())
                               : 0.52f;
        const float glyphW = glyphH * aspect;
        const float space  = glyphH * 0.22f;
        const float textW  = (float) juce::GlyphArrangement::getStringWidthInt (font, word);

        // Left-aligned like the reference, not centred in the whole button.
        const float totalW = glyphW + space + textW;
        const float x0 = b.getX() + 2.0f;

        auto glyph = juce::Rectangle<float> (x0, b.getCentreY() - glyphH * 0.5f, glyphW, glyphH);

        const auto& img = drillImage();
        if (img.isValid())
            g.drawImage (img, glyph, juce::RectanglePlacement::centred, false);
        else
            tmTheme::drawTrepanGlyph (g, glyph,
                                      brightGlyph ? tmTheme::metalHi() : c.withAlpha (0.88f));

        g.setColour (brightGlyph ? tmTheme::metalHi() : c);
        g.setFont (font);
        g.drawText (word,
                    juce::Rectangle<float> (x0 + glyphW + space,
                                            b.getY(), textW + 4.0f, b.getHeight()),
                    juce::Justification::centredLeft, false);
    }

    // Title is a button: clicking it shows the About card.
    class TitleButton final : public juce::Button
    {
    public:
        TitleButton() : juce::Button ("about") { setTooltip ("About TrePan"); }

        void paintButton (juce::Graphics& g, bool over, bool) override
        {
            const auto b = getLocalBounds().toFloat().reduced (0.0f, 1.0f);
            paintLogoBlock (g, b, over ? tmTheme::metalHi() : tmTheme::text(), over);
        }
    };

    TitleButton titleButton;

    // About card: the shared library card. TrePan supplies only its identity;
    // the frame, logo, version and framework come from the library, so the
    // three plugins cannot drift apart again.
    surge::AboutCard aboutCard;

    // Dice button: the shared library control. The gesture (left click rolls,
    // right click undoes) belongs to the library; the editor applies it.
    surge::DiceButton diceButton;
    juce::TextButton   resetPhaseButton { "Reset Phase" };
    juce::ComboBox     retrigBox;
    juce::ComboBox     edgeBox;
    // Tooltips: shown after 1.2 s with this compact LookAndFeel.
    juce::TooltipWindow tooltip { this, 1200 };

    struct Section
    {
        juce::String     name;
        juce::Colour     accent;
        juce::ToggleButton on { "ON" };
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> onAttach;

        Dial depth, rate, phase;
        juce::Label    waveformLabel;
        juce::ComboBox waveform;
        // Free / Beat switch sits right below the Rate knob. The Rate knob is
        // Hz in Free mode and a musical division in Beat mode.
        juce::ToggleButton timingOn;
        int            divIndex = 3;   // current division (1/1 by default)

        std::unique_ptr<juce::Component> extraA;
        std::unique_ptr<juce::Component> extraB;
        std::unique_ptr<Dial>            extraDialA;
        std::unique_ptr<Dial>            extraDialB;
        juce::Label  extraLabelA, extraLabelB;
        juce::Label  nameLabel;   // module name inside the section
        juce::Label  onLabel;     // label next to the enable switch

        std::unique_ptr<surge::LFOView> view;   // per-module LFO view
    };

    std::array<Section, tmod::NumModules> sections;

    Dial wet, dry, inGain, outGain;
    std::unique_ptr<Dial> panLawDial;
    MeterView meter;
    StageView stage;

    juce::Rectangle<int> sectionsArea[tmod::NumModules];
    juce::Rectangle<int> bottomArea;
    juce::Rectangle<int> stageArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TrePanEditor)
};
