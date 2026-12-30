#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>

struct ParamInfo { const char* id; float lo, hi, def; };
enum { IN, NGAIN, TRIM, HIGH, MID, LOW, PEAK, CGAIN, SPEED, WOW, SAT, OUT, NON, CON, TON, PMIX, NUM };
inline const ParamInfo info[NUM] {
    { "input", -24, 24, 0 }, { "preGain", -20, 70, 0 }, { "trim", -18, 18, 0 }, { "high", -12, 12, 0 },
    { "mid", -12, 12, 0 }, { "low", -12, 12, 0 }, { "peak", 0, 10, 3 }, { "compGain", 0, 10, 1 },
    { "speed", 0, 1, 0 }, { "wow", 0, 1, 0.15f }, { "tapeSat", 0, 1, 0.3f }, { "output", -24, 24, 0 },
    { "preOn", 0, 1, 1 }, { "compOn", 0, 1, 1 }, { "tapeOn", 0, 1, 1 },
    { "preMix", 0, 1, 1 } };

class IronProcessor : public juce::AudioProcessor
{
public:
    IronProcessor();
    void prepareToPlay (double, int) override;
    void releaseResources() override {}
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    bool isBusesLayoutSupported (const BusesLayout& l) const override
    { return l.getMainInputChannels() == 2 && l.getMainOutputChannels() == 2; }
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Iron Tape"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0.01; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    juce::AudioProcessorValueTreeState state;
    std::atomic<float> inPeak[2] {}, outPeak[2] {}, reduction { 0 }, rms { 0 };
private:
    void updateFilters();
    juce::dsp::Oversampling<float> os { 2, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, true };
    juce::SmoothedValue<float> smooth[NUM];
    float value[NUM] {}, fast = 0, memory = 0;
    juce::IIRFilter filters[2][5];
    std::array<std::array<float, 16384>, 2> delay {};
    int writePos = 0, maxBlock = 512;
    double rate = 176400, wowPhase = 0, flutterPhase = 0;
};
