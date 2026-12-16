#pragma once

#include <juce_core/juce_core.h>

#include <cmath>

#include "Biquad.h"

namespace resonanz
{
    // Pre-amp com saturacao assimetrica, equalizacao de tres bandas,
    // presenca e gabinete 4x12 simulado.
    class AmpStage
    {
    public:
        void prepare (double newSampleRate)
        {
            sampleRate = std::isfinite (newSampleRate)
                           ? juce::jlimit (8000.0, 384000.0, newSampleRate)
                           : 44100.0;
            lowCut.setHighPass (85.0f, 0.707f, sampleRate);
            harsh.setPeak (3300.0f, 1.4f, sampleRate, -3.0f);
            cabLow.setHighPass (78.0f, 0.707f, sampleRate);
            cabTop.setLowPass (5400.0f, 0.6f, sampleRate);
            setParameters (0.35f, 0.5f, 0.5f, 0.55f, 0.4f, 0.7f);
            reset();
        }

        void reset() noexcept
        {
            lowCut.reset();
            bass.reset();
            mid.reset();
            treble.reset();
            harsh.reset();
            cabLow.reset();
            cabTop.reset();
            presence.reset();
            dcX = 0.0f;
            dcY = 0.0f;
        }

        void setParameters (float drive, float bassAmount, float midAmount,
                            float trebleAmount, float presenceAmount, float master) noexcept
        {
            preGain = juce::Decibels::decibelsToGain (-6.0f + 36.0f * drive);
            masterGain = juce::Decibels::decibelsToGain (-48.0f + 48.0f * master);
            bass.setLowShelf (110.0f, 0.8f, sampleRate, -12.0f + 24.0f * bassAmount);
            mid.setPeak (720.0f, 0.9f, sampleRate, -12.0f + 24.0f * midAmount);
            treble.setHighShelf (3200.0f, 0.8f, sampleRate, -12.0f + 24.0f * trebleAmount);
            presence.setPeak (2600.0f, 0.9f, sampleRate, -6.0f + 15.0f * presenceAmount);
        }

        float processSample (float input) noexcept
        {
            auto y = input * preGain;
            y = lowCut.processSample (y);

            constexpr float bias = 0.08f;
            y = std::tanh (y + bias) - std::tanh (bias);

            y = bass.processSample (y);
            y = mid.processSample (y);
            y = treble.processSample (y);
            y = harsh.processSample (y);
            y = cabLow.processSample (y);
            y = cabTop.processSample (y);
            y = presence.processSample (y);

            dcY = y - dcX + 0.9995f * dcY;
            dcX = y;

            return dcY * masterGain;
        }

    private:
        Biquad lowCut, bass, mid, treble, harsh, cabLow, cabTop, presence;
        double sampleRate = 44100.0;
        float preGain = 1.0f, masterGain = 0.5f, dcX = 0.0f, dcY = 0.0f;
    };
}
