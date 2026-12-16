#include "PluginEditor.h"

ResonanzEGuitarAudioProcessorEditor::ResonanzEGuitarAudioProcessorEditor(ResonanzEGuitarAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p) {
    
    setupKnob(pickSlider);
    setupKnob(dampSlider);
    setupKnob(brightSlider);
    setupKnob(driveSlider);
    setupKnob(toneSlider);
    setupKnob(chorusSlider);
    setupKnob(delaySlider);
    setupKnob(masterSlider);

    ampSelector.addItemList({ "Clean Twin", "British Crunch", "Modern Lead" }, 1);
    addAndMakeVisible(ampSelector);

    pickAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "PICK_POS", pickSlider);
    dampAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "DAMPING", dampSlider);
    brightAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "BRIGHTNESS", brightSlider);
    ampAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(audioProcessor.apvts, "AMP_MODEL", ampSelector);
    driveAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "DRIVE", driveSlider);
    toneAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "TONE", toneSlider);
    chorusAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "CHORUS", chorusSlider);
    delayAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "DELAY", delaySlider);
    masterAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.apvts, "MASTER", masterSlider);

    setSize(720, 340);
}

void ResonanzEGuitarAudioProcessorEditor::setupKnob(juce::Slider& slider, const juce::String& suffix) {
    slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 60, 18);
    slider.setTextValueSuffix(suffix);
    slider.setColour(juce::Slider::rotarySliderFillColourId, juce::Colours::orange);
    slider.setColour(juce::Slider::thumbColourId, juce::Colours::white);
    addAndMakeVisible(slider);
}

void ResonanzEGuitarAudioProcessorEditor::paint(juce::Graphics& g) {
    g.fillAll(juce::Colour(0xff18191c));

    // Cabeçalho
    g.setColour(juce::Colour(0xff23252a));
    g.fillRect(0, 0, getWidth(), 45);
    g.setColour(juce::Colours::orange);
    g.setFont(juce::Font(22.0f, juce::Font::bold));
    g.drawText("RESONANZ E-GUITAR", 20, 0, 300, 45, juce::Justification::centredLeft);

    g.setColour(juce::Colours::lightgrey);
    g.setFont(13.0f);
    g.drawText("Physical Modeling Synthesizer", getWidth() - 220, 0, 200, 45, juce::Justification::centredRight);

    // Rótulos das Seções
    g.setColour(juce::Colours::orange.withAlpha(0.8f));
    g.drawText("GUITAR BODY", 20, 55, 220, 20, juce::Justification::centred);
    g.drawText("AMPLIFIER & CAB", 260, 55, 240, 20, juce::Justification::centred);
    g.drawText("FX & OUTPUT", 520, 55, 180, 20, juce::Justification::centred);

    // Rótulos dos Knobs
    g.setColour(juce::Colours::white);
    g.setFont(12.0f);
    auto drawLabel = [&](juce::Slider& s, const juce::String& text) {
        g.drawText(text, s.getX(), s.getBottom() + 2, s.getWidth(), 16, juce::Justification::centred);
    };

    drawLabel(pickSlider, "Pick Pos");
    drawLabel(dampSlider, "Sustain");
    drawLabel(brightSlider, "Bright");
    drawLabel(driveSlider, "Drive");
    drawLabel(toneSlider, "Tone");
    drawLabel(chorusSlider, "Chorus");
    drawLabel(delaySlider, "Delay");
    drawLabel(masterSlider, "Master");
}

void ResonanzEGuitarAudioProcessorEditor::resized() {
    int knobSize = 75;
    int row1Y = 85;
    int row2Y = 195;

    // Guitarra
    pickSlider.setBounds(25, row1Y, knobSize, knobSize);
    dampSlider.setBounds(115, row1Y, knobSize, knobSize);
    brightSlider.setBounds(70, row2Y, knobSize, knobSize);

    // Amp
    ampSelector.setBounds(275, row1Y + 20, 210, 30);
    driveSlider.setBounds(285, row2Y, knobSize, knobSize);
    toneSlider.setBounds(395, row2Y, knobSize, knobSize);

    // FX & Master
    chorusSlider.setBounds(520, row1Y, knobSize, knobSize);
    delaySlider.setBounds(610, row1Y, knobSize, knobSize);
    masterSlider.setBounds(565, row2Y, knobSize, knobSize);
}
