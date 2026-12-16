#pragma once
#include <JuceHeader.h>

class EffectsRack {
public:
    void prepare(const juce::dsp::ProcessSpec& spec) {
        fs = spec.sampleRate;
        
        // Simulação de Gabinete (Passa-banda ressonante)
        cabLowPass.prepare(spec);
        cabHighPass.prepare(spec);
        *cabLowPass.state = *juce::dsp::IIR::Coefficients<float>::makeLowPass(fs, 4200.0f, 1.2f);
        *cabHighPass.state = *juce::dsp::IIR::Coefficients<float>::makeHighPass(fs, 85.0f, 0.9f);

        // Chorus
        chorus.prepare(spec);
        chorus.setRate(1.2f);
        chorus.setDepth(0.25f);
        chorus.setCentreDelay(7.0f);
        chorus.setFeedback(0.1f);

        // Delay
        delayLine.prepare(spec);
        delayLine.setMaximumDelayInSamples(static_cast<int>(fs * 2.0));
    }

    void process(juce::AudioBuffer<float>& buffer, int ampModel, float drive, float tone, 
                 float chorusMix, float delayMix) {
        auto numSamples = buffer.getNumSamples();
        auto* left = buffer.getWritePointer(0);
        auto* right = buffer.getNumChannels() > 1 ? buffer.getWritePointer(1) : left;

        // 1. Estágio de Pré-Amp / Distorção
        float preGain = 1.0f;
        if (ampModel == 0) preGain = 1.0f + drive * 2.0f;       // Clean
        else if (ampModel == 1) preGain = 2.0f + drive * 12.0f; // Crunch
        else if (ampModel == 2) preGain = 5.0f + drive * 35.0f; // Lead High-Gain

        for (int i = 0; i < numSamples; ++i) {
            float in = left[i] * preGain;
            // Saturação assimétrica estilo válvula
            float shaped = (in >= 0.0f) ? std::tanh(in) : std::tanh(in * 0.85f);
            left[i] = shaped;
            if (right != left) right[i] = shaped;
        }

        // 2. Simulação de Gabinete (Cab Sim)
        float cutoff = 2500.0f + tone * 3500.0f;
        *cabLowPass.state = *juce::dsp::IIR::Coefficients<float>::makeLowPass(fs, cutoff, 1.1f);
        
        juce::dsp::AudioBlock<float> block(buffer);
        juce::dsp::ProcessContextReplacing<float> context(block);
        cabHighPass.process(context);
        cabLowPass.process(context);

        // 3. Chorus Estéreo
        if (chorusMix > 0.01f) {
            chorus.setMix(chorusMix);
            chorus.process(context);
        }

        // 4. Delay Estéreo
        int delaySamples = static_cast<int>(fs * 0.35); // 350ms
        for (int i = 0; i < numSamples; ++i) {
            float dryL = left[i];
            float dryR = right[i];

            float delayedL = delayLine.popSample(0, delaySamples);
            float delayedR = delayLine.popSample(1, delaySamples);

            delayLine.pushSample(0, dryL + delayedR * 0.45f);
            delayLine.pushSample(1, dryR + delayedL * 0.45f);

            left[i] = dryL + delayedL * delayMix;
            if (right != left) right[i] = dryR + delayedR * delayMix;
        }
    }

private:
    double fs = 44100.0;
    juce::dsp::ProcessorDuplicator<juce::dsp::IIR::Filter<float>, juce::dsp::IIR::Coefficients<float>> cabLowPass, cabHighPass;
    juce::dsp::Chorus<float> chorus;
    juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear> delayLine { 96000 };
};
