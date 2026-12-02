#pragma once
// Brasa — núcleo dos filtros (C++ puro, sem dependência do JUCE).
// Todos os filtros esperam rodar numa taxa sobreamostrada (4x).

#include <algorithm>
#include <cmath>

namespace brasa
{
constexpr double kPi = 3.14159265358979323846;

// tanh rápido (Padé), contínuo e saturando em ±1 a partir de |x| = 3
inline float fastTanh (float x) noexcept
{
    x = std::clamp (x, -3.0f, 3.0f);
    const float x2 = x * x;
    return x * (27.0f + x2) / (27.0f + 9.0f * x2);
}

enum class FilterMode { lowPass = 0, bandPass, highPass };

//==============================================================================
// 1) "Ladder" — 4 polos em cascata com tanh por estágio (modelo de Huovilainen).
//    Graves cheios, ressonância que "come" o grave, auto-oscila no máximo.
class LadderFilter
{
public:
    void prepare (double sampleRate) noexcept { fs = sampleRate; reset(); }

    void reset() noexcept
    {
        for (auto& v : y)  v = 0.0f;
        for (auto& v : ty) v = 0.0f;
        lastY3 = 0.0f;
    }

    void setParams (float cutoffHz, float resonance, FilterMode m, float bassComp = 0.0f) noexcept
    {
        const double fc = std::clamp ((double) cutoffHz, 10.0, fs * 0.42);
        g = (float) (1.0 - std::exp (-2.0 * kPi * fc / fs));
        k = std::clamp (resonance, 0.0f, 1.0f) * 4.3f;
        mode = m;
        bass = m == FilterMode::highPass ? 0.0f : std::clamp (bassComp, 0.0f, 1.0f);
    }

    float process (float x) noexcept
    {
        const float fb = 0.5f * (y[3] + lastY3);       // meia amostra de compensação de fase
        lastY3 = y[3];

        // "Grave": soma a entrada à realimentação para cancelar a perda de grave da ressonância
        const float u = fastTanh (x - k * (fb - bass * x));

        y[0] += g * (u     - ty[0]);  ty[0] = fastTanh (y[0]);
        y[1] += g * (ty[0] - ty[1]);  ty[1] = fastTanh (y[1]);
        y[2] += g * (ty[1] - ty[2]);  ty[2] = fastTanh (y[2]);
        y[3] += g * (ty[2] - ty[3]);  ty[3] = fastTanh (y[3]);

        switch (mode)
        {
            case FilterMode::bandPass: return 4.0f * (y[1] - 2.0f * y[2] + y[3]);
            case FilterMode::highPass: return u - 4.0f * y[0] + 6.0f * y[1] - 4.0f * y[2] + y[3];
            case FilterMode::lowPass:
            default:                   return y[3];
        }
    }

private:
    double fs = 44100.0;
    float g = 0.1f, k = 0.0f, bass = 0.0f;
    float y[4] {}, ty[4] {};
    float lastY3 = 0.0f;
    FilterMode mode = FilterMode::lowPass;
};

//==============================================================================
// 2) "Borracha" — ladder de diodos acoplado (estágios interagem entre si),
//    com passa-altas dentro do loop de realimentação. Polos espalhados e
//    ressonância que "estica" e não pesa no grave: o som chiclete/borracha.
class DiodeLadderFilter
{
public:
    void prepare (double sampleRate) noexcept
    {
        fs = sampleRate;
        // passa-altas de 1 polo a ~110 Hz no loop de realimentação
        fbHpCoef = (float) std::exp (-2.0 * kPi * 110.0 / fs);
        reset();
    }

    void reset() noexcept
    {
        for (auto& vv : v) vv = 0.0f;
        hpX1 = hpY1 = inX1 = inY1 = 0.0f;
    }

    void setParams (float cutoffHz, float resonance, FilterMode m, float bassComp = 0.0f) noexcept
    {
        // o acoplamento abaixa a frequência efetiva; tuneFactor corrige
        const double fc = std::clamp ((double) cutoffHz * tuneFactor, 10.0, fs * 0.8);
        // coeficiente por sub-passo (mantém a banda correta mesmo com cutoff alto)
        g = (float) (1.0 - std::exp (-2.0 * kPi * fc / (fs * kSubSteps)));
        k = std::clamp (resonance, 0.0f, 1.0f) * kMaxFeedback;
        mode = m;
        bass = m == FilterMode::highPass ? 0.0f : std::clamp (bassComp, 0.0f, 1.0f);
    }

    float process (float x) noexcept
    {
        // passa-altas no loop de realimentação
        const float fbRaw = v[3];
        const float hp = fbHpCoef * (hpY1 + fbRaw - hpX1);
        hpX1 = fbRaw;
        hpY1 = hp;

        // mesmo passa-altas aplicado à entrada, para o "Grave" cancelar a perda nos graves
        const float hpIn = fbHpCoef * (inY1 + x - inX1);
        inX1 = x;
        inY1 = hpIn;

        const float u = fastTanh (x - k * (hp - bass * hpIn));

        for (int s = 0; s < kSubSteps; ++s)
        {
            const float i0 = fastTanh (u    - v[0]);
            const float i1 = fastTanh (v[0] - v[1]);
            const float i2 = fastTanh (v[1] - v[2]);
            const float i3 = fastTanh (v[2] - v[3]);

            v[0] += g * (i0 - i1);
            v[1] += g * (i1 - i2);
            v[2] += g * (i2 - i3);
            v[3] += g * 2.0f * i3;
        }

        switch (mode)
        {
            case FilterMode::bandPass: return 2.5f * (v[1] - v[3]);
            case FilterMode::highPass: return u - v[3];
            case FilterMode::lowPass:
            default:                   return v[3];
        }
    }

    // valores calibrados por simulação (ver tests/)
   #ifndef BRASA_DIODE_KMAX
    #define BRASA_DIODE_KMAX 17.0f
   #endif
   #ifndef BRASA_DIODE_TUNE
    #define BRASA_DIODE_TUNE 1.93
   #endif
    static constexpr int   kSubSteps    = 8;
    static constexpr float kMaxFeedback = BRASA_DIODE_KMAX;
    static constexpr double tuneFactor  = BRASA_DIODE_TUNE;

private:
    double fs = 44100.0;
    float g = 0.05f, k = 0.0f, bass = 0.0f;
    float v[4] {};
    float fbHpCoef = 0.99f, hpX1 = 0.0f, hpY1 = 0.0f, inX1 = 0.0f, inY1 = 0.0f;
    FilterMode mode = FilterMode::lowPass;
};

//==============================================================================
// 3) "Grito" — 2 polos estilo Sallen-Key/MS-20: filtro de estado variável (TPT)
//    com a realimentação de ressonância passando por um clipador de diodo.
//    Ressonância agressiva que grita e satura em vez de explodir.
class ScreamFilter
{
public:
    void prepare (double sampleRate) noexcept { fs = sampleRate; reset(); }

    void reset() noexcept { s1 = s2 = 0.0f; }

    // o SVF não perde grave com ressonância; bassComp é aceito só por uniformidade
    void setParams (float cutoffHz, float resonance, FilterMode m, float /*bassComp*/ = 0.0f) noexcept
    {
        const double fc = std::clamp ((double) cutoffHz, 10.0, fs * 0.42);
        g = (float) std::tan (kPi * fc / fs);
        const float r = std::clamp (resonance, 0.0f, 1.0f);
        // R = 1 (sem ressonância) até levemente negativo (auto-oscilação contida pelo clipador)
        R = 1.0f - r * 1.06f;
        mode = m;
    }

    float process (float x) noexcept
    {
        const float twoR = 2.0f * R;
        const float hp = (x - (twoR + g) * s1 - s2) / (1.0f + twoR * g + g * g);
        float bp = g * hp + s1;
        bp = diodeClip (bp);                     // clipador de diodo no caminho da ressonância
        const float lp = g * bp + s2;

        s1 = 2.0f * bp - s1;
        s2 = 2.0f * lp - s2;

        switch (mode)
        {
            case FilterMode::bandPass: return bp;
            case FilterMode::highPass: return hp;
            case FilterMode::lowPass:
            default:                   return lp;
        }
    }

private:
    // clipador assimétrico suave (diodos de silício diferentes em cada lado)
    static float diodeClip (float x) noexcept
    {
        return x >= 0.0f ? 1.3f * fastTanh (x / 1.3f)
                         : 1.1f * fastTanh (x / 1.1f);
    }

    double fs = 44100.0;
    float g = 0.1f, R = 1.0f;
    float s1 = 0.0f, s2 = 0.0f;
    FilterMode mode = FilterMode::lowPass;
};

//==============================================================================
// 4) "Creme" — 4 integradores OTA em cascata (estilo chip SSM2040, do Kobol e
//    do Prophet-5 rev 1/2). Cada estágio satura a diferença entrada−saída,
//    o que deixa a ressonância mais redonda e o grave menos pesado que o ladder.
class OtaCascadeFilter
{
public:
    void prepare (double sampleRate) noexcept { fs = sampleRate; reset(); }

    void reset() noexcept { for (auto& v : y) v = 0.0f; lastY3 = 0.0f; }

    void setParams (float cutoffHz, float resonance, FilterMode m, float bassComp = 0.0f) noexcept
    {
        const double fc = std::clamp ((double) cutoffHz, 10.0, fs * 0.42);
        g = (float) (1.0 - std::exp (-2.0 * kPi * fc / fs));
        k = std::clamp (resonance, 0.0f, 1.0f) * 4.15f;
        mode = m;
        bass = m == FilterMode::highPass ? 0.0f : std::clamp (bassComp, 0.0f, 1.0f);
    }

    float process (float x) noexcept
    {
        const float fb = 0.5f * (y[3] + lastY3);
        lastY3 = y[3];

        // realimentação mais suave que o ladder (saturação com joelho mais largo)
        const float u = 1.4f * fastTanh ((x - k * (fb - bass * x)) / 1.4f);

        y[0] += g * fastTanh (u    - y[0]);
        y[1] += g * fastTanh (y[0] - y[1]);
        y[2] += g * fastTanh (y[1] - y[2]);
        y[3] += g * fastTanh (y[2] - y[3]);

        switch (mode)
        {
            case FilterMode::bandPass: return 4.0f * (y[1] - 2.0f * y[2] + y[3]);
            case FilterMode::highPass: return u - 4.0f * y[0] + 6.0f * y[1] - 4.0f * y[2] + y[3];
            case FilterMode::lowPass:
            default:                   return y[3];
        }
    }

private:
    double fs = 44100.0;
    float g = 0.1f, k = 0.0f, bass = 0.0f;
    float y[4] {};
    float lastY3 = 0.0f;
    FilterMode mode = FilterMode::lowPass;
};

//==============================================================================
// 5) "Limpo" — totalmente linear, sem ressonância (curva fixa sem pico).
//    6 dB/oct: 1 polo TPT. 12 dB/oct: SVF TPT com Q = 0,707 (Butterworth, sem pico).
class CleanFilter
{
public:
    void prepare (double sampleRate) noexcept { fs = sampleRate; reset(); }
    void reset() noexcept { s1 = s2 = z = 0.0f; }
    void setSlope12 (bool twelve) noexcept { if (twelve != slope12) { slope12 = twelve; reset(); } }

    void setParams (float cutoffHz, float /*resonance ignorada*/, FilterMode m, float /*bassComp*/ = 0.0f) noexcept
    {
        const double fc = std::clamp ((double) cutoffHz, 10.0, fs * 0.45);
        g = (float) std::tan (kPi * fc / fs);
        mode = m;
    }

    float process (float x) noexcept
    {
        // 6 dB/oct em LP e HP; o passa-banda usa sempre o SVF de 12 dB (o mais suave possível com pico de 0 dB)
        if (! slope12 && mode != FilterMode::bandPass)
        {
            const float G = g / (1.0f + g);
            const float v = (x - z) * G;
            const float lp = v + z;
            z = lp + v;
            return mode == FilterMode::highPass ? x - lp : lp;
        }

        // SVF Butterworth
        const float k = 1.41421356f;
        const float hp = (x - (k + g) * s1 - s2) / (1.0f + k * g + g * g);
        const float bp = g * hp + s1;
        const float lp2 = g * bp + s2;
        s1 = 2.0f * bp - s1;
        s2 = 2.0f * lp2 - s2;

        switch (mode)
        {
            case FilterMode::highPass: return hp;
            case FilterMode::bandPass: return k * bp;   // ganho 0 dB no centro
            case FilterMode::lowPass:
            default:                   return lp2;
        }
    }

private:
    double fs = 44100.0;
    float g = 0.1f, s1 = 0.0f, s2 = 0.0f, z = 0.0f;
    bool slope12 = true;
    FilterMode mode = FilterMode::lowPass;
};

//==============================================================================
enum class FilterType { borracha = 0, ladder, grito, creme, limpo };

// Um canal com os quatro filtros; só o escolhido processa.
class MultiFilter
{
public:
    void prepare (double sampleRate) noexcept
    {
        diode.prepare (sampleRate);
        ladder.prepare (sampleRate);
        scream.prepare (sampleRate);
        ota.prepare (sampleRate);
        clean.prepare (sampleRate);
    }

    void reset() noexcept { diode.reset(); ladder.reset(); scream.reset(); ota.reset(); clean.reset(); }

    void setCleanSlope12 (bool twelve) noexcept { clean.setSlope12 (twelve); }

    void setType (FilterType t) noexcept
    {
        if (t != type) { type = t; reset(); }
    }

    void setParams (float cutoffHz, float resonance, FilterMode m, float bassComp = 0.0f) noexcept
    {
        switch (type)
        {
            case FilterType::borracha: diode.setParams (cutoffHz, resonance, m, bassComp);  break;
            case FilterType::ladder:   ladder.setParams (cutoffHz, resonance, m, bassComp); break;
            case FilterType::grito:    scream.setParams (cutoffHz, resonance, m, bassComp); break;
            case FilterType::creme:    ota.setParams (cutoffHz, resonance, m, bassComp);    break;
            case FilterType::limpo:    clean.setParams (cutoffHz, resonance, m, bassComp);  break;
        }
    }

    float process (float x) noexcept
    {
        switch (type)
        {
            case FilterType::borracha: return diode.process (x);
            case FilterType::ladder:   return ladder.process (x);
            case FilterType::grito:    return scream.process (x);
            case FilterType::creme:    return ota.process (x);
            case FilterType::limpo:    return clean.process (x);
        }
        return x;
    }

private:
    CleanFilter clean;
    FilterType type = FilterType::ladder;
    DiodeLadderFilter diode;
    LadderFilter ladder;
    ScreamFilter scream;
    OtaCascadeFilter ota;
};

} // namespace brasa
