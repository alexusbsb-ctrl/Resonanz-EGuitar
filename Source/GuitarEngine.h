#pragma once
#include <JuceHeader.h>
#include <vector>
#include <cmath>

class GuitarVoice {
public:
    void prepare(double sampleRate) {
        fs = sampleRate;
        delayLine.resize(static_cast<size_t>(fs / 20.0), 0.0f);
        reset();
    }

    void reset() {
        std::fill(delayLine.begin(), delayLine.end(), 0.0f);
        writePos = 0;
        filterState = 0.0f;
        active = false;
    }

    void noteOn(int midiNote, float velocity, float pickPosition) {
        float freq = 440.0f * std::pow(2.0f, (midiNote - 69) / 12.0f);
        delayLength = fs / freq;
        currentNote = midiNote;
        active = true;
        releaseMode = false;

        int len = static_cast<int>(delayLength);
        if (len >= delayLine.size()) len = static_cast<int>(delayLine.size()) - 1;

        // Excitação inicial (ruído filtrado simulando a palhetada)
        juce::Random rng;
        std::vector<float> burst(len, 0.0f);
        for (int i = 0; i < len; ++i) {
            burst[i] = (rng.nextFloat() * 2.0f - 1.0f) * velocity;
        }

        // Filtro pente para simular a posição da palheta (Ponte vs Braço)
        int pickOffset = static_cast<int>(pickPosition * len * 0.5f);
        for (int i = 0; i < len; ++i) {
            float delayed = (i >= pickOffset) ? burst[i - pickOffset] : 0.0f;
            int idx = (writePos + i) % delayLine.size();
            delayLine[idx] = (burst[i] - delayed) * 0.5f;
        }
    }

    void noteOff() {
        releaseMode = true;
    }

    float process(float damping, float brightness) {
        if (!active) return 0.0f;

        // Leitura com interpolação linear para afinação precisa
        float readPosFloat = static_cast<float>(writePos) - delayLength;
        while (readPosFloat < 0.0f) readPosFloat += delayLine.size();

        int idx1 = static_cast<int>(readPosFloat) % delayLine.size();
        int idx2 = (idx1 + 1) % delayLine.size();
        float frac = readPosFloat - std::floor(readPosFloat);

        float sample = delayLine[idx1] * (1.0f - frac) + delayLine[idx2] * frac;

        // Filtro passa-baixa no loop (simula perda de energia das cordas)
        float cutoff = releaseMode ? 0.85f : (0.1f + brightness * 0.4f);
        filterState = filterState + cutoff * (sample - filterState);

        float decay = releaseMode ? 0.92f : (0.990f + damping * 0.0095f);
        float out = filterState * decay;

        delayLine[writePos] = out;
        writePos = (writePos + 1) % delayLine.size();

        if (std::abs(out) < 1e-6f && releaseMode) {
            active = false;
        }

        return out;
    }

    bool isActive() const { return active; }
    int getNote() const { return currentNote; }

private:
    double fs = 44100.0;
    std::vector<float> delayLine;
    int writePos = 0;
    float delayLength = 100.0f;
    float filterState = 0.0f;
    bool active = false;
    bool releaseMode = false;
    int currentNote = -1;
};

class GuitarEngine {
public:
    void prepare(double sampleRate) {
        for (auto& v : voices) v.prepare(sampleRate);
    }

    void handleMidi(const juce::MidiBuffer& midiMessages, float pickPos) {
        for (const auto metadata : midiMessages) {
            auto msg = metadata.getMessage();
            if (msg.isNoteOn()) {
                triggerVoice(msg.getNoteNumber(), msg.getFloatVelocity(), pickPos);
            } else if (msg.isNoteOff()) {
                releaseVoice(msg.getNoteNumber());
            } else if (msg.isAllNotesOff()) {
                for (auto& v : voices) v.reset();
            }
        }
    }

    float processSample(float damping, float brightness) {
        float sum = 0.0f;
        for (auto& v : voices) {
            if (v.isActive()) {
                sum += v.process(damping, brightness);
            }
        }
        return sum * 0.4f; // Headroom para acordes
    }

private:
    void triggerVoice(int note, float vel, float pickPos) {
        for (auto& v : voices) {
            if (!v.isActive()) {
                v.noteOn(note, vel, pickPos);
                return;
            }
        }
        voices[0].noteOn(note, vel, pickPos);
    }

    void releaseVoice(int note) {
        for (auto& v : voices) {
            if (v.isActive() && v.getNote() == note) {
                v.noteOff();
            }
        }
    }

    std::array<GuitarVoice, 12> voices;
};
