#include "PluginEditor.h"

namespace
{
    const juce::Colour background  { 0xff111316 };
    const juce::Colour panel       { 0xff1b1f23 };
    const juce::Colour panelEdge   { 0xff343a40 };
    const juce::Colour accent      { 0xffe58b35 };
    const juce::Colour mutedText   { 0xff929ba3 };

    const std::array<const char*, 8> parameterIDs {
        "drive", "bass", "mid", "treble", "presence", "decay", "pickup", "master"
    };
    const std::array<const char*, 8> parameterNames {
        "DRIVE", "BASS", "MID", "TREBLE", "PRESENCE", "SUSTAIN", "PICKUP", "MASTER"
    };
}

ResonanzLookAndFeel::ResonanzLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, juce::Colour (0xffe5e8eb));
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colour (0xff121518));
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colour (0xff343a40));
    setColour (juce::Label::textColourId, juce::Colour (0xffdce1e5));
}

void ResonanzLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int width, int height,
                                            float sliderPos, float rotaryStartAngle,
                                            float rotaryEndAngle, juce::Slider&)
{
    const auto diameter = static_cast<float> (juce::jmin (width, height) - 12);
    const auto bounds = juce::Rectangle<float> (static_cast<float> (x), static_cast<float> (y),
                                                static_cast<float> (width), static_cast<float> (height))
                            .withSizeKeepingCentre (diameter, diameter).translated (0.0f, -2.0f);
    const auto radius = diameter * 0.5f;
    const auto centre = bounds.getCentre();
    const auto angle = rotaryStartAngle + sliderPos * (rotaryEndAngle - rotaryStartAngle);

    g.setColour (juce::Colour (0xff0b0d0f));
    g.fillEllipse (bounds.translated (0.0f, 3.0f));
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff454c52), bounds.getX(), bounds.getY(),
                                             juce::Colour (0xff20252a), bounds.getRight(), bounds.getBottom(), false));
    g.fillEllipse (bounds.reduced (2.0f));
    g.setColour (juce::Colour (0xff596168));
    g.drawEllipse (bounds.reduced (2.0f), 1.0f);

    juce::Path track;
    track.addCentredArc (centre.x, centre.y, radius - 6.0f, radius - 6.0f, 0.0f,
                         rotaryStartAngle, rotaryEndAngle, true);
    g.setColour (juce::Colour (0xff111518));
    g.strokePath (track, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path value;
    value.addCentredArc (centre.x, centre.y, radius - 6.0f, radius - 6.0f, 0.0f,
                         rotaryStartAngle, angle, true);
    g.setColour (accent);
    g.strokePath (value, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    juce::Path pointer;
    pointer.addRoundedRectangle (-1.7f, -radius + 10.0f, 3.4f, radius * 0.43f, 1.5f);
    g.setColour (juce::Colour (0xfff4f0e9));
    g.fillPath (pointer, juce::AffineTransform::rotation (angle).translated (centre.x, centre.y));

    g.setColour (juce::Colour (0xff171b1f));
    g.fillEllipse (bounds.reduced (diameter * 0.27f));
    g.setColour (juce::Colour (0xff68727a));
    g.drawEllipse (bounds.reduced (diameter * 0.27f), 1.0f);
}

ResonanzEGuitarEditor::ResonanzEGuitarEditor (ResonanzEGuitarProcessor& p)
    : AudioProcessorEditor (&p), audioProcessor (p), keyboard (p.getKeyboardState(), juce::MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel (&lookAndFeel);
    setSize (1000, 690);
    setResizable (true, true);
    setResizeLimits (820, 610, 1400, 900);

    brandLabel.setText ("RESONANZ", juce::dontSendNotification);
    brandLabel.setFont (juce::Font (juce::FontOptions (27.0f, juce::Font::bold)));
    brandLabel.setColour (juce::Label::textColourId, juce::Colour (0xfff0f2f4));
    addAndMakeVisible (brandLabel);

    subtitleLabel.setText ("E-GUITAR  /  VIRTUAL INSTRUMENT", juce::dontSendNotification);
    subtitleLabel.setFont (juce::Font (juce::FontOptions (11.0f)));
    subtitleLabel.setColour (juce::Label::textColourId, mutedText);
    addAndMakeVisible (subtitleLabel);

    ampSectionLabel.setText ("AMPLIFIER  /  INPUT", juce::dontSendNotification);
    toneSectionLabel.setText ("TONE & OUTPUT", juce::dontSendNotification);
    keyboardLabel.setText ("VIRTUAL MIDI KEYBOARD  ·  CLICK OR PLAY FROM YOUR MIDI CONTROLLER", juce::dontSendNotification);
    for (auto* label : { &ampSectionLabel, &toneSectionLabel, &keyboardLabel })
    {
        label->setFont (juce::Font (juce::FontOptions (11.0f, juce::Font::bold)));
        label->setColour (juce::Label::textColourId, accent);
        addAndMakeVisible (*label);
    }

    for (size_t i = 0; i < knobs.size(); ++i)
    {
        auto& knob = knobs[i];
        knob.label = std::make_unique<juce::Label>();
        knob.label->setText (parameterNames[i], juce::dontSendNotification);
        knob.label->setJustificationType (juce::Justification::centred);
        knob.label->setFont (juce::Font (juce::FontOptions (10.5f, juce::Font::bold)));
        knob.label->setColour (juce::Label::textColourId, juce::Colour (0xffc4cbd1));
        addAndMakeVisible (*knob.label);

        knob.slider = std::make_unique<juce::Slider>();
        knob.slider->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        knob.slider->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 66, 19);
        knob.slider->setNumDecimalPlacesToDisplay (2);
        knob.slider->setColour (juce::Slider::rotarySliderFillColourId, accent);
        knob.slider->setColour (juce::Slider::rotarySliderOutlineColourId, juce::Colour (0xff101316));
        addAndMakeVisible (*knob.slider);
        attachments.push_back (std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (
            audioProcessor.apvts, parameterIDs[i], *knob.slider));
    }

    keyboard.setAvailableRange (40, 88);
    keyboard.setScrollButtonsVisible (false);
    keyboard.setOctaveForMiddleC (4);
    keyboard.setColour (juce::MidiKeyboardComponent::whiteNoteColourId, juce::Colour (0xffe5e4df));
    keyboard.setColour (juce::MidiKeyboardComponent::blackNoteColourId, juce::Colour (0xff171a1d));
    keyboard.setColour (juce::MidiKeyboardComponent::keySeparatorLineColourId, juce::Colour (0xff747b80));
    keyboard.setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, accent.withAlpha (0.35f));
    keyboard.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, accent.withAlpha (0.75f));
    addAndMakeVisible (keyboard);
}

ResonanzEGuitarEditor::~ResonanzEGuitarEditor()
{
    setLookAndFeel (nullptr);
}

void ResonanzEGuitarEditor::paint (juce::Graphics& g)
{
    g.fillAll (background);
    g.setColour (juce::Colour (0xff252b30));
    g.fillRect (0, 83, getWidth(), 1);

    const auto margin = 24;
    const auto top = 112;
    const auto sectionHeight = juce::jmax (245, getHeight() - 330);
    const auto gap = 16;
    const auto sectionWidth = (getWidth() - margin * 2 - gap) / 2;
    auto drawPanel = [&] (int x, int y, int w, int h)
    {
        g.setColour (panel);
        g.fillRoundedRectangle (static_cast<float> (x), static_cast<float> (y), static_cast<float> (w), static_cast<float> (h), 9.0f);
        g.setColour (panelEdge);
        g.drawRoundedRectangle (static_cast<float> (x), static_cast<float> (y), static_cast<float> (w), static_cast<float> (h), 9.0f, 1.0f);
        g.setColour (accent.withAlpha (0.8f));
        g.fillRoundedRectangle (static_cast<float> (x + 14), static_cast<float> (y + 15), 3.0f, 16.0f, 1.5f);
    };
    drawPanel (margin, top, sectionWidth, sectionHeight);
    drawPanel (margin + sectionWidth + gap, top, sectionWidth, sectionHeight);

    const auto keyboardY = getHeight() - 190;
    g.setColour (panel);
    g.fillRoundedRectangle (static_cast<float> (margin), static_cast<float> (keyboardY - 24),
                            static_cast<float> (getWidth() - margin * 2), 184.0f, 9.0f);
    g.setColour (panelEdge);
    g.drawRoundedRectangle (static_cast<float> (margin), static_cast<float> (keyboardY - 24),
                            static_cast<float> (getWidth() - margin * 2), 184.0f, 9.0f, 1.0f);
}

void ResonanzEGuitarEditor::resized()
{
    const auto margin = 24;
    brandLabel.setBounds (margin, 17, 230, 34);
    subtitleLabel.setBounds (margin + 2, 51, 300, 18);

    const auto top = 112;
    const auto gap = 16;
    const auto sectionWidth = (getWidth() - margin * 2 - gap) / 2;
    const auto sectionHeight = juce::jmax (245, getHeight() - 330);
    ampSectionLabel.setBounds (margin + 22, top + 13, sectionWidth - 35, 22);
    toneSectionLabel.setBounds (margin + sectionWidth + gap + 22, top + 13, sectionWidth - 35, 22);

    for (int i = 0; i < 8; ++i)
    {
        const auto section = i / 4;
        const auto local = i % 4;
        const auto sectionX = margin + section * (sectionWidth + gap);
        const auto cellWidth = (sectionWidth - 28) / 4;
        const auto x = sectionX + 14 + local * cellWidth;
        const auto knobY = top + 66;
        const auto knobWidth = juce::jmin (cellWidth - 2, 112);
        const auto centeredX = x + (cellWidth - knobWidth) / 2;
        knobs[static_cast<size_t> (i)].label->setBounds (x, top + 38, cellWidth, 20);
        knobs[static_cast<size_t> (i)].slider->setBounds (centeredX, knobY, knobWidth, juce::jmin (sectionHeight - 78, 170));
    }

    const auto keyboardY = getHeight() - 190;
    keyboardLabel.setBounds (margin + 18, keyboardY - 18, getWidth() - margin * 2 - 36, 18);
    keyboard.setBounds (margin + 16, keyboardY + 8, getWidth() - margin * 2 - 32, 126);
}
