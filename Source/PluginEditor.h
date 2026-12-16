#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class ResonanzVirtualKeyboard final : public juce::Component
{
public:
    explicit ResonanzVirtualKeyboard(ResonanzEGuitarAudioProcessor& p) : processor(p) {}
    void paint(juce::Graphics&) override;
    void mouseDown(const juce::MouseEvent&) override;
    void mouseDrag(const juce::MouseEvent&) override;
    void mouseUp(const juce::MouseEvent&) override;
private:
    ResonanzEGuitarAudioProcessor& processor;
    int activeNote = -1;
    int noteAt(juce::Point<float>) const;
    void playAt(juce::Point<float>);
};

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
    juce::Label title, subtitle, keyboardLabel;
    ResonanzVirtualKeyboard virtualKeyboard;
    using ComboAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    std::unique_ptr<ComboAttachment> ampAttachment, effectAttachment;
    std::unique_ptr<SliderAttachment> outputAttachment, gainAttachment, toneAttachment, dampingAttachment, pickAttachment, mixAttachment, ceilingAttachment;
    void setupSlider(juce::Slider&, const juce::String&);
    void setupLabel(juce::Label&, const juce::String&);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(ResonanzEGuitarAudioProcessorEditor)
};
