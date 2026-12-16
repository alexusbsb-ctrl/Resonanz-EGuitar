#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include <array>
#include <atomic>

#include "dsp/AmpStage.h"
#include "dsp/SafetyStage.h"
#include "dsp/StringVoice.h"

class ResonanzEGuitarProcessor : public juce::AudioProcessor
{
public:
    ResonanzEGuitarProcessor();
    ~ResonanzEGuitarProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 4.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    // Editor -> thread de audio: toca uma corda numa casa do braco.
    void pluckString (int stringIndex, int fret, float velocity) noexcept;

    const resonanz::SafetyStage& getSafety() const noexcept { return safety; }

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

    struct PluckEvent
    {
        int stringIndex = 0;
        int note = 40;
        float velocity = 0.9f;
    };

    resonanz::StringBank strings;
    resonanz::AmpStage amp;
    resonanz::SafetyStage safety;
    juce::AudioBuffer<float> monoBuffer;

    std::atomic<float>* driveParam = nullptr;
    std::atomic<float>* bassParam = nullptr;
    std::atomic<float>* midParam = nullptr;
    std::atomic<float>* trebleParam = nullptr;
    std::atomic<float>* presenceParam = nullptr;
    std::atomic<float>* decayParam = nullptr;
    std::atomic<float>* pickupParam = nullptr;
    std::atomic<float>* masterParam = nullptr;

    juce::AbstractFifo pluckFifo { 64 };
    std::array<PluckEvent, 64> pluckQueue {};

    double currentSampleRate = 44100.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ResonanzEGuitarProcessor)
};
