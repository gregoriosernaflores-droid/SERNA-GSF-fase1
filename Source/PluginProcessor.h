#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include "Dsp.h"

class GsfProcessor : public juce::AudioProcessor {
public:
    GsfProcessor();
    void prepareToPlay(double sampleRate, int) override { chain.prepare(sampleRate); }
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout&) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "GSF"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 6.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    void applyPreset(int index);
    bool savePreset(const juce::File&);
    bool loadPreset(const juce::File&);

    juce::AudioProcessorValueTreeState apvts;
    std::atomic<float> inPeak { 0 }, outPeak { 0 };
    std::atomic<bool> clipped { false };

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    std::array<std::atomic<float>*, NumParams> raw {};
    Chain chain;
    juce::AudioBuffer<float> spare;
};
