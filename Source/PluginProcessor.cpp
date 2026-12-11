#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

using namespace tmod;

// =============================================================================
//  Parameter identifiers
// =============================================================================
namespace ids
{
static const juce::String bypass = "bypass";
static const juce::String mix    = "mix";
static const juce::String inGain = "inGain";
static const juce::String outGain = "outGain";

static const juce::String tOn   = "tremOn";
static const juce::String tDep  = "tremDepth";
static const juce::String tRate = "tremRate";
static const juce::String tSync = "tremSync";
static const juce::String tDiv  = "tremDiv";
static const juce::String tWave = "tremWave";
static const juce::String tPh   = "tremPhase";
static const juce::String tSpr  = "tremSpread";

static const juce::String pOn   = "panOn";
static const juce::String pDep  = "panDepth";
static const juce::String pRate = "panRate";
static const juce::String pSync = "panSync";
static const juce::String pDiv  = "panDiv";
static const juce::String pWave = "panWave";
static const juce::String pPh   = "panPhase";
static const juce::String pWid  = "panWidth";
static const juce::String pCen  = "panCenter";
static const juce::String pLaw  = "panLaw";
static const juce::String pMode = "panMode";

static const juce::String dOn   = "dopOn";
static const juce::String dDep  = "dopDepth";
static const juce::String dRate = "dopRate";
static const juce::String dSync = "dopSync";
static const juce::String dDiv  = "dopDiv";
static const juce::String dWave = "dopWave";
static const juce::String dPh   = "dopPhase";
static const juce::String dPan  = "dopPan";

static const juce::String reset  = "resetOnPlay";
static const juce::String retrig = "retrigger";
static const juce::String edge   = "edgeSmoothing";
}

// -----------------------------------------------------------------------------
//  Parameter factory helpers
// -----------------------------------------------------------------------------
static void addBool (juce::AudioProcessorValueTreeState::ParameterLayout& l,
                     const juce::String& id, const juce::String& name, bool def)
{
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { id, 1 }, name, def));
}

static void addFloat (juce::AudioProcessorValueTreeState::ParameterLayout& l,
                      const juce::String& id, const juce::String& name,
                      juce::NormalisableRange<float> range, float def,
                      const juce::String& suffix = {})
{
    juce::AudioParameterFloatAttributes attrs;
    if (suffix.isNotEmpty()) attrs = attrs.withLabel (suffix);
    auto p = std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name, range, def, attrs);
    l.add (std::move (p));
}

static void addChoice (juce::AudioProcessorValueTreeState::ParameterLayout& l,
                       const juce::String& id, const juce::String& name,
                       const juce::StringArray& items, int def)
{
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { id, 1 }, name, items, def));
}

juce::AudioProcessorValueTreeState::ParameterLayout TrePanProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;

    addBool  (l, ids::bypass,  "Bypass", false);
    addFloat (l, ids::mix,     "Mix",   { 0.0f, 100.0f, 1.0f }, 100.0f, "%");
    addFloat (l, ids::inGain,  "Input",  { -24.0f, 24.0f, 0.1f }, 0.0f, "dB");
    addFloat (l, ids::outGain, "Output", { -24.0f, 24.0f, 0.1f }, 0.0f, "dB");

    addBool   (l, ids::tOn,   "Tremolo On", false);
    addFloat  (l, ids::tDep,  "Tremolo Depth",  { 0.0f, 100.0f, 0.1f }, 50.0f, "%");
    addFloat  (l, ids::tRate, "Tremolo Rate",   { 0.01f, 20.0f, 0.0f, 0.35f }, 5.0f, "Hz");
    addBool   (l, ids::tSync, "Tremolo Sync", false);
    addChoice (l, ids::tDiv,  "Tremolo Division", divisionLabels, 3);
    addChoice (l, ids::tWave, "Tremolo Waveform", tremWaveLabels, 0);
    addFloat  (l, ids::tPh,   "Tremolo Phase", { 0.0f, 360.0f, 1.0f }, 0.0f, "deg");
    addFloat  (l, ids::tSpr,  "Tremolo Stereo Offset", { 0.0f, 180.0f, 1.0f }, 0.0f, "deg");

    addBool   (l, ids::pOn,   "Auto-Pan On", false);
    addFloat  (l, ids::pDep,  "Auto-Pan Depth", { 0.0f, 100.0f, 0.1f }, 100.0f, "%");
    addFloat  (l, ids::pRate, "Auto-Pan Rate",  { 0.01f, 20.0f, 0.0f, 0.35f }, 2.5f, "Hz");
    addBool   (l, ids::pSync, "Auto-Pan Sync", false);
    addChoice (l, ids::pDiv,  "Auto-Pan Division", divisionLabels, 3);
    addChoice (l, ids::pWave, "Auto-Pan Waveform", panWaveLabels, 0);
    addFloat  (l, ids::pPh,   "Auto-Pan Phase", { 0.0f, 360.0f, 1.0f }, 0.0f, "deg");
    addFloat  (l, ids::pWid,  "Auto-Pan Width", { 0.0f, 200.0f, 1.0f }, 100.0f, "%");
    addFloat  (l, ids::pCen,  "Auto-Pan Center", { -100.0f, 100.0f, 1.0f }, 0.0f, "%");
    addFloat  (l, ids::pLaw,  "Auto-Pan Pan Law", { -100.0f, 100.0f, 1.0f }, 0.0f, "%");
    addChoice (l, ids::pMode, "Auto-Pan Mode", { "Balance", "Stereo Width" }, 0);

    // --- Doppler: standalone module with its own LFO --------------------------
    addBool   (l, ids::dOn,   "Doppler On", false);
    addFloat  (l, ids::dDep,  "Doppler Depth", { 0.0f, 100.0f, 0.1f }, 60.0f, "%");
    addFloat  (l, ids::dRate, "Doppler Rate",  { 0.01f, 20.0f, 0.0f, 0.35f }, 1.0f, "Hz");
    addBool   (l, ids::dSync, "Doppler Sync", false);
    addChoice (l, ids::dDiv,  "Doppler Division", divisionLabels, 3);
    addChoice (l, ids::dWave, "Doppler Waveform", panWaveLabels, 0);
    addFloat  (l, ids::dPh,   "Doppler Phase", { 0.0f, 360.0f, 1.0f }, 0.0f, "deg");
    addFloat  (l, ids::dPan,  "Doppler Position", { -100.0f, 100.0f, 0.1f }, 0.0f, "%");

    addBool   (l, ids::reset,  "Reset LFO on Play", false);
    addChoice (l, ids::retrig, "Retrigger", { "Off", "Bar", "Beat" }, 0);
    addFloat  (l, ids::edge,   "Edge Smoothing", { 1.0f, 200.0f, 0.5f }, 30.0f, "ms");

    return l;
}

TrePanProcessor::TrePanProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, &undoManager, "PARAMS", createLayout())
{
    for (auto& a : viewPhase) a.store (0.0f);
    for (auto& a : viewValue) a.store (0.0f);

    for (auto& lf : lfos)
    {
        lf.rndSeed = 0x1234567u + (uint32_t) (&lf - lfos.data()) * 7919u;
        lf.lastWave = -1;
    }

    for (auto* p : apvts.processor.getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            apvts.addParameterListener (rp->getParameterID(), this);

    // Doppler delay line: ~35 ms plus headroom for fractional reads.
    dopplerSize = juce::jmax (64, (int) std::ceil (sampleRate * (kDopplerMaxMs + 5) * 0.001) + 4);
    dopplerBuf.setSize (2, dopplerSize, false, true, false);
    dopplerBuf.clear();
    dopplerChannels = 0;
    dopplerWrite = 0;
    dopplerReadInt = 0;
    dopplerFracAcc = 0.0f;
    dopplerSmoothPos = 0.0f;

    paramDirty.store (true);
}

void TrePanProcessor::parameterChanged (const juce::String&, float)
{
    paramDirty.store (true);
}

TrePanProcessor::~TrePanProcessor()
{
    for (auto* p : apvts.processor.getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (p))
            apvts.removeParameterListener (rp->getParameterID(), this);
}

void TrePanProcessor::prepareToPlay (double newSampleRate, int)
{
    sampleRate = newSampleRate > 0.0 ? newSampleRate : 44100.0;
    smoothCoeff = (float) std::exp (-1.0 / (0.008 * sampleRate));
    edgeCoeff = 0.0f;
    lastEdgeMs = -1.0f;

    resetModuleState();

    for (auto& lf : lfos)
    {
        lf.phase = 0.0;
        lf.inc = 0.0;
        lf.smooth = 0.0f;
        lf.stepRaw = 0.0f;
        lf.crossA = lf.crossB = 0.0f;
        lf.rndValue = 0.0f;
        lf.lastWave = -1;
        lf.lastFrac = 0.0;
        lf.forceStart = false;
    }

    paramDirty.store (true);
}

void TrePanProcessor::resetPhases() noexcept
{
    for (auto& lf : lfos)
    {
        lf.phase = 0.0;
        lf.stepRaw = 0.0f;
        lf.smooth = 0.0f;
        lf.crossA = lf.crossB = 0.0f;
        lf.lastFrac = 0.0;
    }
}

void TrePanProcessor::resetModuleState()
{
    lastPlaying = false;
    lastBar = lastBeat = -1;
}

bool TrePanProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    const auto& in  = layouts.getMainInputChannelSet();

    if (out != in)
        return false;

    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

// -----------------------------------------------------------------------------
//  Parameters -> snapshots
// -----------------------------------------------------------------------------
static float getF (juce::AudioProcessorValueTreeState& s, const juce::String& id)
{
    return s.getRawParameterValue (id)->load();
}
static bool getB (juce::AudioProcessorValueTreeState& s, const juce::String& id)
{
    return s.getRawParameterValue (id)->load() > 0.5f;
}
static int getI (juce::AudioProcessorValueTreeState& s, const juce::String& id)
{
    return (int) std::lround (s.getRawParameterValue (id)->load());
}

void TrePanProcessor::applyParameters()
{
    auto& s = apvts;

    snapTrem.on       = getB (s, ids::tOn);
    snapTrem.depth    = getF (s, ids::tDep) * 0.01f;
    snapTrem.rateHz   = getF (s, ids::tRate);
    snapTrem.sync     = getB (s, ids::tSync);
    snapTrem.division = getI (s, ids::tDiv);
    snapTrem.wave     = getI (s, ids::tWave);
    snapTrem.phase    = getF (s, ids::tPh) / 360.0f;
    snapTrem.spread   = getF (s, ids::tSpr) / 360.0f;

    snapPan.on          = getB (s, ids::pOn);
    snapPan.depth       = getF (s, ids::pDep) * 0.01f;
    snapPan.rateHz      = getF (s, ids::pRate);
    snapPan.sync        = getB (s, ids::pSync);
    snapPan.division    = getI (s, ids::pDiv);
    snapPan.wave        = getI (s, ids::pWave);
    snapPan.phase       = getF (s, ids::pPh) / 360.0f;
    snapPan.width       = getF (s, ids::pWid) * 0.01f;
    snapPan.center      = getF (s, ids::pCen) * 0.01f;
    snapPan.panLaw      = getF (s, ids::pLaw) * 0.01f;
    snapPan.stereoWidth = getI (s, ids::pMode) == 1;
    snapPan.doppler     = false;

    snapDop.on       = getB (s, ids::dOn);
    snapDop.depth    = getF (s, ids::dDep) * 0.01f;
    snapDop.rateHz   = getF (s, ids::dRate);
    snapDop.sync     = getB (s, ids::dSync);
    snapDop.division = getI (s, ids::dDiv);
    snapDop.wave     = getI (s, ids::dWave);
    snapDop.phase    = getF (s, ids::dPh) / 360.0f;
    snapDop.center   = getF (s, ids::dPan) * 0.01f;

    gainIn  = juce::Decibels::decibelsToGain (getF (s, ids::inGain));
    gainOut = juce::Decibels::decibelsToGain (getF (s, ids::outGain));
    // One control, two gains: Mix is the processed share, the dry signal is
    // its complement, so the two can never be set to an inconsistent total.
    wet     = juce::jlimit (0.0f, 1.0f, getF (s, ids::mix) * 0.01f);
    dry     = 1.0f - wet;

float edgeMs = getF (s, ids::edge);
    if (std::abs (edgeMs - lastEdgeMs) > 0.01f || edgeCoeff <= 0.0f)
    {
        lastEdgeMs = edgeMs;
        // Cap the smoothing at ~25 % of the LFO period so fast LFOs keep their
        // depth: at 20 Hz the period is 50 ms, so the ceiling is ~12 ms. The
        // control still reads 1-200 ms; only the coefficient is clamped.
        const float periodMs = snapTrem.rateHz > 0.0f ?1000.0f / snapTrem.rateHz : 200.0f;
        const float cappedMs = juce::jmin (edgeMs, periodMs * 0.25f);
        edgeCoeff = 1.0f - (float) std::exp (-1.0 / std::max (1.0, (double) cappedMs * 0.001 * sampleRate));
    }
}

float TrePanProcessor::readWaveform (int wave, double phase, Lfo& l) const noexcept
{
    double p = phase - std::floor (phase);
    switch (wave)
    {
        case tmod::Sine:      return (float) std::sin (juce::MathConstants<double>::twoPi * p);
        case tmod::Triangle:  return (float) (1.0 - 4.0 * std::abs (p - 0.5));
        case tmod::Square:    return p < 0.5 ? 1.0f : -1.0f;
        case tmod::SawUp:     return (float) (2.0 * p - 1.0);
        case tmod::SawDown:   return (float) (1.0 - 2.0 * p);
        case tmod::Random:    return l.rndValue;
        default:              return 0.0f;
    }
}

void TrePanProcessor::seedRandom (Lfo& l) noexcept
{
    uint32_t s = (l.rndSeed * 1103515245u + 12345u) & 0x7FFFFFFFu;
    l.rndSeed = s;
    l.rndValue = (float) (s / 1073741824.0 - 1.0);
}

// -----------------------------------------------------------------------------
//  Pan law.
//  pos in [-1;1] is the stereo position, panLaw in [-1;1].
//  At 0 % the law is equal-power: level is compensated for position,
//  so the sound does not dip while it moves.
//  A negative law attenuates away from the centre (maximum in the
//  centre, i.e. the default loudness). Positive is the opposite: quieter
//  in the centre, rising towards the edges up to that same default
//  loudness (unity), never above it.
// -----------------------------------------------------------------------------
void TrePanProcessor::panGains (float pos, float panLaw,
                                      float& gl, float& gr) noexcept
{
    const double pi = juce::MathConstants<double>::pi;
    const float p = juce::jlimit (-1.0f, 1.0f, pos);

    // Equal-power: centre at 45 deg, edges at 0 and 90 deg.
    const float ang = (p + 1.0f) * (float) (pi * 0.25);
    const float baseL = std::cos (ang);
    const float baseR = std::sin (ang);

    const float dist = std::abs (p);   // 0 at centre, 1 at edge
    float level = 1.0f;                // 1 = default loudness (unity)

    if (panLaw < 0.0f)
    {
        // Quieter towards the edges: 1 at centre, down to -12 dB at edge.
        const float k = -panLaw;                  // 0..1
        level = 1.0f - k * dist * dist;           // smooth V-shaped curve
        level = juce::jlimit (0.25f, 1.0f, level);
    }
    else if (panLaw > 0.0f)
    {
        // Quieter in the centre, louder towards the edges, never above unity.
        const float k = panLaw;                   // 0..1
        const float lift = 1.0f - (1.0f - dist) * (1.0f - dist);
        level = juce::jmax (1.0f - 0.75f * k, 1.0f - k + k * lift);
        level = juce::jlimit (0.25f, 1.0f, level);
    }

    gl = juce::jlimit (0.0f, 1.0f, baseL * level);
    gr = juce::jlimit (0.0f, 1.0f, baseR * level);
}

// -----------------------------------------------------------------------------
//  processBlock
// -----------------------------------------------------------------------------
void TrePanProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int numCh = buffer.getNumChannels();
    if (numCh == 0) return;

    // Snapshots are read every block: only atomic reads cost anything,
    // and GUI, DAW and automation changes apply immediately.
    paramDirty.store (false);
    applyParameters();

    bpm = 120.0f; ppq = 0.0; isPlaying = false;
    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm())         bpm = juce::jlimit (1.0f, 999.0f, (float) *b);
            if (auto q = pos->getPpqPosition()) ppq = (double) *q;
            isPlaying = pos->getIsPlaying();
        }
    }

    auto freqTrem = snapTrem.sync ? (bpm / 60.0 / divisionBeats (snapTrem.division)) : snapTrem.rateHz;
    auto freqPan  = snapPan.sync  ? (bpm / 60.0 / divisionBeats (snapPan.division))  : snapPan.rateHz;
    auto freqDop  = snapDop.sync  ? (bpm / 60.0 / divisionBeats (snapDop.division))  : snapDop.rateHz;

    lfos[tmod::Tremolo].inc = juce::jlimit (0.000001, 50.0, freqTrem) / sampleRate;
    lfos[tmod::AutoPan].inc = juce::jlimit (0.000001, 50.0, freqPan)  / sampleRate;
    lfos[tmod::Doppler].inc = juce::jlimit (0.000001, 50.0, freqDop)  / sampleRate;

    if (getB (apvts, ids::reset) && isPlaying && !lastPlaying)
        for (auto& lf : lfos) lf.forceStart = true;

    const int retrig = getI (apvts, ids::retrig);
    if (retrig > 0 && isPlaying)
    {
        const int bar  = (int) std::floor (ppq / 4.0);
        const int beat = (int) std::floor (ppq);
        const bool hitBar  = (retrig == 1 && lastBar  >= 0 && bar  != lastBar);
        const bool hitBeat = (retrig == 2 && lastBeat >= 0 && beat != lastBeat);
        if (hitBar || hitBeat)
        {
            if (snapTrem.sync) lfos[tmod::Tremolo].forceStart = true;
            if (snapPan.sync)  lfos[tmod::AutoPan].forceStart = true;
            if (snapDop.sync)  lfos[tmod::Doppler].forceStart = true;
        }
        lastBar = bar; lastBeat = beat;
    }
    lastPlaying = isPlaying;

    if (isPlaying)
    {
        auto syncPhase = [&] (int mod, double cycleBeats)
        {
            double want = ppq / cycleBeats;
            want -= std::floor (want);
            double cur = lfos[mod].phase - std::floor (lfos[mod].phase);
            double d = want - cur;
            if (d < 0.0) d += 1.0;
            if (d > 1.0) d -= 1.0;
            lfos[mod].phase += d;
        };
        if (snapTrem.sync) syncPhase (tmod::Tremolo, divisionBeats (snapTrem.division));
        if (snapPan.sync)  syncPhase (tmod::AutoPan,  divisionBeats (snapPan.division));
        if (snapDop.sync)  syncPhase (tmod::Doppler,  divisionBeats (snapDop.division));
    }

    const bool isBypassed = getB (apvts, ids::bypass);
    const bool haveRight = numCh > 1;

    float* dataL = buffer.getWritePointer (0);
    float* dataR = haveRight ? buffer.getWritePointer (1) : dataL;

    if (dopplerChannels != numCh && dopplerBuf.getNumChannels() >= numCh)
    {
        dopplerBuf.clear();
        dopplerChannels = numCh;
    }

    const float smc = smoothCoeff;
    const float edgeC = edgeCoeff;
    float peakL = 0.0f, peakR = 0.0f;

    // Loudness compensation. Tremolo and panning are multipliers below 1,
    // so each enabled module lowers average power. The nominal
    // per-sample factor stays at unity and the deficit is recovered
    // by slow normalisation, so the output level stays the same
    // for any combination of enabled modules.
    float compSmooth = 1.0f;
    const float compCoef = 1.0f - (float) std::exp (-1.0 / (0.15 * sampleRate));
    float lastPanPos = snapPan.center;
    float lastTremGain = 1.0f;

    for (int i = 0; i < numSamples; ++i)
    {
        for (auto& lf : lfos)
        {
            if (lf.forceStart)
            {
                lf.phase = 0.0;
                lf.stepRaw = 0.0f;
                lf.smooth = 0.0f;
                lf.crossA = lf.crossB = 0.0f;
                seedRandom (lf);
                lf.forceStart = false;
            }
        }

        const float inL = dataL[i];
        const float inR = haveRight ? dataR[i] : inL;
        float l = inL * gainIn;
        float r = inR * gainIn;
        float tremGain = 1.0f;
        float panPos = 0.0f;

        if (!isBypassed)
        {
            // ---------------- Doppler: pitch shift and source position
            // Runs first: reads the raw input from the delay ring.
            if (snapDop.on && dopplerSize > 4 && dopplerBuf.getNumChannels() >= 2)
            {
                auto& lf = lfos[tmod::Doppler];
                const double dph = lf.phase + snapDop.phase;

                if (snapDop.wave != lf.lastWave)
                {
                    lf.lastWave = snapDop.wave;
                    lf.lastFrac = 1.0;
                    seedRandom (lf);
                }

                float draw;
                if (snapDop.wave == tmod::Random)
                {
                    const double pf = dph - std::floor (dph);
                    if (pf < lf.lastFrac) seedRandom (lf);
                    lf.lastFrac = pf;
                    draw = lf.rndValue;
                }
                else draw = readWaveform (snapDop.wave, dph, lf);

                lf.stepRaw += edgeC * (draw - lf.stepRaw);
                lf.smooth  += smc  * (lf.stepRaw - lf.smooth);
                const float dv = lf.smooth;

                // The source flies past the listener: the LFO drives the delay.
                // Approaching shortens the path, receding lengthens it — that is the pitch shift.
                const float maxDelay = sampleRate * (float) kDopplerMaxMs * 0.001f;
                const float swing    = maxDelay * 0.45f * snapDop.depth;
                const float delay    = maxDelay * 0.5f + swing * dv;

                float readPos = (float) dopplerWrite - delay;
                while (readPos < 0.0f) readPos += (float) dopplerSize;
                while (readPos >= (float) dopplerSize) readPos -= (float) dopplerSize;

                const int   i0 = (int) readPos;
                const float fr = readPos - (float) i0;
                const int   i1 = (i0 + 1) % dopplerSize;

                auto* bl = dopplerBuf.getWritePointer (0);
                auto* br = dopplerBuf.getWritePointer (1);
                const float dL = bl[i0] + fr * (bl[i1] - bl[i0]);
                const float dR = br[i0] + fr * (br[i1] - br[i0]);

                // Panorama position of the source comes from the Position knob.
                const float dpos = std::clamp (snapDop.center + 0.7f * snapDop.depth * dv, -1.0f, 1.0f);
                const float a = (dpos + 1.0f) * 0.25f * juce::MathConstants<float>::pi;
                l = dL * std::cos (a);
                r = dR * std::sin (a);
            }

            // ---------------- Auto-Pan: panning on top of Doppler
            if (snapPan.on)
            {
                auto& lf = lfos[tmod::AutoPan];
                const double pp = lf.phase + snapPan.phase;

                if (snapPan.wave != lf.lastWave)
                {
                    lf.lastWave = snapPan.wave;
                    lf.lastFrac = 1.0;
                    seedRandom (lf);
                }

                float praw;
                if (snapPan.wave == tmod::Random)
                {
                    const double pf = pp - std::floor (pp);
                    if (pf < lf.lastFrac) seedRandom (lf);
                    lf.lastFrac = pf;
                    praw = lf.rndValue;
                }
                else praw = readWaveform (snapPan.wave, pp, lf);

                lf.stepRaw += edgeC * (praw - lf.stepRaw);
                lf.smooth  += smc  * (lf.stepRaw - lf.smooth);
                const float pv = lf.smooth;

                panPos = std::clamp (snapPan.center + snapPan.depth * snapPan.width * pv, -1.0f, 1.0f);

                float gl = 1.0f, gr = 1.0f;
                if (! snapPan.stereoWidth)
                {
                    panGains (panPos, snapPan.panLaw, gl, gr);
                    l *= gl;
                    r *= gr;
                }
                else
                {
                    const float mid = (l + r) * 0.5f;
                    const float sid = (l - r) * 0.5f;
                    l = mid + sid * snapPan.width;
                    r = mid - sid * snapPan.width;
                    panGains (panPos, snapPan.panLaw, gl, gr);
                    l *= gl;
                    r *= gr;
                }
            }

            // ---------------- Tremolo: level applied last,
            // so all three modules work at the same time.
            if (snapTrem.on)
            {
                auto& lf = lfos[tmod::Tremolo];
                const double ph = lf.phase + snapTrem.phase;

                if (snapTrem.wave != lf.lastWave)
                {
                    lf.lastWave = snapTrem.wave;
                    lf.lastFrac = 1.0;
                    seedRandom (lf);
                }

                float raw;
                if (snapTrem.wave == tmod::Random)
                {
                    const double pf = ph - std::floor (ph);
                    if (pf < lf.lastFrac) seedRandom (lf);
                    lf.lastFrac = pf;
                    raw = lf.rndValue;
                }
                else raw = readWaveform (snapTrem.wave, ph, lf);

                lf.stepRaw += edgeC * (raw - lf.stepRaw);
                lf.smooth  += smc * (lf.stepRaw - lf.smooth);
                const float m = lf.smooth;

                float m2;
                if (snapTrem.spread > 0.0f)
                {
                    const double phr = ph + snapTrem.spread;
                    const float rraw = snapTrem.wave == tmod::Random ? lf.rndValue
                                                                    : readWaveform (snapTrem.wave, phr, lf);
                    lf.crossA += edgeC * (rraw - lf.crossA);
                    lf.crossB += smc * (lf.crossA - lf.crossB);
                    m2 = lf.crossB;
                }
                else m2 = m;

                // At 100 % depth the signal fully mutes, but the modulation is
                // referenced to unity, so the average level does not drop.
                const float gL = 1.0f - snapTrem.depth * (1.0f - m);
                const float gR = 1.0f - snapTrem.depth * (1.0f - m2);
                l *= gL;
                r *= gR;
                tremGain = 0.5f * (gL + gR);
            }
        }

        // The ring is always written, so enabling the module never clicks.
        if (dopplerSize > 4 && dopplerBuf.getNumChannels() >= 2)
        {
            dopplerBuf.getWritePointer (0)[dopplerWrite] = inL;
            dopplerBuf.getWritePointer (1)[dopplerWrite] = inR;
            dopplerWrite = (dopplerWrite + 1) % dopplerSize;
        }

        for (auto& lf : lfos)
        {
            lf.phase += lf.inc;
            if (lf.phase > 1000.0) lf.phase -= 1000.0;
        }

        if (isBypassed)
        {
            dataL[i] = l;
            if (haveRight) dataR[i] = r;
        }
        else
        {
            // Compensation: by how much the enabled modules lowered the level.
            // For Tremolo the average factor over the LFO cycle is used, not
            // the instant value — otherwise compensation would follow it.
            const float tremDef = snapTrem.on ? juce::jmax (0.25f, tremGain) : 1.0f;

            float panDef = 1.0f;
            if (snapPan.on)
            {
                // Panning sends the signal into one channel: total stereo power
                // drops at the edges. Compare against the centre position.
                float cgl = 1.0f, cgr = 1.0f;
                panGains (panPos, snapPan.panLaw, cgl, cgr);
                const float here = cgl * cgl + cgr * cgr;
                float l0 = 1.0f, r0 = 1.0f;
                panGains (0.0f, snapPan.panLaw, l0, r0);
                const float centre = l0 * l0 + r0 * r0;
                panDef = juce::jmax (0.5f, std::sqrt (here / juce::jmax (0.01f, centre)));
            }

            // Doppler keeps power constant, so it needs no compensation.
            const float wantComp = juce::jlimit (1.0f, 2.5f, 1.0f / (tremDef * panDef));
            compSmooth += compCoef * (wantComp - compSmooth);
            // Compensation applies equally to wet and dry,
            // so the Wet/Dry balance does not shift.
            l *= compSmooth;
            r *= compSmooth;

            const float denom = std::max (0.0001f, wet + dry);
            const float outL = (l * wet + inL * gainIn * dry * compSmooth) / denom * gainOut;
            const float outR = (r * wet + inR * gainIn * dry * compSmooth) / denom * gainOut;
            dataL[i] = outL;
            if (haveRight) dataR[i] = outR;
            peakL = std::max (peakL, std::abs (outL));
            peakR = std::max (peakR, std::abs (outR));
        }

        lastPanPos = panPos;
        lastTremGain = tremGain;
    }

    viewPhase[tmod::Tremolo].store ((float) (lfos[tmod::Tremolo].phase - std::floor (lfos[tmod::Tremolo].phase)));
    viewPhase[tmod::AutoPan].store  ((float) (lfos[tmod::AutoPan].phase  - std::floor (lfos[tmod::AutoPan].phase)));
    viewPhase[tmod::Doppler].store  ((float) (lfos[tmod::Doppler].phase  - std::floor (lfos[tmod::Doppler].phase)));
    viewValue[tmod::Tremolo].store (lfos[tmod::Tremolo].smooth);
    viewValue[tmod::AutoPan].store  (lfos[tmod::AutoPan].smooth);
    viewValue[tmod::Doppler].store  (lfos[tmod::Doppler].smooth);

    viewPeakL.store (peakL);
    viewPeakR.store (peakR);
    viewPanPos.store (lastPanPos);
    viewTremGain.store (lastTremGain);
}

// -----------------------------------------------------------------------------
//  State
// -----------------------------------------------------------------------------
void TrePanProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void TrePanProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
    paramDirty.store (true);
}

juce::AudioProcessorEditor* TrePanProcessor::createEditor()
{
    return new TrePanEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new TrePanProcessor();
}
