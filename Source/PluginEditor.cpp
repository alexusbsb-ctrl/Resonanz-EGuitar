#include "PluginEditor.h"

namespace
{
    const juce::Colour panelColour { 0xff17181b };
    const juce::Colour edgeColour { 0xff2a2b30 };
    const juce::Colour accentColour { 0xfff0a03c };
    const juce::Colour dimTextColour { 0xff9a9a9f };
}

ResonanzEGuitarEditor::ResonanzEGuitarEditor (ResonanzEGuitarProcessor& p)
    : AudioProcessorEditor (&p), processor (p)
{
    // setSize dispara resized() imediatamente. Ele so pode ser chamado no fim
    // do construtor: aqui os knobs e os botoes das cordas ainda sao ponteiros
    // nulos, e o resized() derrubava a DAW ao abrir a janela do plugin.
    setResizable (false, false);

    knobSpecs = {{ { "drive", "GANHO" }, { "bass", "GRAVES" }, { "mid", "MEDIOS" }, { "treble", "AGUDOS" },
                   { "presence", "PRESENCA" }, { "decay", "SUSTENTO" }, { "pickup", "CAPTADOR" },
                   { "master", "VOLUME" } }};

    for (size_t i = 0; i < knobs.size(); ++i)
    {
        auto knob = std::make_unique<juce::Slider> (juce::Slider::RotaryHorizontalVerticalDrag,
                                                    juce::Slider::NoTextBox);
        knob->setColour (juce::Slider::rotarySliderFillColourId, accentColour);
        knob->setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0xff26272b));
        addAndMakeVisible (*knob);
        knobs[i] = std::move (knob);

        auto label = std::make_unique<juce::Label> (juce::String(), knobSpecs[i].text);
        label->setJustificationType (juce::Justification::centred);
        label->setColour (juce::Label::textColourId, dimTextColour);
        label->setFont (11.0f);
        addAndMakeVisible (*label);
        knobLabels[i] = std::move (label);

        attachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
            processor.apvts, knobSpecs[i].parameterId, *knobs[i]));
    }

    static const char* stringNames[6] { "E", "A", "D", "G", "B", "e" };

    for (int i = 0; i < 6; ++i)
    {
        auto button = std::make_unique<juce::TextButton> (stringNames[i]);
        button->onClick = [this, i]
        {
            processor.pluckString (i, (int) fretSlider.getValue(), 0.9f);
        };
        addAndMakeVisible (*button);
        stringButtons[(size_t) i] = std::move (button);
    }

    strumButton.onClick = [this]
    {
        const auto fret = (int) fretSlider.getValue();

        for (int i = 0; i < 6; ++i)
            processor.pluckString (i, fret, 0.9f - 0.05f * (float) i);
    };
    addAndMakeVisible (strumButton);

    fretSlider.setSliderStyle (juce::Slider::LinearHorizontal);
    fretSlider.setTextBoxStyle (juce::Slider::TextBoxRight, false, 48, 20);
    fretSlider.setRange (0.0, 24.0, 1.0);
    fretSlider.setValue (0.0);
    addAndMakeVisible (fretSlider);

    fretLabel.setText ("CASA", juce::dontSendNotification);
    fretLabel.setColour (juce::Label::textColourId, dimTextColour);
    fretLabel.setFont (11.0f);
    addAndMakeVisible (fretLabel);

    statusLabel.setJustificationType (juce::Justification::centredRight);
    statusLabel.setColour (juce::Label::textColourId, dimTextColour);
    statusLabel.setFont (11.0f);
    addAndMakeVisible (statusLabel);

    startTimerHz (20);

    // Agora que todos os controles existem, o resized() pode rodar em seguranca.
    setSize (860, 520);
}

ResonanzEGuitarEditor::~ResonanzEGuitarEditor() = default;

void ResonanzEGuitarEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff0b0c0e));

    auto bounds = getLocalBounds().toFloat().reduced (12.0f);
    g.setColour (panelColour);
    g.fillRoundedRectangle (bounds, 14.0f);
    g.setColour (edgeColour);
    g.drawRoundedRectangle (bounds, 14.0f, 1.0f);

    auto header = bounds.reduced (20.0f, 14.0f).withHeight (24.0f);
    g.setColour (accentColour);
    g.setFont (juce::Font (juce::FontOptions (19.0f, juce::Font::bold)));
    g.drawText ("RESONANZ e-Guitar", header, juce::Justification::centredLeft);

    g.setColour (juce::Colour (0xff6a6b70));
    g.setFont (juce::Font (juce::FontOptions (10.0f)));
    g.drawText ("MODELAGEM FISICA - SAIDA BLINDADA",
                header.translated (0.0f, 20.0f),
                juce::Justification::centredLeft);

    g.setColour (edgeColour);
    g.drawHorizontalLine ((int) header.getBottom() + 12, bounds.getX() + 20.0f, bounds.getRight() - 20.0f);
}

void ResonanzEGuitarEditor::resized()
{
    auto area = getLocalBounds().reduced (26);
    area.removeFromTop (44);

    auto knobArea = area.removeFromTop (120);
    const auto knobWidth = knobArea.getWidth() / (int) knobs.size();

    for (size_t i = 0; i < knobs.size(); ++i)
    {
        auto cell = knobArea.removeFromLeft (knobWidth);
        knobs[i]->setBounds (cell.removeFromTop (92).reduced (12, 2));
        knobLabels[i]->setBounds (cell);
    }

    area.removeFromTop (14);

    auto stringsArea = area.removeFromTop (40);
    const auto buttonWidth = juce::jmax (46, stringsArea.getWidth() / 9);

    for (auto& button : stringButtons)
        button->setBounds (stringsArea.removeFromLeft (buttonWidth).reduced (3));

    strumButton.setBounds (stringsArea.removeFromLeft (buttonWidth * 2).reduced (3));

    area.removeFromTop (16);

    auto fretArea = area.removeFromTop (26);
    fretLabel.setBounds (fretArea.removeFromLeft (56));
    fretSlider.setBounds (fretArea);

    statusLabel.setBounds (area.removeFromTop (26));
}

void ResonanzEGuitarEditor::timerCallback()
{
    const auto& safety = processor.getSafety();

    const auto peakDb = juce::Decibels::gainToDecibels (safety.getBlockPeak(), -60.0f);
    const auto reduction = safety.getGainReductionDb();
    const auto guards = safety.getNanEvents() + safety.getDenormalEvents();

    statusLabel.setText (juce::String ("pico ") + juce::String (peakDb, 1) + " dB   limiter "
                             + juce::String (reduction, 1) + " dB   guardas " + juce::String (guards),
                         juce::dontSendNotification);
}
