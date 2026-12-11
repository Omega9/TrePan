#include "PluginEditor.h"
#include <SurgeUI/LFOView.h>
#include <map>

using namespace tmod;

// =============================================================================
//  Design geometry
// =============================================================================
namespace
{
constexpr int BaseWidth  = 1000;
constexpr int BaseHeight = 718;

inline juce::Font uiFont (float size, bool bold = false)
{
    // A small readability bonus: every label is slightly larger than the base grid.
    return juce::Font (juce::FontOptions (size + 0.9f,
                                          bold ? juce::Font::bold : juce::Font::plain));
}

// Path level at point p in [-1;1] for the given law in [-1;1].
// Must match TrePanProcessor::panGains (the level component).
inline float pathLevel (float p, float law)
{
    const float dist = std::abs (p);
    if (law < 0.0f)
    {
        const float k = -law;
        return juce::jlimit (0.25f, 1.0f, 1.0f - k * dist * dist);
    }
    if (law > 0.0f)
    {
        const float k = law;
        const float lift = 1.0f - (1.0f - dist) * (1.0f - dist);
        return juce::jlimit (0.25f, 1.0f, juce::jmax (1.0f - 0.75f * k, 1.0f - k + k * lift));
    }
    return 1.0f;
}
}

// -----------------------------------------------------------------------------
//  StageView - shared visualiser
//  Dot: X = panorama (Auto-Pan), brightness = level (Tremolo).
//  The dot's path is a line whose shape follows the pan law:
//    law = 0    : straight through the centre (flat level);
//    law < 0    : sags downwards - quieter away from the centre;
//    law > 0    : bows upwards - louder away from the centre.
// -----------------------------------------------------------------------------
void TrePanEditor::StageView::paint (juce::Graphics& g)
{
    auto full = getLocalBounds().toFloat().reduced (1.0f);

    // Metal bezel: warm pewter band, highlight on the top edge, shadow below.
    juce::ColourGradient bez (tmTheme::metalHi().withAlpha (0.22f), full.getX(), full.getY(),
                              tmTheme::metalLo().withAlpha (0.80f), full.getX(), full.getBottom(),
                              false);
    g.setGradientFill (bez);
    g.fillRoundedRectangle (full, 9.0f);
    g.setColour (tmTheme::stroke().brighter (0.18f));
    g.drawRoundedRectangle (full.reduced (0.5f), 9.0f, 1.0f);

    // Inset glass: darker than the panel, with a soft vignette at the edges.
    auto glass = full.reduced (4.0f, 5.0f);
    juce::ColourGradient glassFill (tmTheme::bg().darker (0.35f), glass.getX(), glass.getY(),
                                    tmTheme::bg().brighter (0.06f), glass.getX(), glass.getBottom(),
                                    false);
    g.setGradientFill (glassFill);
    g.fillRoundedRectangle (glass, 6.0f);
    g.setColour (tmTheme::metalLo().withAlpha (0.65f));
    g.drawRoundedRectangle (glass.reduced (0.5f), 6.0f, 1.0f);

    auto inner = glass.reduced (16.0f, 8.0f);
    inner.removeFromBottom (14.0f);   // room for the L / C / R labels

    // Level is shown relative to zero: 0 dB is the vertical centre,
    // and +/-12 dB fills half the height. Hence with law = 0 the dot sits
    // exactly in the middle.
    const auto panX = [&] (float p) { return inner.getX() + (p + 1.0f) * 0.5f * inner.getWidth(); };
    const auto gainY = [&] (float g)
    {
        const float db = juce::Decibels::gainToDecibels (juce::jmax (1.0e-3f, g));
        return inner.getCentreY() - juce::jlimit (-1.0f, 1.0f, db / 12.0f) * inner.getHeight() * 0.5f;
    };

    // Grid and the L / C / R labels
    g.setColour (tmTheme::stroke().withAlpha (0.55f));
    for (int k = 0; k <= 4; ++k)
    {
        const float x = inner.getX() + inner.getWidth() * (float) k / 4.0f;
        g.drawVerticalLine ((int) x, inner.getY(), inner.getBottom());
    }
    for (int k = 0; k <= 4; ++k)
    {
        const float y = inner.getY() + inner.getHeight() * (float) k / 4.0f;
        g.drawHorizontalLine ((int) y, inner.getX(), inner.getRight());
    }
    // The zero line is brighter.
    g.setColour (tmTheme::stroke().withAlpha (0.95f));
    g.drawHorizontalLine ((int) inner.getCentreY(), inner.getX(), inner.getRight());
    g.setFont (uiFont (9.5f));
    g.setColour (tmTheme::textDim().withAlpha (0.8f));
    g.drawText ("L", juce::Rectangle<float> (inner.getX() - 14.0f, inner.getBottom() + 1.0f, 12.0f, 12.0f),
                juce::Justification::centredLeft, false);
    g.drawText ("C", juce::Rectangle<float> (panX (0.0f) - 6.0f, inner.getBottom() + 1.0f, 12.0f, 12.0f),
                juce::Justification::centred, false);
    g.drawText ("R", juce::Rectangle<float> (inner.getRight() - 2.0f, inner.getBottom() + 1.0f, 12.0f, 12.0f),
                juce::Justification::centredRight, false);

    // --- The dot's path along the pan law
    float law = 0.0f;
    if (auto* p = proc.apvts.getRawParameterValue ("panLaw")) law = p->load() * 0.01f;

    // The path uses the same level function as the DSP:
    //   law = 0  : straight (level compensated for position);
    //   law < 0  : sags downwards (quieter at the edges);
    //   law > 0  : bows upwards at the edges (louder, at most unity).
    juce::Path path;
    const int N = 128;
    for (int k = 0; k <= N; ++k)
    {
        const float p = -1.0f + 2.0f * (float) k / (float) N;
        const float lev = pathLevel (p, law);
        const float x = panX (p);
        const float y = gainY (lev);

        if (k == 0) path.startNewSubPath (x, y);
        else
        {
            // Quadratic segments give a clear but smooth bend.
            if (k >= 2 && k % 2 == 0)
                path.quadraticTo (panX (p - (2.0f / (float) N)), gainY (pathLevel (p - (2.0f / (float) N), law)), x, y);
            else
                path.lineTo (x, y);
        }
    }

    // Path shadow and the path itself
    g.setColour (tmTheme::panColour().withAlpha (0.18f));
    g.strokePath (path, juce::PathStrokeType (7.0f, juce::PathStrokeType::curved,
                                              juce::PathStrokeType::rounded));
    g.setColour (tmTheme::panColour().withAlpha (live.panOn ? 0.85f : 0.30f));
    g.strokePath (path, juce::PathStrokeType (1.8f));

    // --- The dot
    // Horizontally the dot shows the panorama (Auto-Pan). It does NOT move
    // vertically: it stays on the pan-law line. Tremolo only changes its
    // colour from dark to light.
    const float pos = juce::jlimit (-1.0f, 1.0f, live.panPos);
    const float px = panX (pos);
    const float py = gainY (pathLevel (pos, law));
    const float tg = live.tremOn ? juce::jlimit (0.0f, 1.0f, live.tremGain) : 1.0f;

    // Doppler changes the dot size: bigger while the source approaches,
    // smaller while it recedes, mirroring the pitch shift.
    const float dop = live.dopOn ? juce::jlimit (-1.0f, 1.0f, live.dopValue) : 0.0f;
    const float radius = 8.0f * (1.0f + 0.55f * dop);
    const juce::Colour lit = tmTheme::tremColour().interpolatedWith (juce::Colours::white, 0.55f);
    const juce::Colour dark = tmTheme::tremColour().withMultipliedBrightness (0.38f);

    // Soft halo: its brightness also follows Tremolo.
    g.setColour (lit.withAlpha (0.06f + 0.18f * tg));
    g.fillEllipse (px - radius * 2.4f, py - radius * 2.4f, radius * 4.8f, radius * 4.8f);

    // The dot itself: dark to light.
    g.setColour (dark.interpolatedWith (lit, tg));
    g.fillEllipse (px - radius, py - radius, radius * 2.0f, radius * 2.0f);
    g.setColour (juce::Colours::white.withAlpha (0.10f + 0.35f * tg));
    g.drawEllipse (px - radius, py - radius, radius * 2.0f, radius * 2.0f, 1.6f);

    // Pan law caption on the stage itself
    g.setFont (uiFont (9.5f));
    g.setColour (tmTheme::textDim());
    g.drawText (juce::String::formatted ("Pan Law %+.0f%%", law * 100.0f),
                full.reduced (8.0f).toNearestInt().removeFromTop (14),
                juce::Justification::topRight, false);
}

// -----------------------------------------------------------------------------
//  MeterView
// -----------------------------------------------------------------------------
void TrePanEditor::MeterView::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    const auto targetL = proc.viewPeakL.load();
    const auto targetR = proc.viewPeakR.load();
    smoothL = juce::jmax (targetL, smoothL * 0.86f);
    smoothR = juce::jmax (targetR, smoothR * 0.86f);

    const auto norm = [] (float v)
    {
        const float d = juce::Decibels::gainToDecibels (juce::jmax (1.0e-5f, v));
        return juce::jlimit (0.0f, 1.0f, (d + 48.0f) / 48.0f);
    };

    const float bw = (r.getWidth() - 3.0f) * 0.5f;
    g.setColour (tmTheme::stroke().withAlpha (0.85f));
    g.fillRoundedRectangle (r.getX(), r.getY(), bw, r.getHeight(), 2.0f);
    g.fillRoundedRectangle (r.getX() + bw + 3.0f, r.getY(), bw, r.getHeight(), 2.0f);

    g.setColour (tmTheme::text().withAlpha (0.85f));
    g.fillRoundedRectangle (r.getX(), r.getBottom() - norm (smoothL) * r.getHeight(), bw,
                            norm (smoothL) * r.getHeight(), 2.0f);
    g.fillRoundedRectangle (r.getX() + bw + 3.0f, r.getBottom() - norm (smoothR) * r.getHeight(), bw,
                            norm (smoothR) * r.getHeight(), 2.0f);
}

// -----------------------------------------------------------------------------
//  Shared helpers
// -----------------------------------------------------------------------------
// Tooltip texts for parameters and utility controls.
static juce::String tipFor (const juce::String& id)
{
    static const std::map<juce::String, juce::String> tips
    {
        { "tremOn",       "Tremolo on/off" },
        { "tremDepth",    "Amplitude modulation depth, 0-100%" },
        { "tremRate",     "LFO rate in Hz. In Beat mode this knob selects the division" },
        { "tremPhase",    "LFO phase offset, 0-360 deg" },
        { "tremSpread",   "Phase offset of the right channel for stereo tremolo, 0-180 deg" },
        { "tremWave",     "Tremolo LFO waveform" },
        { "tremSync",     "Free: rate in Hz. Beat: the Rate knob selects a musical division" },
        { "panOn",        "Auto-Pan on/off" },
        { "panDepth",     "Auto-Pan depth, 0-100%" },
        { "panRate",      "Auto-Pan rate in Hz. In Beat mode it selects the division" },
        { "panPhase",     "Auto-Pan LFO phase offset, 0-360 deg" },
        { "panWave",      "Auto-Pan LFO waveform" },
        { "panSync",      "Free: rate in Hz. Beat: the Rate knob selects a musical division" },
        { "panWidth",     "Pan travel width across the stereo field, 0-200%" },
        { "panCenter",    "Pan centre offset, -100...+100%" },
        { "panLaw",       "Level versus pan position: 0 constant, negative quieter at edges, positive louder at edges" },
        { "panMode",      "Balance: level panning. Stereo Width: widens the stereo basis" },
        { "dopOn",        "Doppler on/off" },
        { "dopDepth",     "How far the source travels: sets the pitch shift amount, 0-100%" },
        { "dopRate",      "Flight speed in Hz. In Beat mode it selects the division" },
        { "dopPhase",     "Doppler LFO phase offset, 0-360 deg" },
        { "dopWave",      "Doppler LFO waveform" },
        { "dopSync",      "Free: speed in Hz. Beat: the Rate knob selects a musical division" },
        { "dopPan",       "Pan position of the moving source, -100...+100%" },
        { "mix",          "Balance between the dry signal and the processed one, 0-100%" },
        { "inGain",       "Input gain, -24...+24 dB" },
        { "outGain",      "Output gain, -24...+24 dB" },
        { "resetOnPlay",  "Reset LFO phases when playback starts" },
        { "retrigger",    "Reset LFO phase every bar or every beat: Off / Bar / Beat" },
        { "edgeSmoothing", "Edge smoothing for Square and Saw waveforms, ms" },
    };
    auto it = tips.find (id);
    return it == tips.end() ? juce::String() : it->second;
}

void TrePanEditor::applyValueFormat (Dial& d, const juce::String& id)
{
    auto* rp = processor.apvts.getParameter (id);
    if (rp == nullptr) return;

    // AudioParameterFloat prints an interval-less value as 3.6674092. Take the
    // precision from the interval and keep the unit, so the box reads
    // "3.67 Hz" instead of a machine float. Called again whenever a knob gets
    // a fresh attachment (the Free/Beat switch rebuilds the rate one).
    const float interval = rp->getNormalisableRange().interval;
    const int   decimals = interval >= 1.0f ? 0 : (interval >= 0.1f ? 1 : 2);
    const auto  unit     = rp->getLabel();
    const auto  suffix   = unit.isNotEmpty() ? " " + unit : juce::String();

    d.slider.textFromValueFunction = [decimals, suffix] (double v)
    {
        return juce::String (v, decimals) + suffix;
    };
    d.slider.updateText();
}

void TrePanEditor::setupDial (Dial& d, const juce::String& id,
                                    const juce::String& name, juce::Colour accent)
{
    // Set the parameter range BEFORE the attachment (otherwise the knob lives in 0..1).
    if (auto* par = processor.apvts.getParameter (id))
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (par))
        {
            const auto r = rp->getNormalisableRange();
            d.slider.setRange ((double) r.start, (double) r.end, (double) r.interval);
        }

    d.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    d.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, true, 64, 15);
    d.slider.setNumDecimalPlacesToDisplay (2);
    d.slider.setColour (juce::Slider::rotarySliderFillColourId, accent);
    d.slider.setPopupDisplayEnabled (true, false, this);
    addAndMakeVisible (d.slider);

    d.attach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
        processor.apvts, id, d.slider);

    // The attachment installs the parameter's own text function, which prints
    // an interval-less float as 3.6674092. Ask the parameter for its text
    // instead: it already knows the interval and the unit.
    applyValueFormat (d, id);

    // Tooltips: what each knob does.
    const juce::String tip = tipFor (id);
    if (tip.isNotEmpty())
    {
        d.slider.setTooltip (tip);
        d.label.setTooltip (tip);
    }

    d.label.setText (name, juce::dontSendNotification);
    d.label.setFont (uiFont (11.0f));
    d.label.setColour (juce::Label::textColourId, tmTheme::textDim());
    d.label.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (d.label);
}

void TrePanEditor::layoutDial (Dial& d, juce::Rectangle<int> r)
{
    d.slider.setBounds (r.removeFromTop (r.getHeight() - 15));
    d.label.setBounds (r);
}

// The Rate knob is one control for both modes:
//   Free: the normal rate parameter in Hz;
//   Beat: the same knob selects a division from 8/1 to 1/128.
// The division value lives in the *Div parameter, so it is automatable.
void TrePanEditor::refreshRateLabel (int module)
{
    auto& s = sections[module];
    const bool bpm = s.timingOn.getToggleState();

    if (bpm)
    {
        // Switch the knob over to division selection.
        s.rate.attach.reset();
        // Division range: step 1 and a strictly linear scale. Without an
        // explicit setSkewFactor the slider keeps the Rate parameter skew
        // (0.35), which bunched the divisions towards one end.
        s.rate.slider.setRange (0.0, (double) tmod::NumDivisions - 1, 1.0);
        s.rate.slider.setSkewFactor (1.0, false);
        s.rate.slider.setValue ((double) s.divIndex, juce::dontSendNotification);
        s.rate.slider.setTextValueSuffix ({});
        s.rate.slider.textFromValueFunction = [] (double v)
        {
            const int i = juce::jlimit (0, tmod::NumDivisions - 1, (int) std::lround (v));
            return tmod::divisionLabels[i];
        };
        s.rate.slider.onValueChange = [this, module] { commitRate (module); };
        s.rate.slider.updateText();
        s.rate.label.setText ("Beat", juce::dontSendNotification);
    }
    else
    {
        s.rate.slider.onValueChange = nullptr;
        s.rate.slider.textFromValueFunction = nullptr;
        s.rate.slider.setRange (0.01, 20.0, 0.0);
        s.rate.slider.setSkewFactor (0.35f, false);
        s.rate.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, true, 64, 15);
        const juce::String rateId = module == tmod::Tremolo ? "tremRate"
                                  : (module == tmod::AutoPan ? "panRate" : "dopRate");
        s.rate.attach = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
            processor.apvts, rateId, s.rate.slider);
        applyValueFormat (s.rate, rateId);
        s.rate.label.setText ("Hz", juce::dontSendNotification);
    }
    s.rate.slider.repaint();
}

void TrePanEditor::commitRate (int module)
{
    auto& s = sections[module];
    if (! s.timingOn.getToggleState())
        return;

    s.divIndex = juce::jlimit (0, tmod::NumDivisions - 1,
                               (int) std::lround (s.rate.slider.getValue()));
    const juce::String divId = module == tmod::Tremolo ? "tremDiv"
                             : (module == tmod::AutoPan  ? "panDiv" : "dopDiv");
    if (auto* par = processor.apvts.getParameter (divId))
        par->setValueNotifyingHost (par->convertTo0to1 ((float) s.divIndex));

    refreshRateLabel (module);
}

void TrePanEditor::makeLabel (juce::Label& l, const juce::String& text)
{
    l.setText (text, juce::dontSendNotification);
    l.setFont (uiFont (10.5f));
    l.setColour (juce::Label::textColourId, tmTheme::textDim());
    l.setJustificationType (juce::Justification::centredLeft);
    addAndMakeVisible (l);
}

// -----------------------------------------------------------------------------
//  Help and Settings contents (the frames come from the library)
// -----------------------------------------------------------------------------
void TrePanEditor::TextCard::paintContent (juce::Graphics& g)
{
    const auto& t = surge::ThemeManager::get().getTheme();
    auto area = content;

    g.setColour (t.text);
    g.setFont (t.font ("title", 38.0f, true));
    g.drawText (heading, area.removeFromTop (52), juce::Justification::centredLeft, false);

    area.removeFromTop (8);
    g.setColour (t.textDim);
    g.setFont (t.font ("body", 13.5f));
    g.drawFittedText (text, area, juce::Justification::topLeft, 24, 1.0f);
}

TrePanEditor::SettingsCard::SettingsCard() : surge::CardOverlay ("Settings")
{
    addAndMakeVisible (themeLabel);
    addAndMakeVisible (themes);
    refreshThemes();

    themes.onChange = [this]
    {
        const auto& list = surge::ThemeManager::get().getThemes();
        const int i = themes.getSelectedItemIndex();
        if (i >= 0 && i < list.size())
        {
            surge::ThemeManager::get().setThemeByName (list[i].name);
            if (onThemeChanged) onThemeChanged();
        }
    };
}

void TrePanEditor::SettingsCard::refreshThemes()
{
    themes.clear (juce::dontSendNotification);
    const auto& list = surge::ThemeManager::get().getThemes();
    for (int i = 0; i < list.size(); ++i)
        themes.addItem (list[i].name, i + 1);
    for (int i = 0; i < list.size(); ++i)
        if (list[i].name == surge::ThemeManager::get().getTheme().name)
            themes.setSelectedItemIndex (i, juce::dontSendNotification);
}

void TrePanEditor::SettingsCard::applyTheme (const surge::Theme& t)
{
    surge::CardOverlay::applyTheme (t);
    themeLabel.setColour (juce::Label::textColourId, t.text);
}

void TrePanEditor::SettingsCard::layoutContent (juce::Rectangle<int> area)
{
    auto row = area.removeFromTop (28);
    themeLabel.setBounds (row.removeFromLeft (80));
    themes.setBounds (row);
}

// -----------------------------------------------------------------------------
//  Header actions
// -----------------------------------------------------------------------------
void TrePanEditor::resetAllParameters()
{
    for (auto* p : processor.getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            rp->setValueNotifyingHost (rp->getDefaultValue());
}

void TrePanEditor::storeAbSlot()
{
    abState[abSlot] = processor.apvts.copyState();
}

void TrePanEditor::selectAbSlot (int slot)
{
    if (slot == abSlot) return;

    abState[abSlot] = processor.apvts.copyState();
    if (abState[slot].isValid())
        processor.apvts.replaceState (abState[slot].createCopy());

    abSlot = slot;
    ab.setActive (slot);
}

void TrePanEditor::copyAbSlot()
{
    abState[1 - abSlot] = processor.apvts.copyState();
    ab.flashInactive();
}

// -----------------------------------------------------------------------------
//  About
// -----------------------------------------------------------------------------
void TrePanEditor::showPresetCard()
{
    if (presetCard == nullptr) return;
    presetCard->refresh();
    presetCard->setVisible (true);
    presetCard->toFront (false);
    resized();
}

void TrePanEditor::hidePresetCard()
{
    if (presetCard != nullptr)
        presetCard->setVisible (false);
}

void TrePanEditor::toggleCard (surge::CardOverlay& card)
{
    const bool show = ! card.isVisible();
    card.setVisible (show);
    if (show)
    {
        card.toFront (false);
        resized();
    }
}

// Re-applies every explicit colour after the palette changes.
// Right click over the About card switches the palette. The card closes on any
// click, so the close that follows this one is suppressed in onClose.
void TrePanEditor::mouseDown (const juce::MouseEvent& e)
{
    if (! e.mods.isPopupMenu())
    {
        suppressCloseOnce = false;
        return;
    }

    if (aboutCard != nullptr && (e.eventComponent == aboutCard.get()
                                   || aboutCard->isParentOf (e.eventComponent)))
    {
        suppressCloseOnce = true;
        juce::ignoreUnused (tmTheme::toggleScheme());
        lnf.refreshPalette();
        refreshColours();
        repaint();
    }
}

void TrePanEditor::refreshColours()
{
    titleButton.repaint();
    diceButton.repaint();

    const juce::Colour accent[] = { tmTheme::tremColour(), tmTheme::panColour(),
                                    tmTheme::dopplerColour() };
    for (int m = 0; m < tmod::NumModules; ++m)
    {
        auto& sec = sections[m];
        sec.accent = accent[m];
        sec.nameLabel.setColour (juce::Label::textColourId, sec.accent.withAlpha (0.85f));
        sec.onLabel.setColour (juce::Label::textColourId, tmTheme::text());
        sec.rate.slider.setColour (juce::Slider::rotarySliderFillColourId, sec.accent);
        sec.depth.slider.setColour (juce::Slider::rotarySliderFillColourId, sec.accent);
        sec.phase.slider.setColour (juce::Slider::rotarySliderFillColourId, sec.accent);
        if (sec.view) sec.view->repaint();
    }

    if (aboutCard != nullptr) aboutCard->repaint();

    // Every child picks up the new LookAndFeel colours on its next paint.
    for (auto* c : getChildren())
        if (c != nullptr) c->repaint();
}

void TrePanEditor::toggleAbout()
{
    if (aboutCard == nullptr) return;
    if (aboutCard->isVisible()) { aboutCard->setVisible (false); return; }

    // Same call Autophony uses: the library card places itself, at the
    // template size, instead of hand-set bounds that squeezed the title.
    aboutCard->showIn (*this, 460, 300);
    aboutCard->toFront (true);
}

void TrePanEditor::rollRandom()
{
    juce::Random rnd (juce::Random::getSystemRandom().nextInt());

    auto setParam = [this] (const juce::String& id, float value)
    {
        if (auto* par = processor.apvts.getParameter (id))
            par->setValueNotifyingHost (par->convertTo0to1 (value));
    };

    // Usable, not arbitrary values: ranges are tuned for a working sound.
    const char* onIds[]    = { "tremOn", "panOn", "dopOn" };
    const char* depIds[]   = { "tremDepth", "panDepth", "dopDepth" };
    const char* rateIds[]  = { "tremRate", "panRate", "dopRate" };
    const char* syncIds[]  = { "tremSync", "panSync", "dopSync" };
    const char* divIds[]   = { "tremDiv", "panDiv", "dopDiv" };
    const char* waveIds[]  = { "tremWave", "panWave", "dopWave" };

    for (int m = 0; m < tmod::NumModules; ++m)
    {
        setParam (onIds[m],   rnd.nextBool() ? 1.0f : 0.0f);
        setParam (depIds[m],  20.0f + rnd.nextFloat() * 70.0f);
        setParam (rateIds[m], 0.15f + rnd.nextFloat() * 6.0f);
        // Prefer sine/triangle, which sound more musical than the sharp shapes.
        const int wave = rnd.nextInt (10) < 6 ? rnd.nextInt (2) : 2 + rnd.nextInt (4);
        setParam (waveIds[m], (float) wave);
        const bool sync = rnd.nextFloat() < 0.35f;
        setParam (syncIds[m], sync ? 1.0f : 0.0f);
        // Divisions from 1/1 to 1/32 are the working range.
        setParam (divIds[m], (float) rnd.nextInt (6));
    }

    setParam ("panWidth",  60.0f + rnd.nextFloat() * 100.0f);
    setParam ("panCenter", (rnd.nextFloat() - 0.5f) * 40.0f);
    setParam ("panLaw",    (rnd.nextFloat() - 0.5f) * 100.0f);
    setParam ("dopPan",    (rnd.nextFloat() - 0.5f) * 80.0f);
    setParam ("tremSpread", (float) rnd.nextInt (7) * 30.0f);
    setParam ("mix", 100.0f);

    // Rate/Phase knobs re-read the mode after a Free/Beat switch.
    for (int m = 0; m < tmod::NumModules; ++m)
    {
        auto& s = sections[m];
        if (auto* raw = processor.apvts.getRawParameterValue (syncIds[m]))
            s.timingOn.setToggleState (*raw > 0.5f, juce::dontSendNotification);
        if (auto* raw = processor.apvts.getRawParameterValue (divIds[m]))
            s.divIndex = (int) *raw;
        refreshRateLabel (m);
    }
}

// -----------------------------------------------------------------------------
//  Constructor
// -----------------------------------------------------------------------------
TrePanEditor::TrePanEditor (TrePanProcessor& p)
    : AudioProcessorEditor (&p), processor (p), meter (p), stage (p)
{
    setLookAndFeel (&lnf);
    tooltip.setLookAndFeel (&lnf);

    addAndMakeVisible (titleButton);
    titleButton.onClick = [this] { toggleAbout(); };

    addAndMakeVisible (diceButton);
    diceButton.onClick = [this] { diceButton.roll(); rollRandom(); };

    // --- Header: the full control set every SurgeUI plugin carries ----------
    resetAllButton.setTitle ("Reset all parameters");
    resetAllButton.setTooltip ("Reset all parameters to their defaults");
    resetAllButton.onClick = [this] { resetAllParameters(); };
    addAndMakeVisible (resetAllButton);

    undoRedo = std::make_unique<surge::SplitButton> (juce::CharPointer_UTF8 ("\xe2\x86\xb6"),
                                                     juce::CharPointer_UTF8 ("\xe2\x86\xb7"));
    undoRedo->setTooltip ("Undo / redo parameter changes");
    undoRedo->onLeft  = [this] { processor.undoManager.undo(); };
    undoRedo->onRight = [this] { processor.undoManager.redo(); };
    addAndMakeVisible (*undoRedo);

    ab.setTooltip ("A/B compare: click A or B to switch, the arrow copies the active slot");
    ab.onSelect = [this] (int slot) { selectAbSlot (slot); };
    ab.onCopy   = [this] { copyAbSlot(); };
    addAndMakeVisible (ab);

    presetManager = std::make_unique<surge::PresetManager> (processor.apvts, "TrePan");
    presetManager->setFactoryPresets ({
        { "Init",       {} },
        { "Tremolo",    { { "tremOn", 1.0f }, { "tremDepth", 70.0f }, { "tremRate", 5.0f } } },
        { "Auto-Pan",   { { "panOn", 1.0f }, { "panDepth", 80.0f } } },
        { "Doppler",    { { "dopOn", 1.0f } } },
        { "Slow Sweep", { { "panOn", 1.0f }, { "panSync", 1.0f } } } });
    presetManager->load (0);

    // Same split as every SurgeUI plugin: the strip on the panel steps through
    // sounds and opens the plate from its NAME; SAVE and export live on the
    // plate, not duplicated in the strip.
    presetBar = std::make_unique<surge::PresetBar> (*presetManager);
    presetBar->setShowSaveExport (false);
    presetBar->onNameClicked = [this] { showPresetCard(); };
    addAndMakeVisible (*presetBar);

    presetCard = std::make_unique<surge::PresetCard> (*presetManager);
    addChildComponent (*presetCard);
    presetCard->setVisible (false);   // addChildComponent leaves it visible
    presetCard->onClose = [this] { hidePresetCard(); };
    presetCard->onPresetChosen = [this] (int)
    {
        hidePresetCard();
        if (presetBar != nullptr) presetBar->refresh();
    };
    presetCard->onSaveRequested = [this]
    {
        // The plate asks for the name itself; the list just needs re-reading.
        if (presetBar != nullptr) presetBar->refresh();
    };

    settingsButton.onClick = [this]
    {
        toggleCard (*settingsCard);
        settingsButton.setCardOpen (settingsCard->isVisible());
    };
    addAndMakeVisible (settingsButton);

    helpButton.setTooltip ("Controls and gestures");
    helpButton.onClick = [this] { toggleCard (*helpCard); };
    addAndMakeVisible (helpButton);

    helpCard = std::make_unique<TextCard> ("Help", "Controls",
        "Knob: drag up/down; double-click resets the value.\n"
        "ON switches a module in; its strip and scope light up.\n"
        "TIMING: Hz in Free, a musical division in Beat.\n"
        "DICE: left click randomises, right click undoes the roll.\n"
        "A/B: two complete settings, the arrow copies across.\n"
        "Reset returns every parameter to its default.");
    helpCard->onClose = [this] { helpCard->setVisible (false); };
    addChildComponent (*helpCard);

    settingsCard = std::make_unique<SettingsCard>();
    settingsCard->onThemeChanged = [this]
    {
        // The library widgets follow ThemeManager themselves; the plugin's own
        // drawing reads the cached tmTheme scheme and needs this nudge.
        tmTheme::refreshScheme();
        lnf.refreshPalette();
        refreshColours();
        repaint();
    };
    settingsCard->onClose = [this]
    {
        settingsCard->setVisible (false);
        settingsButton.setCardOpen (false);
    };
    addChildComponent (*settingsCard);

    {
        surge::AboutCard::Info info;
        info.name         = "TrePan";
        info.author       = "Eoin Gairleog aka Omega9";
        info.version      = JucePlugin_VersionString;
        info.website      = "https://omega9.web.app";
        info.websiteLabel = "omega9.web.app";

        // Шапка TrePan рисует знак и слово своей процедурой. Отдаём эту же
        // процедуру карточке: в About знак не может выглядеть иначе и не
        // зависит от того, векторный он или растровый.
        info.brand = [] (juce::Graphics& g, juce::Rectangle<float> area)
        {
            paintLogoBlock (g, area, tmTheme::text(), false);
        };

        aboutCard = std::make_unique<surge::AboutCard> (info);
        aboutCard->addLink (info.websiteLabel, info.website);
        aboutCard->onClose = [this]
        {
            // A right click switches the palette and must not also close the card.
            if (suppressCloseOnce) { suppressCloseOnce = false; return; }
            toggleAbout();
        };
        aboutCard->setVisible (false);

        // Palette switch stays on the card: right click anywhere over it.
        aboutCard->addMouseListener (this, true);
        addChildComponent (*aboutCard);
    }


    resetPhaseButton.onClick = [this] { processor.resetPhases(); };
    resetPhaseButton.setTooltip ("Reset the LFO phases and restart the modulation cycle");
    addAndMakeVisible (resetPhaseButton);

    retrigBox.addItemList ({ "Retrigger: Off", "Retrigger: Bar", "Retrigger: Beat" }, 1);
    retrigBox.setSelectedId ((int) processor.apvts.getRawParameterValue ("retrigger")->load() + 1,
                             juce::dontSendNotification);
    retrigBox.onChange = [this]
    {
        if (auto* par = processor.apvts.getParameter ("retrigger"))
            par->setValueNotifyingHost (par->convertTo0to1 ((float) (retrigBox.getSelectedId() - 1)));
    };
    retrigBox.setTooltip ("Reset the LFO phase every bar or every beat during playback");
    addAndMakeVisible (retrigBox);

    edgeBox.addItemList ({ "Edge 5 ms", "Edge 20 ms", "Edge 60 ms", "Edge 140 ms" }, 1);
    edgeBox.setSelectedItemIndex (1, juce::dontSendNotification);
    edgeBox.onChange = [this]
    {
        static const float v[] = { 5.0f, 20.0f, 60.0f, 140.0f };
        if (auto* par = processor.apvts.getParameter ("edgeSmoothing"))
            par->setValueNotifyingHost (par->convertTo0to1 (v[juce::jlimit (0, 3, edgeBox.getSelectedItemIndex())]));
    };
    edgeBox.setTooltip ("Edge smoothing for Square and Saw: larger values soften the attack");
    addAndMakeVisible (edgeBox);

    addAndMakeVisible (stage);

    const char* names[]  = { "TREMOLO", "AUTO-PAN", "DOPPLER" };
    const juce::Colour accent[] = { tmTheme::tremColour(), tmTheme::panColour(),
                                    tmTheme::dopplerColour() };
    for (int m = 0; m < tmod::NumModules; ++m)
    {
        sections[m].name   = names[m];
        sections[m].accent = accent[m];
    }

    struct Def
    {
        juce::String on, depth, rate, sync, div, wave, phase;
        juce::StringArray waves;
    };
    const Def defs[] = {
        { "tremOn", "tremDepth", "tremRate", "tremSync", "tremDiv", "tremWave", "tremPhase",
          tremWaveLabels },
        { "panOn", "panDepth", "panRate", "panSync", "panDiv", "panWave", "panPhase",
          panWaveLabels },
        { "dopOn", "dopDepth", "dopRate", "dopSync", "dopDiv", "dopWave", "dopPhase",
          panWaveLabels }
    };

    for (int m = 0; m < tmod::NumModules; ++m)
    {
        auto& s = sections[m];
        const auto& d = defs[m];

        s.nameLabel.setText (s.name, juce::dontSendNotification);
        s.nameLabel.setFont (uiFont (10.5f, true));
        s.nameLabel.setColour (juce::Label::textColourId, s.accent.withAlpha (0.85f));
        addAndMakeVisible (s.nameLabel);

        s.on.setButtonText ("");
        makeLabel (s.onLabel, "ON");
        s.onLabel.setColour (juce::Label::textColourId, tmTheme::text());
        addAndMakeVisible (s.on);
        s.onAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (
            processor.apvts, d.on, s.on);
        // The status strip repaints at once instead of waiting for the timer.
        s.on.onStateChange = [this, m] { repaint (sectionsArea[m].getX(), sectionsArea[m].getY() - 4,
                                                  sectionsArea[m].getWidth(), 8); };

        setupDial (s.depth, d.depth, "Depth", s.accent);
        setupDial (s.rate,  d.rate,  "Rate",  s.accent);
        setupDial (s.phase, d.phase, "Phase", s.accent);

        makeLabel (s.waveformLabel, "Waveform");

        // The division lives in the section (set by the Rate knob in Beat mode).
        if (auto* raw = processor.apvts.getRawParameterValue (d.div))
            s.divIndex = (int) *raw;

        // Free / Beat switch right below the Rate knob, without a caption.
        s.timingOn.setButtonText ("");
        s.timingOn.setTooltip ("Free: Rate in Hz. Beat: the Rate knob selects a musical division");
        addAndMakeVisible (s.timingOn);
        if (auto* raw = processor.apvts.getRawParameterValue (d.sync))
            s.timingOn.setToggleState (*raw > 0.5f, juce::dontSendNotification);
        s.timingOn.onClick = [this, m, d]
        {
            if (auto* par = processor.apvts.getParameter (d.sync))
                par->setValueNotifyingHost (sections[m].timingOn.getToggleState() ? 1.0f : 0.0f);
            refreshRateLabel (m);
        };

        s.waveform.addItemList (d.waves, 1);
        s.waveform.setTooltip (m == tmod::Tremolo
                               ? "Tremolo LFO waveform: Sine, Triangle, Square, Saw, Random"
                               : (m == tmod::AutoPan
                                      ? "Auto-Pan LFO waveform: Sine, Triangle, Square, Saw, Random"
                                      : "Doppler LFO waveform: Sine, Triangle, Square, Saw, Random"));
        s.waveformLabel.setTooltip (s.waveform.getTooltip());
        s.waveform.onChange = [this, m, d]
        {
            if (auto* par = processor.apvts.getParameter (d.wave))
                par->setValueNotifyingHost (par->convertTo0to1 ((float) sections[m].waveform.getSelectedItemIndex()));
        };
        if (auto* raw = processor.apvts.getRawParameterValue (d.wave))
            s.waveform.setSelectedItemIndex ((int) raw->load(), juce::dontSendNotification);
        addAndMakeVisible (s.waveform);

        refreshRateLabel (m);

        // Per-module LFO view, separate from the shared stage.
        s.view = std::make_unique<surge::LFOView>();
        surge::LFOView::Live lv;
        lv.wave   = s.waveform.getSelectedItemIndex();
        lv.colour = s.accent;
        lv.on     = s.on.getToggleState();
        lv.title  = s.name;
        s.view->setLive (lv);
        addAndMakeVisible (*s.view);
    }

    // --- Tremolo: Stereo Offset
    {
        auto& s = sections[tmod::Tremolo];
        makeLabel (s.extraLabelA, "Stereo");
        auto* cb = new juce::ComboBox();
        cb->addItemList ({ "0 deg", "30 deg", "60 deg", "90 deg", "120 deg", "150 deg", "180 deg" }, 1);
        cb->setTooltip ("Phase offset between channels: 0 deg moves both channels together, 180 deg in opposite");
        s.extraLabelA.setTooltip (cb->getTooltip());
        cb->onChange = [this, cb]
        {
            if (auto* par = processor.apvts.getParameter ("tremSpread"))
                par->setValueNotifyingHost (par->convertTo0to1 ((float) (cb->getSelectedId() - 1) * 30.0f));
        };
        if (auto* raw = processor.apvts.getRawParameterValue ("tremSpread"))
            cb->setSelectedItemIndex ((int) std::lround (raw->load() / 30.0f), juce::dontSendNotification);
        addAndMakeVisible (cb);
        s.extraB.reset (cb);
    }

    // --- Auto-Pan: Width, Center, Pan Law, Mode
    {
        auto& s = sections[tmod::AutoPan];
        s.extraDialA = std::make_unique<Dial>();
        s.extraDialB = std::make_unique<Dial>();
        setupDial (*s.extraDialA, "panWidth", "Width", s.accent);
        setupDial (*s.extraDialB, "panCenter", "Center", s.accent);

        // Pan Law is a separate knob, laid out in resized().
        // Mode is a compact ComboBox.
        makeLabel (s.extraLabelB, "Mode");
        auto* cb = new juce::ComboBox();
        cb->addItemList ({ "Balance", "Stereo Width" }, 1);
        cb->setTooltip ("Balance: level pans across the stereo field. "
                        "Stereo Width: widens the stereo basis (M/S)");
        s.extraLabelB.setTooltip (cb->getTooltip());
        cb->onChange = [this, cb]
        {
            if (auto* par = processor.apvts.getParameter ("panMode"))
                par->setValueNotifyingHost (par->convertTo0to1 ((float) cb->getSelectedId() - 1));
        };
        if (auto* raw = processor.apvts.getRawParameterValue ("panMode"))
            cb->setSelectedItemIndex ((int) raw->load(), juce::dontSendNotification);
        addAndMakeVisible (cb);
        s.extraA.reset (cb);
    }

    // --- Doppler: Position (the flight path centre)
    {
        auto& s = sections[tmod::Doppler];
        s.extraDialA = std::make_unique<Dial>();
        setupDial (*s.extraDialA, "dopPan", "Position", s.accent);
    }

    // --- Global parameters
    setupDial (mix,    "mix",    "MIX",    tmTheme::textDim());
    setupDial (inGain, "inGain", "IN",     tmTheme::textDim());
    setupDial (outGain,"outGain","OUT",    tmTheme::textDim());

    addAndMakeVisible (meter);

    setOpaque (true);
    setResizable (true, true);
    setResizeLimits (900, 638, 1800, 1100);

    // Size is set only after all child components exist:
    // setSize() calls resized() synchronously.
    setSize (BaseWidth, BaseHeight);

    startTimerHz (30);
}

// -----------------------------------------------------------------------------
void TrePanEditor::paint (juce::Graphics& g)
{
    g.fillAll (tmTheme::bg());

    // Header
    auto head = getLocalBounds().removeFromTop (76).toFloat();
    juce::ColourGradient gr (tmTheme::panelHi(), head.getX(), head.getY(),
                             tmTheme::panel().darker (0.25f), head.getX(), head.getBottom(), false);
    g.setGradientFill (gr);
    g.fillRect (head);
    g.setColour (tmTheme::metalHi().withAlpha (0.10f));
    g.drawHorizontalLine (0, 0.0f, (float) getWidth());
    g.setColour (tmTheme::stroke());
    g.drawHorizontalLine (75, 0.0f, (float) getWidth());
    g.setColour (tmTheme::metalLo().withAlpha (0.55f));
    g.drawHorizontalLine (76, 0.0f, (float) getWidth());

    // Section panels
    for (int m = 0; m < tmod::NumModules; ++m)
    {
        auto& s = sections[m];
        auto sec = sectionsArea[m].toFloat();
        tmTheme::paintPlate (g, sec, 9.0f);

        // Module strip - the enable indicator, same idea as in the LFO view:
        // ON is the saturated module colour, OFF a muted grey. Drawn last
        // so the panel background cannot cover it.
        const auto on = s.on.getToggleState();
        auto strip = sectionsArea[m].toFloat().removeFromTop (4.0f);
        g.setColour (on ? s.accent
                        : s.accent.withSaturation (0.10f).withBrightness (0.26f));
        g.fillRoundedRectangle (strip, 2.0f);
        if (! on)
        {
            g.setColour (tmTheme::panel().withAlpha (0.55f));
            g.fillRoundedRectangle (strip, 2.0f);
        }
    }

    // Bottom panel
    tmTheme::paintPlate (g, bottomArea.toFloat(), 9.0f);


}

// Darkening above child components: enabled in BYPASS.
// -----------------------------------------------------------------------------
void TrePanEditor::resized()
{
    auto area = getLocalBounds();

    auto header = area.removeFromTop (76).reduced (12, 0);
    titleButton.setBounds (header.removeFromLeft (300).reduced (0, 4));

    // Presets sit next to the logo: the sound is the first thing a person
    // looks for. The button cluster keeps the right edge.
    if (presetBar != nullptr)
    {
        header.removeFromLeft (10);
        presetBar->setBounds (header.removeFromLeft (340).withSizeKeepingCentre (340, 28));
        header.removeFromLeft (10);
    }

    auto rightSide = header;
    const int clusterGap = 6;
    auto take = [&rightSide, clusterGap] (int w)
    {
        auto r = rightSide.removeFromRight (w);
        rightSide.removeFromRight (clusterGap);
        return r;
    };

    settingsButton.setBounds (take (30).withSizeKeepingCentre (28, 28));
    helpButton.setBounds (take (30).withSizeKeepingCentre (28, 28));
    diceButton.setBounds (take (30).withSizeKeepingCentre (28, 28));
    if (undoRedo != nullptr)
        undoRedo->setBounds (take (68).withSizeKeepingCentre (66, 28));
    resetAllButton.setBounds (take (32).withSizeKeepingCentre (30, 28));
    ab.setBounds (take (100).withSizeKeepingCentre (98, 28));


    // About card is centred and drawn above the other components.
    for (surge::CardOverlay* card : { static_cast<surge::CardOverlay*> (helpCard.get()),
                                      static_cast<surge::CardOverlay*> (settingsCard.get()),
                                      static_cast<surge::CardOverlay*> (presetCard.get()) })
        if (card != nullptr && card->isVisible())
            card->setBounds ((getWidth() - 420) / 2, (getHeight() - 260) / 2, 420, 260);



    area.removeFromTop (6);

    const int margin = 12;
    const int gap = 10;

    bottomArea = juce::Rectangle<int> (margin, getHeight() - 104, getWidth() - margin * 2, 92);

    // Shared stage above the sections.
    // Taller than before, but never below the height where grid and dot show.
    // Shared stage: about twice the previous height (40 % of the free area).
    const int stageH = juce::jlimit (150, 260, (int) ((bottomArea.getY() - area.getY()) * 0.40f));
    stageArea = juce::Rectangle<int> (margin, area.getY(), getWidth() - margin * 2, stageH);
    stage.setBounds (stageArea);
    area.removeFromTop (stageH + gap);

    const int secW = (area.getWidth() - margin * 2 - gap * (tmod::NumModules - 1)) / tmod::NumModules;

    for (int m = 0; m < tmod::NumModules; ++m)
    {
        auto& s = sections[m];
        const int x = margin + m * (secW + gap);
        const int y = area.getY();
        // Section height follows the content: knobs, lists, Mode, no empty space.
        const int h = juce::jmin (bottomArea.getY() - y - gap, 352);
        sectionsArea[m] = juce::Rectangle<int> (x, y, secW, h);

        auto block = sectionsArea[m].reduced (10, 8);

        // On the left, the only working enable switch of the module.
        // Next to it the module name, so the switch is labelled.
        auto title = block.removeFromTop (24);
        s.on.setBounds (title.removeFromLeft (42).withSizeKeepingCentre (40, 22));
        s.onLabel.setBounds (title.removeFromLeft (24));
        title.removeFromLeft (4);
        s.nameLabel.setBounds (title);

        block.removeFromTop (2);

        // Per-module LFO view.
        if (s.view)
            s.view->setBounds (block.removeFromTop (40));
        block.removeFromTop (4);

        auto dialRow = block.removeFromTop (juce::jmax (88, juce::jmin (118, block.getHeight() / 4)));
        const int dialRowX = dialRow.getX();
        const int dw = dialRow.getWidth() / 3;
        auto dials = dialRow;
        layoutDial (s.depth, dials.removeFromLeft (dw).reduced (3, 0));
        layoutDial (s.rate,  dials.removeFromLeft (dw).reduced (3, 0));
        layoutDial (s.phase, dials.reduced (3, 0));

        block.removeFromTop (4);

        // Free/Beat switch centred in the middle third, right below Rate.
        {
            auto row = block.removeFromTop (20);
            auto cell = juce::Rectangle<int> (dialRowX + dw, row.getY(), dw, row.getHeight());
            s.timingOn.setBounds (cell.withSizeKeepingCentre (34, 18));
        }
        block.removeFromTop (8);

        // Waveform list - the only remaining one.
        auto row = block.removeFromTop (25);
        s.waveformLabel.setBounds (row.removeFromLeft (62));
        row.removeFromLeft (4);
        s.waveform.setBounds (row);
        block.removeFromTop (4);

        if (m == tmod::Tremolo)
        {
            auto r2 = block.removeFromTop (26);
            s.extraLabelA.setBounds (r2.removeFromLeft (62));
            r2.removeFromLeft (4);
            if (s.extraB) s.extraB->setBounds (r2);
        }
        else if (m == tmod::Doppler)
        {
            // Position: one knob below the Waveform list.
            const int knobH = juce::jlimit (74, 108, block.getHeight() - 6);
            auto knobs = block.removeFromTop (knobH);
            if (s.extraDialA) layoutDial (*s.extraDialA, knobs.reduced (3, 0));
        }
        else
        {
            // Width / Center / Pan Law in one row at full size.
            // The height is taken from what is left so the Mode row always fits.
            const int modeRowH = 25;
            const int knobH = juce::jlimit (74, 108, block.getHeight() - modeRowH - 6);
            auto knobs = block.removeFromTop (knobH);
            const int kw = knobs.getWidth() / 3;
            if (s.extraDialA) layoutDial (*s.extraDialA, knobs.removeFromLeft (kw).reduced (3, 0));
            if (s.extraDialB) layoutDial (*s.extraDialB, knobs.removeFromLeft (kw).reduced (3, 0));

            if (! panLawDial)
            {
                panLawDial = std::make_unique<Dial>();
                setupDial (*panLawDial, "panLaw", "Pan Law", s.accent);
            }
            layoutDial (*panLawDial, knobs.reduced (3, 0));

            block.removeFromTop (4);
            auto r3 = block.removeFromTop (25);
            s.extraLabelB.setBounds (r3.removeFromLeft (62));
            r3.removeFromLeft (4);
            if (s.extraA) s.extraA->setBounds (r3);
        }
    }

    // Bottom panel
    auto bp = bottomArea.reduced (12, 8);

    // The label sits above the knob, which takes the rest of the height.
    auto compact = [] (Dial& d, juce::Rectangle<int> r)
    {
        d.label.setBounds (r.removeFromTop (13));
        d.slider.setBounds (r);
    };
    compact (mix,    bp.removeFromLeft (86));
    compact (inGain, bp.removeFromLeft (86));
    compact (outGain,bp.removeFromLeft (86));

    bp.removeFromLeft (16);
    meter.setBounds (bp.removeFromLeft (22).reduced (0, 4));

    // Reset / Retrigger / Edge pinned to the right edge of the bottom panel.
    auto right = bp.removeFromRight (92 + 6 + 136 + 6 + 112);
    resetPhaseButton.setBounds (right.removeFromLeft (92).withSizeKeepingCentre (88, 24));
    right.removeFromLeft (6);
    retrigBox.setBounds (right.removeFromLeft (136).withSizeKeepingCentre (132, 24));
    right.removeFromLeft (6);
    edgeBox.setBounds (right.removeFromLeft (112).withSizeKeepingCentre (108, 24));
}

// -----------------------------------------------------------------------------
void TrePanEditor::timerCallback()
{
    StageView::Live live;
    live.panPos   = processor.viewPanPos.load();
    live.tremGain = processor.viewTremGain.load();
    live.dopValue = processor.viewValue[tmod::Doppler].load();
    live.panOn    = sections[tmod::AutoPan].on.getToggleState();
    live.tremOn   = sections[tmod::Tremolo].on.getToggleState();
    live.dopOn    = sections[tmod::Doppler].on.getToggleState();
    stage.setLive (live);

    // Each section updates ITS OWN LFO view.
    for (int m = 0; m < tmod::NumModules; ++m)
    {
        auto& s = sections[m];
        if (s.view == nullptr)
            continue;

        surge::LFOView::Live lv;
        lv.wave   = s.waveform.getSelectedItemIndex();
        lv.phase  = processor.viewPhase[m].load();
        lv.on     = s.on.getToggleState();
        lv.colour = s.accent;
        lv.title  = s.name;
        s.view->setLive (lv);
    }

    if (undoRedo != nullptr)
    {
        undoRedo->setLeftEnabled (processor.undoManager.canUndo());
        undoRedo->setRightEnabled (processor.undoManager.canRedo());
    }

    meter.repaint();
    repaint (0, 0, getWidth(), 58);

    // Status strips: cheap repaint of narrow areas so the colour
    // matches ON/OFF even when changed by automation.
    for (int m = 0; m < tmod::NumModules; ++m)
        repaint (sectionsArea[m].getX(), sectionsArea[m].getY(), sectionsArea[m].getWidth(), 6);
}
