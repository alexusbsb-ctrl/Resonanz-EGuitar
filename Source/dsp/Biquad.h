#pragma once

#include <algorithm>
#include <cmath>

namespace resonanz
{
    constexpr float twoPi = 6.283185307179586f;

    struct Biquad
    {
        void reset() noexcept { z1 = 0.0f; z2 = 0.0f; }

        void setCoefficients (float nb0, float nb1, float nb2,
                              float na0, float na1, float na2) noexcept
        {
            if (! std::isfinite (na0) || std::abs (na0) < 1.0e-12f)
            {
                b0 = 1.0f; b1 = 0.0f; b2 = 0.0f; a1 = 0.0f; a2 = 0.0f;
                return;
            }

            b0 = nb0 / na0;
            b1 = nb1 / na0;
            b2 = nb2 / na0;
            a1 = na1 / na0;
            a2 = na2 / na0;
        }

        void setLowPass (float frequency, float q, double sampleRate) noexcept
        {
            const auto w = twoPi * std::min (frequency, (float) sampleRate * 0.45f) / (float) sampleRate;
            const auto cw = std::cos (w);
            const auto alpha = std::sin (w) / (2.0f * q);
            setCoefficients ((1.0f - cw) * 0.5f, 1.0f - cw, (1.0f - cw) * 0.5f,
                             1.0f + alpha, -2.0f * cw, 1.0f - alpha);
        }

        void setHighPass (float frequency, float q, double sampleRate) noexcept
        {
            const auto w = twoPi * std::min (frequency, (float) sampleRate * 0.45f) / (float) sampleRate;
            const auto cw = std::cos (w);
            const auto alpha = std::sin (w) / (2.0f * q);
            setCoefficients ((1.0f + cw) * 0.5f, -(1.0f + cw), (1.0f + cw) * 0.5f,
                             1.0f + alpha, -2.0f * cw, 1.0f - alpha);
        }

        void setPeak (float frequency, float q, double sampleRate, float gainDb) noexcept
        {
            const auto a = std::pow (10.0f, gainDb / 40.0f);
            const auto w = twoPi * std::min (frequency, (float) sampleRate * 0.45f) / (float) sampleRate;
            const auto cw = std::cos (w);
            const auto alpha = std::sin (w) / (2.0f * q);
            setCoefficients (1.0f + alpha * a, -2.0f * cw, 1.0f - alpha * a,
                             1.0f + alpha / a, -2.0f * cw, 1.0f - alpha / a);
        }

        void setLowShelf (float frequency, float q, double sampleRate, float gainDb) noexcept
        {
            const auto a = std::pow (10.0f, gainDb / 40.0f);
            const auto w = twoPi * std::min (frequency, (float) sampleRate * 0.45f) / (float) sampleRate;
            const auto cw = std::cos (w);
            const auto k = 2.0f * std::sqrt (a) * std::sin (w) / (2.0f * q);
            setCoefficients (a * ((a + 1.0f) - (a - 1.0f) * cw + k),
                             2.0f * a * ((a - 1.0f) - (a + 1.0f) * cw),
                             a * ((a + 1.0f) - (a - 1.0f) * cw - k),
                             (a + 1.0f) + (a - 1.0f) * cw + k,
                             -2.0f * ((a - 1.0f) + (a + 1.0f) * cw),
                             (a + 1.0f) + (a - 1.0f) * cw - k);
        }

        void setHighShelf (float frequency, float q, double sampleRate, float gainDb) noexcept
        {
            const auto a = std::pow (10.0f, gainDb / 40.0f);
            const auto w = twoPi * std::min (frequency, (float) sampleRate * 0.45f) / (float) sampleRate;
            const auto cw = std::cos (w);
            const auto k = 2.0f * std::sqrt (a) * std::sin (w) / (2.0f * q);
            setCoefficients (a * ((a + 1.0f) + (a - 1.0f) * cw + k),
                             -2.0f * a * ((a - 1.0f) + (a + 1.0f) * cw),
                             a * ((a + 1.0f) + (a - 1.0f) * cw - k),
                             (a + 1.0f) - (a - 1.0f) * cw + k,
                             2.0f * ((a - 1.0f) - (a + 1.0f) * cw),
                             (a + 1.0f) - (a - 1.0f) * cw - k);
        }

        float processSample (float input) noexcept
        {
            const auto output = b0 * input + z1;
            z1 = b1 * input - a1 * output + z2;
            z2 = b2 * input - a2 * output;

            if (! std::isfinite (output))
            {
                reset();
                return 0.0f;
            }

            return output;
        }

    private:
        float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
        float z1 = 0.0f, z2 = 0.0f;
    };
}
