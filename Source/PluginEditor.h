#pragma once

#include "PluginProcessor.h"
#include "LookAndFeel.h"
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
    class LFOView final : public juce::Component
    {
    public:
        explicit LFOView (TrePanProcessor& p) : proc (p) {}
        void paint (juce::Graphics&) override;

        struct Live
        {
            int   wave  = 0;
            float phase = 0.0f;
            bool  on    = true;
            juce::Colour colour;
            juce::String title;
        };
        void setLive (const Live& l) { live = l; repaint (); }

    private:
        TrePanProcessor& proc;
        Live live;
    };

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

    // A Label that opens a link on click. It draws text exactly like every
    // other Label, which keeps the Website row on the same baseline grid.
    // A text that opens a link. It paints itself with the exact same font and
    // top edge as the surrounding text block, so no Label border or vertical
    // centring can shift it off the line.
    class LinkText final : public juce::Component
    {
    public:
        LinkText (const juce::String& t, juce::URL u) : text (t), url (std::move (u))
        {
            setMouseCursor (juce::MouseCursor::PointingHandCursor);
        }

        void paint (juce::Graphics& g) override
        {
            g.setColour (colour.withMultipliedAlpha (hover ? 0.72f : 1.0f));
            g.setFont (font);
            g.drawText (text, getLocalBounds(), juce::Justification::topLeft, false);
        }

        void mouseEnter (const juce::MouseEvent&) override { hover = true;  repaint(); }
        void mouseExit  (const juce::MouseEvent&) override { hover = false; repaint(); }
        void mouseUp (const juce::MouseEvent&) override { url.launchInDefaultBrowser(); }

        void setStyle (juce::Font f, juce::Colour c) { font = f; colour = c; repaint(); }

    private:
        juce::String text;
        juce::URL url;
        juce::Font font { juce::FontOptions (13.5f) };
        juce::Colour colour = juce::Colours::white;
        bool hover = false;
    };

    // About card: a regular child component drawn above everything else;
    // closed by clicking the title or the empty area of the card.
    class AboutCard final : public juce::Component
    {
    public:
        AboutCard();
        void paint (juce::Graphics&) override;
        void resized() override;
        void mouseDown (const juce::MouseEvent& e) override
        {
            if (e.mods.isPopupMenu()) { if (onSchemeToggle) onSchemeToggle(); }
            else                      { if (onClose) onClose(); }
        }
        std::function<void()> onClose;
        std::function<void()> onSchemeToggle;

        // Re-reads palette-dependent colours after a scheme switch.
        void applyScheme()
        {
            title.setColour (juce::Label::textColourId, tmTheme::text());
            infoLines.setColour (juce::Label::textColourId, tmTheme::text());
            webPrefix.setColour (juce::Label::textColourId, tmTheme::text());
            link.setColour (juce::Label::textColourId, tmTheme::tremColour());
            logo.repaint();
            repaint();
        }
    private:
        // Same drill and wordmark as the header, drawn by the shared routine.
        class DrillLogo final : public juce::Component
        {
        public:
            void paint (juce::Graphics& g) override
            {
                paintLogoBlock (g, getLocalBounds().toFloat(), tmTheme::text(), false);
            }
        };
        DrillLogo           logo;
        juce::Label         title { {}, "TrePan" };
        juce::Label         infoLines;    // Version, Author, Framework, Vibes
        // Website row: the link shares the exact line of a normal text label,
        // so it sits on the grid instead of floating at the bottom of the card.
        static juce::Font aboutFont();
        juce::Label         webPrefix { {}, "Website:" };
        LinkText            link { "https://omega9.web.app", juce::URL ("https://omega9.web.app") };
    };
    AboutCard aboutCard;

    // Dice button: randomises parameters to usable values.
    class DiceButton final : public juce::Button
    {
    public:
        DiceButton() : juce::Button ("dice") { setTooltip ("Randomise settings"); }

        // Shows a real die face; the value changes on every press together with
        // the parameters, so the button reports what was rolled.
        void roll()
        {
            face = 1 + juce::Random::getSystemRandom().nextInt (6);
            repaint();
        }

        int getFace() const noexcept { return face; }

        void paintButton (juce::Graphics& g, bool over, bool) override;

    private:
        int face = 6;
    };
    DiceButton diceButton;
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

        std::unique_ptr<LFOView> view;   // per-module LFO view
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
