#include "PluginEditor.h"

ResonanzEGuitarAudioProcessorEditor::ResonanzEGuitarAudioProcessorEditor(ResonanzEGuitarAudioProcessor& p)
 : AudioProcessorEditor(&p), processor(p)
{
    setSize(760, 480);
    title.setText("RESONANZ", juce::dontSendNotification);
    title.setFont(juce::Font(juce::FontOptions(32.0f, juce::Font::bold)));
    title.setColour(juce::Label::textColourId, juce::Colour(0xffe9edf2));
    addAndMakeVisible(title);
    subtitle.setText("E-GUITAR  /  PHYSICAL STRING MODELLING", juce::dontSendNotification);
    subtitle.setFont(juce::Font(juce::FontOptions(12.0f)));
    subtitle.setColour(juce::Label::textColourId, juce::Colour(0xff91a0ad));
    addAndMakeVisible(subtitle);

    ampBox.addItemList({"US Clean", "British Crunch", "Modern High Gain"}, 1);
    effectBox.addItemList({"None", "Overdrive", "Chorus", "Delay", "Reverb"}, 1);
    addAndMakeVisible(ampBox); addAndMakeVisible(effectBox);
    ampAttachment = std::make_unique<ComboAttachment>(processor.parameters, "amp", ampBox);
    effectAttachment = std::make_unique<ComboAttachment>(processor.parameters, "effect", effectBox);

    setupSlider(output, "OUTPUT"); setupSlider(gain, "AMP GAIN"); setupSlider(tone, "TONE");
    setupSlider(damping, "STRING DAMPING"); setupSlider(pick, "PICK POSITION");
    setupSlider(effectMix, "EFFECT MIX"); setupSlider(ceiling, "SAFETY CEILING");
    outputAttachment = std::make_unique<SliderAttachment>(processor.parameters, "output", output);
    gainAttachment = std::make_unique<SliderAttachment>(processor.parameters, "gain", gain);
    toneAttachment = std::make_unique<SliderAttachment>(processor.parameters, "tone", tone);
    dampingAttachment = std::make_unique<SliderAttachment>(processor.parameters, "damping", damping);
    pickAttachment = std::make_unique<SliderAttachment>(processor.parameters, "pick", pick);
    mixAttachment = std::make_unique<SliderAttachment>(processor.parameters, "effectMix", effectMix);
    ceilingAttachment = std::make_unique<SliderAttachment>(processor.parameters, "limiter", ceiling);
}

void ResonanzEGuitarAudioProcessorEditor::setupSlider(juce::Slider& s, const juce::String& name)
{
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 72, 20);
    s.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xffd18b48));
    s.setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff35414d));
    s.setColour(juce::Slider::thumbColourId, juce::Colour(0xfff0c28a));
    s.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xffdce3e9));
    s.setColour(juce::Slider::textBoxOutlineColourId, juce::Colour(0xff35414d));
    addAndMakeVisible(s);
    s.getProperties().set("caption", name);
    s.setName(name);
}

void ResonanzEGuitarAudioProcessorEditor::setupLabel(juce::Label& l, const juce::String& t)
{ l.setText(t, juce::dontSendNotification); addAndMakeVisible(l); }

void ResonanzEGuitarAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff11171d));
    g.setColour(juce::Colour(0xff202b35)); g.fillRoundedRectangle(22.0f, 104.0f, 716.0f, 342.0f, 12.0f);
    g.setColour(juce::Colour(0xffd18b48)); g.fillRoundedRectangle(22.0f, 104.0f, 4.0f, 342.0f, 2.0f);
    g.setColour(juce::Colour(0xff758391));
    g.setFont(juce::Font(juce::FontOptions(11.0f, juce::Font::bold)));
    g.drawText("AMPLIFIER", 42, 119, 120, 18, juce::Justification::left);
    g.drawText("EFFECTS", 390, 119, 120, 18, juce::Justification::left);
    g.drawText("INSTRUMENT & OUTPUT", 42, 268, 220, 18, juce::Justification::left);
    const char* captions[] = {"AMP GAIN", "TONE", "STRING DAMPING", "PICK POSITION", "EFFECT MIX", "OUTPUT", "SAFETY CEILING"};
    const int xs[] = {42, 140, 238, 336, 434, 532, 630};
    for (int i = 0; i < 7; ++i) g.drawText(captions[i], xs[i] - 4, 289, 102, 16, juce::Justification::centred);
}

void ResonanzEGuitarAudioProcessorEditor::resized()
{
    title.setBounds(28, 18, 320, 42); subtitle.setBounds(31, 61, 400, 22);
    ampBox.setBounds(42, 143, 300, 34); effectBox.setBounds(390, 143, 300, 34);
    const int y1 = 305, w = 94, h = 122;
    juce::Component* controls[] = {&gain, &tone, &damping, &pick, &effectMix, &output, &ceiling};
    const int xs[] = {42, 140, 238, 336, 434, 532, 630};
    for (int i = 0; i < 7; ++i) controls[i]->setBounds(xs[i], y1, w, h);
    // Compact captions are drawn here to avoid separately allocated child labels.
    repaint();
}
