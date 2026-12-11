#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

// =============================================================================
//  TrePan — DSP core and parameters.
//  Three independent periodic modulation modules: Tremolo, Auto-Pan and Doppler,
//  each with its own LFO and BPM sync via ppqPosition.
// =============================================================================

namespace tmod
{
enum ModIndex { Tremolo = 0, AutoPan = 1, Doppler = 2, NumModules = 3 };

enum Waveform { Sine = 0, Triangle, Square, SawUp, SawDown, Random };

constexpr int NumDivisions = 19;

// Strictly ordered from the slowest division to the fastest: 8/1 ... 1/128.
// Triplets and dotted values are interleaved by their actual duration.
const juce::StringArray divisionLabels { "8/1", "4/1", "2/1",
                                         "1/1", "1/2", "1/4",
                                         "1/8D", "1/8", "1/16D", "1/8T",
                                         "1/16", "1/32D", "1/16T",
                                         "1/32", "1/64D", "1/32T",
                                         "1/64", "1/64T", "1/128" };

const juce::StringArray tremWaveLabels { "Sine", "Triangle", "Square", "Saw Up", "Saw Down", "Random" };
const juce::StringArray panWaveLabels  { "Sine", "Triangle", "Square", "Saw Up", "Saw Down", "Random" };

// Division length in quarter notes (1/4 = 1).
inline double divisionBeats (int idx) noexcept
{
    // Length in quarter notes, descending: 8/1 = 32, 1/128 = 0.03125.
    static const double beats[] = { 32.0, 16.0, 8.0,
                                    4.0, 2.0, 1.0,
                                    0.75, 0.5, 0.375, 1.0 / 3.0,
                                    0.25, 0.1875, 1.0 / 6.0,
                                    0.125, 0.09375, 1.0 / 12.0,
                                    0.0625, 1.0 / 24.0, 0.03125 };
    return (idx >= 0 && idx < NumDivisions) ? beats[idx] : 1.0;
}
} // namespace tmod
// -----------------------------------------------------------------------------

class TrePanProcessor final : public juce::AudioProcessor,
                                     private juce::AudioProcessorValueTreeState::Listener
{
public:
    TrePanProcessor();
    ~TrePanProcessor() override;

    // --- AudioProcessor -----------------------------------------------------
    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override                      { return true; }

    const juce::String getName() const override          { return JucePlugin_Name; }
    bool acceptsMidi() const override                    { return false; }
    bool producesMidi() const override                   { return false; }
    bool isMidiEffect() const override                   { return false; }
    double getTailLengthSeconds() const override         { return 0.0; }

    int getNumPrograms() override                        { return 1; }
    int getCurrentProgram() override                     { return 0; }
    void setCurrentProgram (int) override                {}
    const juce::String getProgramName (int) override     { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // --- Parameters ----------------------------------------------------------
    // Undo history for parameter edits: the header's undo/redo buttons and
    // APVTS write through it, so a change is one undo step, not per-mille.
    juce::UndoManager undoManager { 200 };
    juce::AudioProcessorValueTreeState apvts;

    // --- GUI values published from the audio thread --------------------------
    std::array<std::atomic<float>, tmod::NumModules> viewPhase {};   // [0,1)
    std::array<std::atomic<float>, tmod::NumModules> viewValue {};   // [-1,1]
    std::atomic<float> viewPeakL { 0.0f }, viewPeakR { 0.0f };
    std::atomic<float> viewPanPos { 0.0f };      // [-1,1] current pan position
    std::atomic<float> viewTremGain { 1.0f };    // [0,1] current tremolo gain

    void resetPhases() noexcept;

    void parameterChanged (const juce::String& parameterID, float newValue) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

private:
    struct Lfo
    {
        double phase = 0.0;
        double inc   = 0.0;
        float  stepRaw  = 0.0f;
        float  smooth   = 0.0f;
        uint32_t rndSeed = 0x1234567u;
        float  rndValue  = 0.0f;
        float  crossA    = 0.0f;
        float  crossB    = 0.0f;
        int    lastWave  = -1;
        double lastFrac  = 0.0;
        bool   forceStart = false;
    };

    void resetModuleState();
    float readWaveform (int wave, double phase, Lfo& l) const noexcept;
    void  seedRandom (Lfo& l) noexcept;
    void  applyParameters();

    // Pan law: gains for position p in [-1;1] with panLaw in [-1;1].
    static void panGains (float pos, float panLaw, float& gl, float& gr) noexcept;

    std::array<Lfo, tmod::NumModules> lfos;

    float  gainIn = 1.0f, gainOut = 1.0f, wet = 1.0f, dry = 1.0f;

    float  bpm = 120.0f;
    double ppq = 0.0;
    bool   isPlaying = false;
    bool   lastPlaying = false;
    int    lastBar = -1, lastBeat = -1;

    double sampleRate = 44100.0;
    float  smoothCoeff = 0.9999f;
    float  edgeCoeff = 0.001f;
    float  lastEdgeMs = 30.0f;

    struct Snapshot
    {
        bool  on = false;
        float depth = 0.0f;
        float rateHz = 1.0f;
        bool  sync = false;
        int   division = 2;
        int   wave = 0;
        float phase = 0.0f;
        float spread = 0.0f;
        float width = 1.0f;
        float center = 0.0f;
        float panLaw = 0.0f;      // -1..1
        bool  stereoWidth = false;
        bool  doppler = false;    // Doppler mode: pitch shift
    } snapTrem, snapPan, snapDop;

    // Delay line read behind the write head with fractional delay.
    // One small buffer per channel: max delay ~35 ms at 192 kHz.
    static constexpr int kDopplerMaxMs = 35;
    juce::AudioBuffer<float> dopplerBuf;
    int  dopplerWrite = 0;
    int  dopplerSize  = 0;
    int  dopplerReadInt = 0;
    float dopplerFracAcc = 0.0f;
    int  dopplerChannels = 0;
    float dopplerSmoothPos = 0.0f;

    std::atomic<bool> paramDirty { true };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TrePanProcessor)
};
