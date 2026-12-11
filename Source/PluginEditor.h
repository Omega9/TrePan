#pragma once

#include "PluginProcessor.h"
#include "LookAndFeel.h"
#include <SurgeUI/LFOView.h>
#include <SurgeUI/AboutCard.h>
#include <SurgeUI/DiceButton.h>
#include <SurgeUI/ABCompare.h>
#include <SurgeUI/PresetBar.h>
#include <SurgeUI/Presets.h>
#include <SurgeUI/PresetCard.h>
#include <SurgeUI/SettingsButton.h>
#include <SurgeUI/SplitButton.h>
#include <SurgeUI/CardOverlay.h>
#include <SurgeUI/Logo.h>
#include <SurgeUI/Defaults.h>
#include <SurgeUI/HIG.h>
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

    void applyValueFormat (Dial&, const juce::String& id);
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
    void resetAllParameters();
    void storeAbSlot();
    void selectAbSlot (int slot);
    void copyAbSlot();
    void toggleCard (surge::CardOverlay& card);
    void showPresetCard();
    void hidePresetCard();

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

    // The library's own display method, not a local variant: the mark is
    // drawn by Logo::draw and the name by the same title font the About card
    // uses. TrePan supplies its own drill and its own name, as every plugin
    // does; how they are drawn is SurgeUI's decision.
    static void paintLogoBlock (juce::Graphics& g, juce::Rectangle<float> b,
                                juce::Colour c, bool brightGlyph)
    {
        const auto& theme = surge::ThemeManager::get().getTheme();
        const juce::String word ("TrePan");

        // The same rule the About card uses: a square of the header glyph's
        // size, so the mark is identical in both places.
        const float side = juce::jlimit (28.0f, 48.0f,
                                         (float) surge::HIG::titleHeight * 0.52f);
        auto glyph = juce::Rectangle<float> (b.getX() + 2.0f,
                                             b.getCentreY() - side * 0.5f,
                                             side, side);
        // The plugin's own mark, drawn once. The asset itself was normalised
        // to fully opaque pixels, so the same single draw reads the same on
        // the header and on the card; no stacked passes, no halo.
        surge::Logo::draw (g, glyph, theme, drillImage());

        const auto font = surge::Defaults::titleFontFor (surge::HIG::titleHeight, theme);
        const float textW = (float) juce::GlyphArrangement::getStringWidthInt (font, word);
        const float gap = side * 0.22f;

        g.setColour (brightGlyph ? theme.metalHi : c);
        g.setFont (font);
        g.drawText (word,
                    juce::Rectangle<float> (glyph.getRight() + gap, b.getY(),
                                            textW + 4.0f, b.getHeight()),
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

    // About card: the shared library card. TrePan supplies only its identity
    // and the routine that draws the mark; the frame, sizes and the body come
    // from the library, so the three plugins cannot drift apart.
    std::unique_ptr<surge::AboutCard> aboutCard;

    // Dice button: the shared library control. The gesture (left click rolls,
    // right click undoes) belongs to the library; the editor applies it.
    surge::DiceButton diceButton;

    // Help and Settings reuse the library card frame; only their contents are
    // TrePan's. Kept here, next to the other cards, so all overlays behave alike.
    class TextCard final : public surge::CardOverlay
    {
    public:
        TextCard (const juce::String& cardName, juce::String title, juce::String body)
            : surge::CardOverlay (cardName), heading (std::move (title)), text (std::move (body)) {}
        void layoutContent (juce::Rectangle<int> area) override { content = area; }
        void paintContent (juce::Graphics&) override;
    private:
        juce::String heading, text;
        juce::Rectangle<int> content;
    };

    class SettingsCard final : public surge::CardOverlay
    {
    public:
        SettingsCard();
        /** A theme picked here changes every widget the library owns; the
            plugin owns the rest, so it must repaint its own palette too. */
        std::function<void()> onThemeChanged;
        void layoutContent (juce::Rectangle<int> area) override;
        void applyTheme (const surge::Theme&) override;
        void refreshThemes();
    private:
        juce::Label  themeLabel { {}, "Theme" };
        juce::ComboBox themes;
    };

    // Header controls, in the order the SurgeUI header uses everywhere.
    juce::TextButton resetAllButton { juce::CharPointer_UTF8 ("\xe2\x86\xba") };
    std::unique_ptr<surge::SplitButton> undoRedo;
    surge::ABCompare ab;
    surge::SettingsButton settingsButton;
    juce::TextButton helpButton { "?" };
    std::unique_ptr<surge::PresetManager> presetManager;
    std::unique_ptr<surge::PresetBar>     presetBar;
    std::unique_ptr<surge::PresetCard>    presetCard;
    std::unique_ptr<TextCard>             helpCard;
    std::unique_ptr<SettingsCard>         settingsCard;

    // A/B holds two complete parameter trees; the active one is the live APVTS.
    juce::ValueTree abState[2];
    int abSlot = 0;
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

    Dial mix, inGain, outGain;
    std::unique_ptr<Dial> panLawDial;
    MeterView meter;
    StageView stage;

    juce::Rectangle<int> sectionsArea[tmod::NumModules];
    juce::Rectangle<int> bottomArea;
    juce::Rectangle<int> stageArea;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TrePanEditor)
};
