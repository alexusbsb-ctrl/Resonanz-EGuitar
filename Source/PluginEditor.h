#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class ResonanzEGuitarAudioProcessorEditor : public juce::AudioProcessorEditor {
public:
    ResonanzEGuitarAudioProcessorEditor(ResonanzEGuitarAudioProcessor&);
    ~ResonanzEGuitarAudioProcessorEditor() override = default;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    ResonanzEGuitarAudioProcessor& audioProcessor;

    juce::Slider pickSlider, dampSlider, brightSlider;
    juce::Slider driveSlider, toneSlider, chorusSlider, delaySlider, masterSlider;
    juce::ComboBox ampSelector;

    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> pickAtt, dampAtt, brightAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> driveAtt, toneAtt, chorusAtt, delayAtt, masterAtt;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> ampAtt;

    void setupKnob(juce::Slider& slider, const juce::String& suffix = "");

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ResonanzEGuitarAudioProcessorEditor)
};
