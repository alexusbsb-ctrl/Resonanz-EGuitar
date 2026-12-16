#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    constexpr int defaultFretLimit = 24;
}

juce::AudioProcessorValueTreeState::ParameterLayout ResonanzEGuitarProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    const auto add = [&layout] (const char* id, const char* name, float defaultValue)
    {
        layout.add (std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 },
            name,
            juce::NormalisableRange<float> (0.0f, 1.0f, 0.001f),
            defaultValue));
    };

    add ("drive",    "Ganho",       0.35f);
    add ("bass",     "Graves",      0.50f);
    add ("mid",      "Medios",      0.50f);
    add ("treble",   "Agudos",      0.55f);
    add ("presence", "Presenca",    0.40f);
    add ("decay",    "Sustento",    0.60f);
    add ("pickup",   "Captador",    0.24f);
    add ("master",   "Volume",      0.65f);

    return layout;
}

ResonanzEGuitarProcessor::ResonanzEGuitarProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput ("Input", juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "RESONANZ", createParameterLayout())
{
    driveParam = apvts.getRawParameterValue ("drive");
    bassParam = apvts.getRawParameterValue ("bass");
    midParam = apvts.getRawParameterValue ("mid");
    trebleParam = apvts.getRawParameterValue ("treble");
    presenceParam = apvts.getRawParameterValue ("presence");
    decayParam = apvts.getRawParameterValue ("decay");
    pickupParam = apvts.getRawParameterValue ("pickup");
    masterParam = apvts.getRawParameterValue ("master");
}

void ResonanzEGuitarProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;

    strings.prepare (sampleRate);
    amp.prepare (sampleRate);
    safety.prepare (sampleRate);

    monoBuffer.setSize (1, juce::jmax (1, samplesPerBlock), false, true, true);
}

void ResonanzEGuitarProcessor::releaseResources()
{
    strings.reset();
    amp.reset();
    safety.reset();
}

bool ResonanzEGuitarProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto output = layouts.getMainOutputChannelSet();
    const auto input = layouts.getMainInputChannelSet();

    if (output != juce::AudioChannelSet::mono() && output != juce::AudioChannelSet::stereo())
        return false;

    if (input.isDisabled())
        return true;

    return input == juce::AudioChannelSet::mono() || input == juce::AudioChannelSet::stereo();
}

void ResonanzEGuitarProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages)
{
    // Primeira camada de protecao: nenhum denormal sobrevive aqui dentro.
    juce::ScopedNoDenormals noDenormals;

    const auto numSamples = buffer.getNumSamples();
    const auto numChannels = buffer.getNumChannels();

    if (numSamples <= 0)
        return;

    if (monoBuffer.getNumSamples() < numSamples)
        monoBuffer.setSize (1, numSamples, false, true, true);

    const auto drive = driveParam->load();
    const auto bass = bassParam->load();
    const auto mid = midParam->load();
    const auto treble = trebleParam->load();
    const auto presence = presenceParam->load();
    const auto master = masterParam->load();
    const auto decay = decayParam->load();
    const auto pickup = pickupParam->load();

    amp.setParameters (drive, bass, mid, treble, presence, master);

    // 1. eventos vindos do editor (clique nas cordas)
    int start1 = 0, size1 = 0, start2 = 0, size2 = 0;
    pluckFifo.prepareToRead (pluckFifo.getNumReady(), start1, size1, start2, size2);

    for (int i = 0; i < size1; ++i)
    {
        const auto& event = pluckQueue[(size_t) (start1 + i)];
        strings.pluck (event.stringIndex, event.note, event.velocity, decay, pickup);
    }

    for (int i = 0; i < size2; ++i)
    {
        const auto& event = pluckQueue[(size_t) (start2 + i)];
        strings.pluck (event.stringIndex, event.note, event.velocity, decay, pickup);
    }

    pluckFifo.finishedRead (size1 + size2);

    // 2. MIDI: nota vira corda + casa
    for (const auto metadata : midiMessages)
    {
        const auto message = metadata.getMessage();

        if (message.isNoteOn())
        {
            const auto note = message.getNoteNumber();
            const auto stringIndex = juce::jlimit (0, resonanz::StringBank::numStrings - 1, (note - 40) / 5);
            strings.pluck (stringIndex, note, message.getFloatVelocity(), decay, pickup);
        }
    }

    midiMessages.clear();

    // 3. modelo fisico das seis cordas
    auto* mono = monoBuffer.getWritePointer (0);

    for (int i = 0; i < numSamples; ++i)
        mono[i] = strings.renderNextSample();

    // 4. entrada de audio opcional (guitarra plugada na interface)
    if (getTotalNumInputChannels() > 0)
    {
        for (int channel = 0; channel < juce::jmin (2, numChannels); ++channel)
        {
            const auto* input = buffer.getReadPointer (channel);

            for (int i = 0; i < numSamples; ++i)
                mono[i] += input[i] * 0.5f;
        }
    }

    // 5. pre-amp, equalizacao e gabinete
    for (int i = 0; i < numSamples; ++i)
        mono[i] = amp.processSample (mono[i]);

    for (int channel = 0; channel < numChannels; ++channel)
        buffer.copyFrom (channel, 0, mono, numSamples);

    // 6. ULTIMO estagio: limiter/clipper + protecao contra denormais e NaN
    safety.processInPlace (buffer, numSamples);
}

void ResonanzEGuitarProcessor::pluckString (int stringIndex, int fret, float velocity) noexcept
{
    if (! juce::isPositiveAndBelow (stringIndex, resonanz::StringBank::numStrings))
        return;

    PluckEvent event;
    event.stringIndex = stringIndex;
    event.note = resonanz::StringBank::openStringNotes[stringIndex] + juce::jlimit (0, defaultFretLimit, fret);
    event.velocity = juce::jlimit (0.05f, 1.0f, velocity);

    int start1 = 0, size1 = 0, start2 = 0, size2 = 0;
    pluckFifo.prepareToWrite (1, start1, size1, start2, size2);

    if (size1 > 0)
    {
        pluckQueue[(size_t) start1] = event;
        pluckFifo.finishedWrite (1);
    }
}

juce::AudioProcessorEditor* ResonanzEGuitarProcessor::createEditor()
{
    return new ResonanzEGuitarEditor (*this);
}

void ResonanzEGuitarProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    const auto state = apvts.copyState();
    const std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void ResonanzEGuitarProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    const std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));

    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new ResonanzEGuitarProcessor();
}
