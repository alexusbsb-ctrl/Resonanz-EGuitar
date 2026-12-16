#pragma once

#include <juce_core/juce_core.h>

#include <array>
#include <atomic>
#include <cmath>

namespace resonanz
{
    // Ultimo estagio do grafo. Nada chega a saida sem passar por:
    //   1. guarda de NaN/Inf (valor invalido vira 0 e e contado)
    //   2. flush de denormais (abaixo de 1e-18 vira 0)
    //   3. bloqueio de DC
    //   4. limiter com ataque 2 ms / release 150 ms
    //   5. soft clip tanh + teto rigido em 0.999
    // Deve ser a ultima chamada dentro de processBlock.
    class SafetyStage
    {
    public:
        void prepare (double newSampleRate) noexcept
        {
            sampleRate = std::isfinite (newSampleRate)
                           ? juce::jlimit (8000.0, 384000.0, newSampleRate)
                           : 44100.0;
            attackCoefficient = 1.0f - std::exp (-1.0f / (0.002f * (float) sampleRate));
            releaseCoefficient = 1.0f - std::exp (-1.0f / (0.150f * (float) sampleRate));
            ceiling = juce::Decibels::decibelsToGain (-0.8f);
            reset();
        }

        void reset() noexcept
        {
            envelope.fill (0.0f);
            dcX.fill (0.0f);
            dcY.fill (0.0f);
            blockPeak.store (0.0f);
            gainReductionDb.store (0.0f);
        }

        void processInPlace (juce::AudioBuffer<float>& buffer, int numSamples) noexcept
        {
            const auto numChannels = juce::jmin (2, buffer.getNumChannels());

            int nanCount = 0;
            int denormalCount = 0;
            float peak = 0.0f;
            float minGain = 1.0f;

            for (int channel = 0; channel < numChannels; ++channel)
            {
                auto* data = buffer.getWritePointer (channel);
                auto env = envelope[(size_t) channel];
                auto x1 = dcX[(size_t) channel];
                auto y1 = dcY[(size_t) channel];

                for (int i = 0; i < numSamples; ++i)
                {
                    auto x = data[i];

                    if (! std::isfinite (x)) { ++nanCount; x = 0.0f; }
                    if (std::abs (x) < 1.0e-18f) { ++denormalCount; x = 0.0f; }

                    const auto dcBlocked = x - x1 + 0.9995f * y1;
                    x1 = x;
                    y1 = dcBlocked;
                    x = dcBlocked;

                    const auto magnitude = std::abs (x);
                    peak = juce::jmax (peak, magnitude);

                    env += (magnitude > env ? attackCoefficient : releaseCoefficient) * (magnitude - env);

                    auto gain = 1.0f;

                    if (env > ceiling)
                        gain = ceiling / env;

                    minGain = juce::jmin (minGain, gain);

                    auto output = std::tanh (x * gain);
                    output = juce::jlimit (-0.999f, 0.999f, output);

                    if (! std::isfinite (output)) { ++nanCount; output = 0.0f; }

                    data[i] = output;
                }

                envelope[(size_t) channel] = env;
                dcX[(size_t) channel] = x1;
                dcY[(size_t) channel] = y1;
            }

            blockPeak.store (peak, std::memory_order_relaxed);
            gainReductionDb.store (juce::Decibels::gainToDecibels (minGain, -60.0f), std::memory_order_relaxed);
            nanEvents.fetch_add (nanCount, std::memory_order_relaxed);
            denormalEvents.fetch_add (denormalCount, std::memory_order_relaxed);
        }

        float getBlockPeak() const noexcept { return blockPeak.load (std::memory_order_relaxed); }
        float getGainReductionDb() const noexcept { return gainReductionDb.load (std::memory_order_relaxed); }
        int getNanEvents() const noexcept { return nanEvents.load (std::memory_order_relaxed); }
        int getDenormalEvents() const noexcept { return denormalEvents.load (std::memory_order_relaxed); }

    private:
        std::array<float, 2> envelope { 0.0f, 0.0f };
        std::array<float, 2> dcX { 0.0f, 0.0f };
        std::array<float, 2> dcY { 0.0f, 0.0f };
        std::atomic<float> blockPeak { 0.0f };
        std::atomic<float> gainReductionDb { 0.0f };
        std::atomic<int> nanEvents { 0 };
        std::atomic<int> denormalEvents { 0 };
        double sampleRate = 44100.0;
        float attackCoefficient = 0.01f;
        float releaseCoefficient = 0.0001f;
        float ceiling = 0.9f;
    };
}
