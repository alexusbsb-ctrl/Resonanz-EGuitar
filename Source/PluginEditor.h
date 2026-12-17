#pragma once

#include "PluginProcessor.h"
// Keep audio-device declarations visible before JUCE audio-utils MIDI helpers.
#include <juce_audio_devices/juce_audio_devices.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <array>
#include <memory>
#include <vector>

class ResonanzLookAndFeel final : public juce::LookAndFeel_V4
{
public:
    ResonanzLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPos, float rotaryStartAngle, float rotaryEndAngle,
                           juce::Slider&) override;
};

class ResonanzEGuitarEditor final : public juce::AudioProcessorEditor
{
public:
    explicit ResonanzEGuitarEditor (ResonanzEGuitarProcessor&);
    ~ResonanzEGuitarEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    struct Knob
    {
        std::unique_ptr<juce::Label> label;
        std::unique_ptr<juce::Slider> slider;
    };

    ResonanzEGuitarProcessor& audioProcessor;
    ResonanzLookAndFeel lookAndFeel;
    std::array<Knob, 8> knobs;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> attachments;
    juce::MidiKeyboardComponent keyboard;
    juce::Label brandLabel, subtitleLabel, ampSectionLabel, toneSectionLabel, keyboardLabel;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ResonanzEGuitarEditor)
};
