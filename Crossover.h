#pragma once
// Brasa — crossover Linkwitz-Riley de 24 dB/oct para a "Proteção de grave".
// Grave + agudo somados = resposta plana em amplitude (fase de passa-tudo).

#include "Filters.h"
#include <cmath>

namespace brasa
{
class LinkwitzRiley4
{
public:
    void prepare (double sampleRate) noexcept { fs = sampleRate; reset(); setFrequency (freq); }

    void reset() noexcept
    {
        for (auto& s : lpState) s = 0.0f;
        for (auto& s : hpState) s = 0.0f;
    }

    void setFrequency (float hz) noexcept
    {
        freq = hz;
        g = (float) std::tan (kPi * std::clamp ((double) hz, 10.0, fs * 0.45) / fs);
        h = 1.0f / (1.0f + kButter * g + g * g);
    }

    // separa x em grave (low) e agudo (high)
    void process (float x, float& low, float& high) noexcept
    {
        low  = butterLP (butterLP (x, lpState[0], lpState[1]), lpState[2], lpState[3]);
        high = butterHP (butterHP (x, hpState[0], hpState[1]), hpState[2], hpState[3]);
    }

private:
    static constexpr float kButter = 1.41421356f;

    float butterLP (float x, float& s1, float& s2) noexcept
    {
        const float hp = (x - (kButter + g) * s1 - s2) * h;
        const float bp = g * hp + s1;
        const float lp = g * bp + s2;
        s1 = 2.0f * bp - s1;
        s2 = 2.0f * lp - s2;
        return lp;
    }

    float butterHP (float x, float& s1, float& s2) noexcept
    {
        const float hp = (x - (kButter + g) * s1 - s2) * h;
        const float bp = g * hp + s1;
        const float lp = g * bp + s2;
        s1 = 2.0f * bp - s1;
        s2 = 2.0f * lp - s2;
        return hp;
    }

    double fs = 44100.0;
    float freq = 120.0f, g = 0.01f, h = 1.0f;
    float lpState[4] {}, hpState[4] {};
};

} // namespace brasa
