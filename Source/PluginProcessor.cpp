#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
constexpr float pi = juce::MathConstants<float>::pi;
inline float finiteOrZero(float x) noexcept { return std::isfinite(x) ? x : 0.0f; }
inline float flushDenormal(float x) noexcept { return std::abs(x) < 1.0e-20f ? 0.0f : x; }
}

void ResonanzEGuitarAudioProcessor::StringVoice::reset()
{
    std::fill(delay.begin(), delay.end(), 0.0f);
    writeIndex = 0; delayLength = 2; note = -1; energy = last = lowpass = envelope = 0.0f; active = false;
}

void ResonanzEGuitarAudioProcessor::StringVoice::pluck(int midiNote, float velocity, double sr, float damping, float pickPosition)
{
    if (delay.empty()) delay.resize(65536, 0.0f);
    note = midiNote;
    const double frequency = juce::MidiMessage::getMidiNoteInHertz(midiNote);
    delayLength = juce::jlimit(2, (int)delay.size() - 2, (int)std::round(sr / frequency));
    writeIndex = 0;
    const float amp = juce::jlimit(0.0f, 1.0f, velocity) * 0.85f;
    const int comb = juce::jlimit(1, delayLength - 1, (int)(delayLength * juce::jlimit(0.02f, 0.48f, pickPosition)));
    for (int i = 0; i < delayLength; ++i)
    {
        const uint32_t hash = (uint32_t)(i * 747796405u + (uint32_t)midiNote * 2891336453u + 277803737u);
        const float noise = (float)((hash >> 8) & 0x00ffffffu) / 8388607.5f - 1.0f;
        const float shape = (i < comb ? (float)i / (float)comb : (float)(delayLength - i) / (float)(delayLength - comb));
        delay[(size_t)i] = noise * amp * (0.35f + 0.65f * shape);
    }
    lowpass = last = 0.0f;
    envelope = 1.0f;
    energy = amp;
    active = true;
}

float ResonanzEGuitarAudioProcessor::StringVoice::tick(float damping, float brightness)
{
    if (!active || delayLength < 2) return 0.0f;
    const int readIndex = (writeIndex + 1) % delayLength;
    float y = delay[(size_t)readIndex];
    // Averaged travelling waves form a damped Karplus-Strong string model.
    const float averaged = 0.5f * (y + last);
    const float cutoff = juce::jlimit(0.02f, 0.995f, 0.18f + brightness * 0.78f);
    lowpass += cutoff * (averaged - lowpass);
    const float decay = juce::jlimit(0.990f, 0.999995f, 0.9992f - damping * 0.0085f);
    const float next = finiteOrZero(lowpass * decay);
    delay[(size_t)writeIndex] = next;
    writeIndex = (writeIndex + 1) % delayLength;
    last = y;
    envelope *= decay;
    if (envelope < 0.000025f || !std::isfinite(next)) { active = false; return 0.0f; }
    return y;
}

juce::AudioProcessorValueTreeState::ParameterLayout ResonanzEGuitarAudioProcessor::createParameterLayout()
{
    using APF = juce::AudioParameterFloat;
    using APC = juce::AudioParameterChoice;
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> p;
    auto addFloat = [&p](const char* id, const char* name, float lo, float hi, float def, float step = 0.0f)
    { p.push_back(std::make_unique<APF>(juce::ParameterID{id, 1}, name, juce::NormalisableRange<float>(lo, hi, step), def)); };
    p.push_back(std::make_unique<APC>(juce::ParameterID{"amp",1}, "Amplifier", juce::StringArray{"US Clean", "British Crunch", "Modern High Gain"}, 0));
    p.push_back(std::make_unique<APC>(juce::ParameterID{"effect",1}, "Effect", juce::StringArray{"None", "Overdrive", "Chorus", "Delay", "Reverb"}, 0));
    addFloat("output", "Output", 0.0f, 1.0f, 0.72f);
    addFloat("gain", "Amp Gain", 0.0f, 1.0f, 0.38f);
    addFloat("tone", "Tone", 0.0f, 1.0f, 0.58f);
    addFloat("damping", "String Damping", 0.0f, 1.0f, 0.32f);
    addFloat("pick", "Pick Position", 0.02f, 0.48f, 0.18f);
    addFloat("effectMix", "Effect Mix", 0.0f, 1.0f, 0.28f);
    addFloat("limiter", "Safety Ceiling", 0.1f, 1.0f, 0.94f);
    return {p.begin(), p.end()};
}

ResonanzEGuitarAudioProcessor::ResonanzEGuitarAudioProcessor()
 : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
   parameters(*this, nullptr, "RESONANZ_STATE", createParameterLayout())
{
    for (auto& v : voices) v.delay.resize(65536, 0.0f);
    for (auto& pending : uiNoteVelocity) pending.store(0.0f, std::memory_order_relaxed);
}

void ResonanzEGuitarAudioProcessor::triggerNoteFromUI(int midiNote, float velocity) noexcept
{
    if (midiNote < 0 || midiNote >= (int)uiNoteVelocity.size()) return;
    uiNoteVelocity[(size_t)midiNote].store(juce::jlimit(0.0f, 1.0f, velocity), std::memory_order_release);
}

float ResonanzEGuitarAudioProcessor::getParam(const char* id) const
{ if (auto* v = parameters.getRawParameterValue(id)) return v->load(); return 0.0f; }

void ResonanzEGuitarAudioProcessor::prepareToPlay(double sr, int samplesPerBlock)
{
    currentSampleRate = juce::jlimit(22050.0, 192000.0, sr);
    for (auto& v : voices) v.reset();
    scratchBuffer.setSize(2, juce::jmax(1, samplesPerBlock), false, true, true);
    reverb.prepare({currentSampleRate, (juce::uint32)samplesPerBlock, 2});
    reverb.reset();
    juce::dsp::Reverb::Parameters rp; rp.roomSize = 0.42f; rp.damping = 0.48f; rp.wetLevel = 0.25f; rp.dryLevel = 0.75f; rp.width = 1.0f; reverb.setParameters(rp);
    chorus.prepare({currentSampleRate, (juce::uint32)samplesPerBlock, 2});
    chorus.setRate(0.22f); chorus.setDepth(0.22f); chorus.setCentreDelay(8.0f); chorus.setFeedback(0.08f); chorus.setMix(0.5f);
    delayLine.prepare({currentSampleRate, (juce::uint32)samplesPerBlock, 1});
    delayLine.setMaximumDelayInSamples((int)(currentSampleRate * 1.8));
    delayLine.reset(); delayState = ampLowState = ampHighState = limiterEnvelope = 0.0f;
}
void ResonanzEGuitarAudioProcessor::releaseResources() { for (auto& v : voices) v.reset(); }
bool ResonanzEGuitarAudioProcessor::isBusesLayoutSupported(const BusesLayout& l) const
{ return l.getMainOutputChannelSet() == juce::AudioChannelSet::mono() || l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
void ResonanzEGuitarAudioProcessor::allNotesOff() { for (auto& v : voices) v.active = false; }

void ResonanzEGuitarAudioProcessor::renderSample(float& left, float& right)
{
    float dry = 0.0f;
    const float damping = getParam("damping"), tone = getParam("tone"), pick = getParam("pick");
    for (auto& v : voices) if (v.active) dry += v.tick(damping, tone);
    dry *= 0.22f;
    const int amp = (int)getParam("amp");
    const float gain = getParam("gain");
    // Lightweight amp stages with model-specific drive and frequency response.
    const float drive = amp == 0 ? 1.0f + gain * 2.0f : (amp == 1 ? 2.0f + gain * 8.0f : 4.0f + gain * 18.0f);
    float x = std::tanh(dry * drive);
    const float lowCoeff = amp == 0 ? 0.12f : (amp == 1 ? 0.075f : 0.045f);
    ampLowState += lowCoeff * (x - ampLowState);
    ampHighState += 0.22f * (x - ampHighState);
    const float low = ampLowState;
    const float high = x - ampHighState;
    x = low * (0.7f + tone * 0.45f) + high * (0.35f + tone * (amp == 2 ? 1.5f : 0.8f));
    if (amp == 2) x = std::tanh(x * 2.2f);
    else if (amp == 1) x = std::tanh(x * 1.35f);
    const int fx = (int)getParam("effect");
    const float mix = getParam("effectMix");
    float wet = x;
    if (fx == 1) wet = std::tanh(x * 5.0f) * 0.82f;
    else if (fx == 2) { wet = x; }
    else if (fx == 3)
    {
        delayLine.setDelay((float)(currentSampleRate * 0.31));
        const float delayed = delayLine.popSample(0);
        delayLine.pushSample(0, finiteOrZero(x + delayed * 0.28f));
        wet = x + delayed * 0.72f;
    }
    else if (fx == 4) wet = x;
    x = fx == 0 ? x : x * (1.0f - mix) + wet * mix;
    left = right = finiteOrZero(x);
    juce::ignoreUnused(pick);
}

void ResonanzEGuitarAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int channels = getTotalNumOutputChannels();
    for (int c = getTotalNumInputChannels(); c < channels; ++c) buffer.clear(c, 0, buffer.getNumSamples());

    for (const auto metadata : midi)
    {
        const auto msg = metadata.getMessage();
        if (msg.isAllNotesOff() || msg.isAllSoundOff()) { allNotesOff(); continue; }
        if (msg.isNoteOn())
        {
            StringVoice* chosen = nullptr;
            for (auto& v : voices) if (!v.active) { chosen = &v; break; }
            if (chosen == nullptr) chosen = &*std::min_element(voices.begin(), voices.end(), [](const auto& a, const auto& b){ return a.envelope < b.envelope; });
            chosen->pluck(msg.getNoteNumber(), msg.getFloatVelocity(), currentSampleRate, getParam("damping"), getParam("pick"));
        }
        else if (msg.isNoteOff())
        {
            // Natural string decay is retained; note-off does not hard-gate a plucked string.
        }
    }

    // Consume mouse-keyboard note requests without taking a lock on the audio thread.
    for (int note = 0; note < (int)uiNoteVelocity.size(); ++note)
    {
        const float velocity = uiNoteVelocity[(size_t)note].exchange(0.0f, std::memory_order_acq_rel);
        if (velocity > 0.0f)
        {
            StringVoice* chosen = nullptr;
            for (auto& v : voices) if (!v.active) { chosen = &v; break; }
            if (chosen == nullptr) chosen = &*std::min_element(voices.begin(), voices.end(), [](const auto& a, const auto& b){ return a.envelope < b.envelope; });
            chosen->pluck(note, velocity, currentSampleRate, getParam("damping"), getParam("pick"));
        }
    }

    const int n = buffer.getNumSamples();
    const float output = getParam("output");
    const float ceiling = juce::jlimit(0.1f, 1.0f, getParam("limiter"));
    const int fx = (int)getParam("effect");
    auto& wetBuffer = scratchBuffer;
    wetBuffer.clear();
    for (int i = 0; i < n; ++i)
    {
        float l = 0.0f, r = 0.0f;
        renderSample(l, r);
        wetBuffer.setSample(0, i, l);
        wetBuffer.setSample(1, i, r);
    }
    if (fx == 2 || fx == 4)
    {
        // ProcessContextReplacing stores a reference to an lvalue AudioBlock.
        // Keep the block alive for the complete DSP call (do not construct it inline).
        auto wetBlock = juce::dsp::AudioBlock<float>(wetBuffer);
        juce::dsp::ProcessContextReplacing<float> context(wetBlock);

        if (fx == 2)
        {
            chorus.setMix(getParam("effectMix"));
            chorus.process(context);
        }
        else
        {
            auto rp = reverb.getParameters();
            rp.wetLevel = 0.65f * getParam("effectMix");
            rp.dryLevel = 1.0f - 0.45f * getParam("effectMix");
            reverb.setParameters(rp);
            reverb.process(context);
        }
    }

    for (int i = 0; i < n; ++i)
    {
        float l = wetBuffer.getSample(0, i) * output;
        float r = wetBuffer.getSample(1, i) * output;
        // Fast peak guard plus smooth saturation: no unbounded output peaks.
        float peak = juce::jmax(std::abs(l), std::abs(r));
        limiterEnvelope = juce::jmax(peak, limiterEnvelope * 0.9992f);
        const float target = limiterEnvelope > ceiling ? ceiling / (limiterEnvelope + 1.0e-12f) : 1.0f;
        l *= target; r *= target;
        l = ceiling * std::tanh(l / ceiling);
        r = ceiling * std::tanh(r / ceiling);
        l = flushDenormal(finiteOrZero(l)); r = flushDenormal(finiteOrZero(r));
        if (channels == 1) buffer.setSample(0, i, 0.5f * (l + r));
        else { buffer.setSample(0, i, l); buffer.setSample(1, i, r); }
    }
}

juce::AudioProcessorEditor* ResonanzEGuitarAudioProcessor::createEditor() { return new ResonanzEGuitarAudioProcessorEditor(*this); }
void ResonanzEGuitarAudioProcessor::getStateInformation(juce::MemoryBlock& dest)
{ auto state = parameters.copyState(); std::unique_ptr<juce::XmlElement> xml(state.createXml()); copyXmlToBinary(*xml, dest); }
void ResonanzEGuitarAudioProcessor::setStateInformation(const void* data, int size)
{ std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, size)); if (xml && xml->hasTagName(parameters.state.getType())) parameters.replaceState(juce::ValueTree::fromXml(*xml)); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ResonanzEGuitarAudioProcessor(); }
