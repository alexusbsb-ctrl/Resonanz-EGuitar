#pragma once
#include <JuceHeader.h>
#include "GuitarEngine.h"
#include "EffectsRack.h"

class ResonanzEGuitarAudioProcessor : public juce::AudioProcessor {
public:
    ResonanzEGuitarAudioProcessor();
    ~ResonanzEGuitarAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;

private:
    juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    
    GuitarEngine guitarEngine;
    EffectsRack effectsRack;
    juce::dsp::Limiter<float> safetyLimiter;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ResonanzEGuitarAudioProcessor)
};
