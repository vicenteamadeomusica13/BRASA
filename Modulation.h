#pragma once
// Brasa — modulação: LFO, seguidor de envelope e sequenciador de 8 passos.
// Roda na taxa base (sem sobreamostragem). C++ puro.

#include "Filters.h"
#include <cmath>
#include <cstdint>

namespace brasa
{
enum class LfoShape { seno = 0, triangulo, serra, quadrada, aleatorio };

// Divisões rítmicas em semínimas (beats)
inline double divisionToBeats (int index) noexcept
{
    static const double beats[] = { 16.0, 8.0, 4.0, 2.0, 1.0, 0.5, 0.25, 0.125,
                                    2.0 / 3.0, 1.0 / 3.0, 1.0 / 6.0,             // 1/4T 1/8T 1/16T
                                    1.5, 0.75, 0.375 };                         // 1/4. 1/8. 1/16.
    return beats[std::clamp (index, 0, 13)];
}

//==============================================================================
// Valor do LFO para uma fase (0..1), saída em -1..1
class Lfo
{
public:
    void setShape (LfoShape s) noexcept { shape = s; }

    // phase em ciclos (pode passar de 1, usa a parte fracionária)
    float valueAt (double phase, int channelSeed) noexcept
    {
        const double p = phase - std::floor (phase);
        switch (shape)
        {
            case LfoShape::seno:      return (float) std::sin (2.0 * kPi * p);
            case LfoShape::triangulo: return (float) (p < 0.5 ? 4.0 * p - 1.0 : 3.0 - 4.0 * p);
            case LfoShape::serra:     return (float) (2.0 * p - 1.0);
            case LfoShape::quadrada:  return p < 0.5 ? 1.0f : -1.0f;
            case LfoShape::aleatorio:
            {
                // sample & hold: um valor novo a cada ciclo, diferente por canal
                const auto cycle = (int64_t) std::floor (phase);
                return hashToBipolar ((uint64_t) cycle * (uint64_t) 2654435761u + (uint64_t) channelSeed * (uint64_t) 97531u);
            }
        }
        return 0.0f;
    }

private:
    static float hashToBipolar (uint64_t x) noexcept
    {
        x ^= x >> 33; x *= 0xff51afd7ed558ccdull; x ^= x >> 33; x *= 0xc4ceb9fe1a85ec53ull; x ^= x >> 33;
        return (float) ((double) (x & 0xFFFFFF) / (double) 0xFFFFFF * 2.0 - 1.0);
    }

    LfoShape shape = LfoShape::seno;
};

//==============================================================================
// Seguidor de envelope (pico), saída 0..1 aproximadamente
class EnvelopeFollower
{
public:
    void prepare (double sampleRate) noexcept { fs = sampleRate; env = 0.0f; setTimes (5.0f, 150.0f); }
    void reset() noexcept { env = 0.0f; }

    void setTimes (float attackMs, float releaseMs) noexcept
    {
        att = (float) std::exp (-1.0 / (std::max (0.1f, attackMs) * 0.001 * fs));
        rel = (float) std::exp (-1.0 / (std::max (1.0f, releaseMs) * 0.001 * fs));
    }

    float process (float x) noexcept
    {
        const float a = std::abs (x);
        const float c = a > env ? att : rel;
        env = c * env + (1.0f - c) * a;
        return std::min (env * 2.0f, 1.0f);   // ~-6 dBFS já chega no máximo
    }

private:
    double fs = 44100.0;
    float att = 0.9f, rel = 0.999f, env = 0.0f;
};

//==============================================================================
// Glide simples (1 polo) para os passos do sequenciador
class Glide
{
public:
    void prepare (double sampleRate) noexcept { fs = sampleRate; }
    void setTimeMs (float ms) noexcept
    {
        coef = ms <= 0.5f ? 0.0f : (float) std::exp (-1.0 / (ms * 0.001 * fs));
    }
    void reset (float v) noexcept { z = v; }
    float process (float target) noexcept { z = target + coef * (z - target); return z; }

private:
    double fs = 44100.0;
    float coef = 0.0f, z = 0.0f;
};

} // namespace brasa
