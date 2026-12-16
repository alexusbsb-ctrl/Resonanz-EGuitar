#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class ResonanzEGuitarAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit ResonanzEGuitarAudioProcessorEditor(ResonanzEGuitarAudioProcessor&);
    ~ResonanzEGuitarAudioProcessorEditor() override = default;
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    ResonanzEGuitarAudioProcessor& processor;
    juce::ComboBox ampBox, effectBox;
    juce::Slider output, gain, tone, damping, pick, effectMix, ceiling;
    juce::Label title, subtitle;
    using ComboAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<ComboAttachment> ampAttachment, effectAttachment;
    std::unique_ptr<SliderAttachment> outputAttachment, gainAttachment, toneAttachment, dampingAttachment, pickAttachment, mixAttachment, ceilingAttachment;
    void setupSlider(juce::Slider&, const juce::String&);
    void setupLabel(juce::Label&, const juce::String&);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ResonanzEGuitarAudioProcessorEditor)
};
