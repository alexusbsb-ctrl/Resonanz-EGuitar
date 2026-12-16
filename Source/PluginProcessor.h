#pragma once
#include <JuceHeader.h>
#include <array>
#include <atomic>
#include <vector>

class ResonanzEGuitarAudioProcessor final : public juce::AudioProcessor
{
public:
    ResonanzEGuitarAudioProcessor();
    ~ResonanzEGuitarAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return "Default"; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    juce::AudioProcessorValueTreeState parameters;
    // Thread-safe note trigger used by the on-screen keyboard. MIDI from the host remains supported.
    void triggerNoteFromUI(int midiNote, float velocity) noexcept;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    struct StringVoice
    {
        std::vector<float> delay;
        int writeIndex = 0;
        int delayLength = 2;
        int note = -1;
        float energy = 0.0f;
        float last = 0.0f;
        float lowpass = 0.0f;
        float envelope = 0.0f;
        bool active = false;
        void reset();
        void pluck(int midiNote, float velocity, double sr, float damping, float pickPosition);
        float tick(float damping, float brightness);
    };

    static constexpr int maxVoices = 48;
    std::array<StringVoice, maxVoices> voices;
    double currentSampleRate = 44100.0;
    juce::AudioBuffer<float> scratchBuffer;
    juce::dsp::Reverb reverb;
    juce::dsp::Chorus<float> chorus;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> delayLine { 192000 };
    float delayState = 0.0f;
    float ampLowState = 0.0f;
    float ampHighState = 0.0f;
    float limiterEnvelope = 0.0f;
    juce::Random random;
    std::array<std::atomic<float>, 128> uiNoteVelocity {};

    float getParam(const char* id) const;
    void renderSample(float& left, float& right);
    void allNotesOff();
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ResonanzEGuitarAudioProcessor)
};
