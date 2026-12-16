#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

ResonanzEGuitarAudioProcessor::ResonanzEGuitarAudioProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "Parameters", createParameterLayout()) {}

juce::AudioProcessorValueTreeState::ParameterLayout ResonanzEGuitarAudioProcessor::createParameterLayout() {
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    params.push_back(std::make_unique<juce::AudioParameterFloat>("PICK_POS", "Pick Position", 0.05f, 0.95f, 0.25f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("DAMPING", "Sustain / Damping", 0.0f, 1.0f, 0.75f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("BRIGHTNESS", "String Brightness", 0.0f, 1.0f, 0.65f));
    
    params.push_back(std::make_unique<juce::AudioParameterChoice>("AMP_MODEL", "Amp Model", 
        juce::StringArray{ "Clean Twin", "British Crunch", "Modern Lead" }, 1));
    
    params.push_back(std::make_unique<juce::AudioParameterFloat>("DRIVE", "Amp Drive", 0.0f, 1.0f, 0.4f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("TONE", "Cab Tone", 0.0f, 1.0f, 0.5f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("CHORUS", "Chorus Mix", 0.0f, 1.0f, 0.0f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("DELAY", "Delay Mix", 0.0f, 1.0f, 0.15f));
    params.push_back(std::make_unique<juce::AudioParameterFloat>("MASTER", "Master Out", 0.0f, 1.5f, 0.8f));

    return { params.begin(), params.end() };
}

void ResonanzEGuitarAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock) {
    guitarEngine.prepare(sampleRate);

    juce::dsp::ProcessSpec spec;
    spec.sampleRate = sampleRate;
    spec.maximumBlockSize = static_cast<juce::uint32>(samplesPerBlock);
    spec.numChannels = static_cast<juce::uint32>(getTotalNumOutputChannels());

    effectsRack.prepare(spec);

    // Configuração do Limiter de Segurança
    safetyLimiter.prepare(spec);
    safetyLimiter.setThreshold(-0.5f); // Teto em -0.5 dBFS
    safetyLimiter.setRelease(50.0f);
}

void ResonanzEGuitarAudioProcessor::releaseResources() {}

void ResonanzEGuitarAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midiMessages) {
    // 1. Proteção Hardware contra Denormals (FTZ/DAZ na CPU)
    juce::ScopedNoDenormals noDenormals;

    buffer.clear();

    // Leitura dos parâmetros
    float pickPos = apvts.getRawParameterValue("PICK_POS")->load();
    float damping = apvts.getRawParameterValue("DAMPING")->load();
    float brightness = apvts.getRawParameterValue("BRIGHTNESS")->load();
    int ampModel = static_cast<int>(apvts.getRawParameterValue("AMP_MODEL")->load());
    float drive = apvts.getRawParameterValue("DRIVE")->load();
    float tone = apvts.getRawParameterValue("TONE")->load();
    float chorus = apvts.getRawParameterValue("CHORUS")->load();
    float delay = apvts.getRawParameterValue("DELAY")->load();
    float master = apvts.getRawParameterValue("MASTER")->load();

    // Processamento MIDI e Síntese Física
    guitarEngine.handleMidi(midiMessages, pickPos);

    auto numSamples = buffer.getNumSamples();
    auto* left = buffer.getWritePointer(0);
    auto* right = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : nullptr;

    for (int i = 0; i < numSamples; ++i) {
        float synthSample = guitarEngine.processSample(damping, brightness);
        left[i] = synthSample;
        if (right != nullptr) right[i] = synthSample;
    }

    // Processamento de Amplificador e Efeitos
    effectsRack.process(buffer, ampModel, drive, tone, chorus, delay);

    // Ganho Master
    buffer.applyGain(master);

    // 2. Limiter de Segurança
    juce::dsp::AudioBlock<float> block(buffer);
    juce::dsp::ProcessContextReplacing<float> context(block);
    safetyLimiter.process(context);

    // 3. Sanitização Final: Clipper + Proteção contra NaN / Inf / Denormals residuais
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch) {
        auto* channelData = buffer.getWritePointer(ch);
        for (int i = 0; i < numSamples; ++i) {
            float sample = channelData[i];

            // Bloqueia NaN ou Infinito
            if (!std::isfinite(sample)) {
                sample = 0.0f;
            }
            // Zera denormals residuais
            else if (std::abs(sample) < 1e-15f) {
                sample = 0.0f;
            }

            // Hard/Soft Clipper de emergência em 0.0 dBFS (-1.0 a +1.0)
            sample = juce::jlimit(-0.99f, 0.99f, sample);
            channelData[i] = sample;
        }
    }
}

void ResonanzEGuitarAudioProcessor::getStateInformation(juce::MemoryBlock& destData) {
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void ResonanzEGuitarAudioProcessor::setStateInformation(const void* data, int sizeInBytes) {
    std::unique_ptr<juce::XmlElement> xmlState(getXmlFromBinary(data, sizeInBytes));
    if (xmlState != nullptr && xmlState->hasTagName(apvts.state.getType())) {
        apvts.replaceState(juce::ValueTree::fromXml(*xmlState));
    }
}

juce::AudioProcessorEditor* ResonanzEGuitarAudioProcessor::createEditor() {
    return new ResonanzEGuitarAudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
    return new ResonanzEGuitarAudioProcessor();
}
