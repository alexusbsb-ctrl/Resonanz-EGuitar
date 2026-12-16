#pragma once

#include <juce_audio_processors/juce_audio_processors.h>

#include <array>
#include <memory>
#include <vector>

#include "PluginProcessor.h"

class ResonanzEGuitarEditor : public juce::AudioProcessorEditor,
                              private juce::Timer
{
public:
    explicit ResonanzEGuitarEditor (ResonanzEGuitarProcessor&);
    ~ResonanzEGuitarEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;

    struct KnobSpec
    {
        const char* parameterId;
        const char* text;
    };

    ResonanzEGuitarProcessor& processor;

    std::array<KnobSpec, 8> knobSpecs;
    std::array<std::unique_ptr<juce::Slider>, 8> knobs;
    std::array<std::unique_ptr<juce::Label>, 8> knobLabels;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> attachments;

    std::array<std::unique_ptr<juce::TextButton>, 6> stringButtons;
    juce::TextButton strumButton { "Palhetada" };
    juce::Slider fretSlider;
    juce::Label fretLabel;
    juce::Label statusLabel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ResonanzEGuitarEditor)
};
