#pragma once

#include <juce_core/juce_core.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

namespace resonanz
{
    // Corda por guia de onda digital: linha de atraso fracionaria + filtro de laco
    // + captador modelado como filtro em pente (posicao do captador).
    class StringVoice
    {
    public:
        void prepare (double newSampleRate, int maxDelaySamples = 4096)
        {
            // Keep all DSP dimensions valid even if a host supplies an unusual rate.
            sampleRate = std::isfinite (newSampleRate)
                           ? juce::jlimit (8000.0, 384000.0, newSampleRate)
                           : 44100.0;
            maxDelaySamples = juce::jmax (16, maxDelaySamples);
            line.assign ((size_t) maxDelaySamples, 0.0f);
            burst.assign ((size_t) maxDelaySamples, 0.0f);
            pickLine.assign (1024, 0.0f);
            reset();
        }

        void reset() noexcept
        {
            std::fill (line.begin(), line.end(), 0.0f);
            std::fill (pickLine.begin(), pickLine.end(), 0.0f);
            lp = 0.0f;
            writeIndex = 0;
            pickWrite = 0;
            silentSamples = 0;
            active = false;
        }

        void pluck (float frequency, float velocity, float decay, float pickPosition) noexcept
        {
            // A few hosts probe/process a plug-in before the normal audio prepare
            // callback. Never perform modulo/index operations on an unprepared line.
            if (line.size() < 8 || burst.size() < line.size() || pickLine.size() < 8)
                return;

            if (! std::isfinite (frequency) || ! std::isfinite (velocity)
                || ! std::isfinite (decay) || ! std::isfinite (pickPosition))
                return;

            const auto maxDelay = (float) line.size() - 4.0f;
            delaySamples = juce::jlimit (4.0f, maxDelay, (float) sampleRate / juce::jmax (20.0f, frequency));
            pickDelay = juce::jlimit (1, 500, (int) std::round (delaySamples * juce::jlimit (0.08f, 0.5f, pickPosition)));
            loopGain = juce::jlimit (0.985f, 0.99985f, 0.995f + 0.0048f * decay);
            damping = juce::jlimit (0.05f, 0.6f, 0.38f - 0.22f * decay);

            reset();

            const auto length = juce::jlimit (2, (int) line.size() - 2, (int) std::round (delaySamples));

            float previous = 0.0f;
            for (int i = 0; i < length; ++i)
            {
                const auto white = random.nextFloat() * 2.0f - 1.0f;
                previous += 0.55f * (white - previous);
                burst[(size_t) i] = previous;
            }

            float peak = 0.0f;
            for (int i = 0; i < length; ++i)
            {
                const auto comb = burst[(size_t) i] - 0.9f * burst[(size_t) ((i + pickDelay) % length)];
                line[(size_t) i] = comb;
                peak = juce::jmax (peak, std::abs (comb));
            }

            const auto normalise = peak > 1.0e-6f ? juce::jlimit (0.0f, 1.0f, velocity) / peak : 0.0f;
            for (int i = 0; i < length; ++i)
                line[(size_t) i] *= normalise;

            // O cabecalho de escrita comeca DEPOIS da excitacao. Se ele voltasse
            // para 0, o primeiro sample do laco sobrescreveria a excitacao e a
            // corda ficaria muda.
            writeIndex = length % (int) line.size();

            active = true;
        }

        float processSample() noexcept
        {
            if (! active || line.size() < 8 || pickLine.size() < 8)
                return 0.0f;

            const auto size = (int) line.size();
            auto readPosition = (float) writeIndex - delaySamples;

            while (readPosition < 0.0f)
                readPosition += (float) size;

            const auto index = (int) readPosition;
            const auto fraction = readPosition - (float) index;
            const auto s0 = line[(size_t) (index % size)];
            const auto s1 = line[(size_t) ((index + 1) % size)];
            const auto raw = s0 + fraction * (s1 - s0);

            lp += damping * (raw - lp);

            line[(size_t) writeIndex] = lp * loopGain;
            writeIndex = (writeIndex + 1) % size;

            pickLine[(size_t) pickWrite] = lp;
            auto pickRead = pickWrite - pickDelay;

            if (pickRead < 0)
                pickRead += (int) pickLine.size();

            const auto picked = lp - 0.85f * pickLine[(size_t) pickRead];
            pickWrite = (pickWrite + 1) % (int) pickLine.size();

            if (std::abs (lp) < 1.0e-6f)
            {
                if (++silentSamples > 20000)
                    active = false;
            }
            else
            {
                silentSamples = 0;
            }

            return picked * 0.35f;
        }

        bool isActive() const noexcept { return active; }

    private:
        std::vector<float> line, burst, pickLine;
        juce::Random random;
        double sampleRate = 44100.0;
        int writeIndex = 0, pickWrite = 0, pickDelay = 10;
        int silentSamples = 0;
        float delaySamples = 100.0f, loopGain = 0.998f, damping = 0.2f, lp = 0.0f;
        bool active = false;
    };

    class StringBank
    {
    public:
        static constexpr int numStrings = 6;
        static constexpr int openStringNotes[numStrings] { 40, 45, 50, 55, 59, 64 };

        void prepare (double sampleRate)
        {
            for (auto& voice : voices)
                voice.prepare (sampleRate);
        }

        void pluck (int stringIndex, int midiNote, float velocity, float decay, float pickPosition) noexcept
        {
            if (! juce::isPositiveAndBelow (stringIndex, numStrings))
                return;

            const auto frequency = 440.0f * std::pow (2.0f, (float) (midiNote - 69) / 12.0f);
            voices[(size_t) stringIndex].pluck (frequency, velocity, decay, pickPosition);
        }

        void pluckFret (int stringIndex, int fret, float velocity, float decay, float pickPosition) noexcept
        {
            if (! juce::isPositiveAndBelow (stringIndex, numStrings))
                return;

            pluck (stringIndex, openStringNotes[stringIndex] + juce::jlimit (0, 24, fret),
                   velocity, decay, pickPosition);
        }

        float renderNextSample() noexcept
        {
            float sum = 0.0f;

            for (auto& voice : voices)
                sum += voice.processSample();

            return sum * 0.55f;
        }

        void reset() noexcept
        {
            for (auto& voice : voices)
                voice.reset();
        }

    private:
        std::array<StringVoice, (size_t) numStrings> voices;
    };
}
