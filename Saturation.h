#pragma once
// Brasa — saturação: Fita, Válvula (9 modelos) e Transformador (4 estilos).
// C++ puro; roda na taxa sobreamostrada.

#include "Filters.h"
#include <cmath>

namespace brasa
{
//==============================================================================
// Biquad (RBJ) simples, forma transposta II
struct Biquad
{
    float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;
    float z1 = 0, z2 = 0;

    void reset() noexcept { z1 = z2 = 0.0f; }

    float process (float x) noexcept
    {
        const float y = b0 * x + z1;
        z1 = b1 * x - a1 * y + z2;
        z2 = b2 * x - a2 * y;
        return y;
    }

    void setNormalised (double B0, double B1, double B2, double A0, double A1, double A2) noexcept
    {
        b0 = (float) (B0 / A0); b1 = (float) (B1 / A0); b2 = (float) (B2 / A0);
        a1 = (float) (A1 / A0); a2 = (float) (A2 / A0);
    }

    void setPeak (double fs, double f, double q, double gainDb) noexcept
    {
        const double A = std::pow (10.0, gainDb / 40.0), w = 2 * kPi * clampF (f, fs) / fs;
        const double alpha = std::sin (w) / (2 * q), c = std::cos (w);
        setNormalised (1 + alpha * A, -2 * c, 1 - alpha * A, 1 + alpha / A, -2 * c, 1 - alpha / A);
    }

    void setHighShelf (double fs, double f, double gainDb) noexcept
    {
        const double A = std::pow (10.0, gainDb / 40.0), w = 2 * kPi * clampF (f, fs) / fs;
        const double c = std::cos (w), alpha = std::sin (w) / 2 * std::sqrt (2.0), sA = 2 * std::sqrt (A) * alpha;
        setNormalised (A * ((A + 1) + (A - 1) * c + sA), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - sA),
                       (A + 1) - (A - 1) * c + sA, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - sA);
    }

    void setLowPass (double fs, double f, double q = 0.7071) noexcept
    {
        const double w = 2 * kPi * clampF (f, fs) / fs, alpha = std::sin (w) / (2 * q), c = std::cos (w);
        setNormalised ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + alpha, -2 * c, 1 - alpha);
    }

    static double clampF (double f, double fs) noexcept { return std::clamp (f, 10.0, fs * 0.45); }
};

// Passa-altas de 1 polo para remover DC criado por saturação assimétrica
struct DcBlocker
{
    float R = 0.9995f, x1 = 0, y1 = 0;
    void prepare (double fs) noexcept { R = (float) std::exp (-2.0 * kPi * 8.0 / fs); reset(); }
    void reset() noexcept { x1 = y1 = 0.0f; }
    float process (float x) noexcept { const float y = x - x1 + R * y1; x1 = x; y1 = y; return y; }
};

// Passa-baixas de 1 polo
struct OnePoleLP
{
    float a = 0.1f, z = 0.0f;
    void set (double fs, double f) noexcept { a = (float) (1.0 - std::exp (-2.0 * kPi * f / fs)); }
    void reset() noexcept { z = 0.0f; }
    float process (float x) noexcept { z += a * (x - z); return z; }
};

//==============================================================================
enum class SatType       { off = 0, fita, valvula, transformador };
enum class TubeModel     { t12AX7 = 0, t12AT7, t12AU7, ef86, vf14, t6386, el34, t6L6, kt88 };
enum class TapeSpeed     { ips7_5 = 0, ips15, ips30 };
enum class TransformerCore { brit = 0, us, vintage, german };

class Saturator
{
public:
    void prepare (double sampleRate) noexcept
    {
        fs = sampleRate;
        dc.prepare (fs);
        needsUpdate = true;
        update();
        reset();
    }

    void reset() noexcept
    {
        dc.reset(); preEmph.reset(); deEmph.reset(); headBump.reset(); tapeLP.reset();
        toneLP.reset(); xfLow.reset(); xfLow2.reset(); xfLP.reset();
        hyst = 0.0f;
    }

    void setType (SatType t) noexcept           { if (t != type)  { type = t;  needsUpdate = true; reset(); } }
    void setTubeModel (TubeModel m) noexcept     { if (m != tube)  { tube = m;  needsUpdate = true; } }
    void setTapeSpeed (TapeSpeed s) noexcept     { if (s != speed) { speed = s; needsUpdate = true; } }
    void setCore (TransformerCore c) noexcept    { if (c != core)  { core = c;  needsUpdate = true; } }

    void setDriveDb (float db) noexcept
    {
        gain = std::pow (10.0f, db / 20.0f);
        makeup = std::pow (gain, -0.72f);       // compensação aproximada de volume
    }

    void update() noexcept
    {
        if (! needsUpdate) return;
        needsUpdate = false;

        // Fita: ênfase/de-ênfase, "head bump" e perda de agudos dependem da velocidade
        const double bumpHz[] = { 55.0, 80.0, 110.0 };
        const double hfHz[]   = { 9500.0, 15000.0, 21000.0 };
        const int si = (int) speed;
        preEmph.setHighShelf (fs, 3000.0, 6.0);
        deEmph.setHighShelf  (fs, 3000.0, -6.0);
        headBump.setPeak (fs, bumpHz[si], 0.9, 2.5);
        tapeLP.setLowPass (fs, hfHz[si], 0.6);

        // Válvula: cada modelo tem um teto de agudo próprio
        //                          12AX7    12AT7    12AU7    EF86     VF14     6386     EL34     6L6      KT88
        const double tubeTone[] = { 16000.0, 18000.0, 21000.0, 22000.0, 13000.0, 19000.0, 12000.0, 13500.0, 15000.0 };
        toneLP.set (fs, tubeTone[(int) tube]);

        // Transformador: cada estilo satura o grave numa região e tem um agudo próprio
        const auto& xs = xfSpec();
        xfLow.set  (fs, xs.lowHz);
        xfLow2.set (fs, xs.lowHz);
        xfLP.set   (fs, xs.lpHz);
    }

    float process (float x) noexcept
    {
        switch (type)
        {
            case SatType::fita:          return makeup * processTape (gain * x);
            case SatType::valvula:       return makeup * processTube (gain * x);
            case SatType::transformador: return makeup * processTransformer (gain * x);
            case SatType::off:
            default:                     return x;
        }
    }

private:
    float processTape (float x) noexcept
    {
        float s = preEmph.process (x);
        // histerese simples: a saída "lembra" um pouco a anterior → compressão macia e arredondada
        const float in = s + 0.12f * hyst;
        const float y = 0.6f * fastTanh (in) + 0.4f * (in / (1.0f + std::abs (in)));
        hyst = y - in * 0.15f;
        s = deEmph.process (y);
        s = headBump.process (s);
        return tapeLP.process (s);
    }

    float processTube (float x) noexcept
    {
        float y = 0.0f;
        switch (tube)
        {
            case TubeModel::t12AX7:  // triodo de pré, alto ganho: assimétrico, harmônicos pares
            {
                const float b = 0.25f;
                y = fastTanh (1.2f * x + b) - fastTanh (b);
                break;
            }
            case TubeModel::t12AT7:  // triodo de ganho médio: mais limpo e macio
            {
                const float b = 0.12f, in = 0.9f * x + b;
                y = in / (1.0f + std::abs (in)) - b / (1.0f + b);
                y *= 1.6f;
                break;
            }
            case TubeModel::el34:    // pentodo de potência: joelho duro, harmônicos ímpares, médios agressivos
            {
                const float in = 1.1f * x + 0.05f;
                y = in / std::cbrt (1.0f + std::abs (in * in * in)) - 0.05f;
                break;
            }
            case TubeModel::t6386:   // triodo de corte remoto (variable-mu, Fairchild 670):
            {                        // o ganho cai aos poucos com o nível -> saturação macia e progressiva
                const float in = 0.9f * x + 0.03f;
                y = (std::asinh (1.6f * in) - std::asinh (1.6f * 0.03f)) / 1.6f;
                y = y / (1.0f + 0.08f * y * y) * 1.12f;
                break;
            }
            case TubeModel::t6L6:    // pentodo de potência: mais headroom, redondo e encorpado
            {
                const float in = 0.8f * x + 0.08f;
                y = (fastTanh (in) - fastTanh (0.08f)) * 1.15f;
                break;
            }
            case TubeModel::t12AU7:  // triodo de ganho baixo (Pultec): quase limpo até bem alto
            {
                const float b = 0.05f, in = 0.6f * x + b;
                y = (in / std::sqrt (1.0f + in * in) - b / std::sqrt (1.0f + b * b)) / 0.6f;
                break;
            }
            case TubeModel::ef86:    // pentodo de pré: joelho mais definido, brilho e presença
            {
                const float b = 0.04f, in = 1.15f * x + b;
                auto f = [] (float v) { return v / std::pow (1.0f + std::pow (std::abs (v), 2.5f), 0.4f); };
                y = (f (in) - f (b)) * 0.87f;
                break;
            }
            case TubeModel::vf14:    // pentodo ligado como triodo (U47): gordo, aveludado, muito harmônico par
            {
                const float b = 0.2f, in = 0.85f * x + b;
                y = (fastTanh (in) - fastTanh (b)) * 1.22f;
                break;
            }
            case TubeModel::kt88:    // tetrodo de potência: muito headroom, grave firme, quebra tarde
            {
                const float in = 0.75f * x + 0.03f;
                auto f = [] (float v) { return v / std::pow (1.0f + v * v * v * v, 0.25f); };
                y = (f (in) - f (0.03f)) * 1.33f;
                break;
            }
        }
        return toneLP.process (dc.process (y));
    }

    float processTransformer (float x) noexcept
    {
        // o núcleo satura mais nas baixas frequências
        const auto& xs = xfSpec();
        const float low = xfLow.process (x);
        const float lowBoost = xs.lowBoost, bias = xs.bias;
        const float in = x + lowBoost * low + bias;
        float y;
        if (core == TransformerCore::vintage)        // joelho bem macio, redondo
            y = in / (1.0f + std::abs (0.77f * in)) - bias / (1.0f + std::abs (0.77f * bias));
        else if (core == TransformerCore::german)    // firme e articulado: joelho mais duro
            y = in / std::cbrt (1.0f + std::abs (in * in * in)) - bias / std::cbrt (1.0f + bias * bias * bias);
        else
            y = fastTanh (in) - fastTanh (bias);
        // tira o grave somado antes da saturação: em sinal baixo a resposta volta a ser plana,
        // em sinal alto sobra a compressão/saturação do grave típica do ferro
        const float out = y - (lowBoost / (1.0f + lowBoost)) * xfLow2.process (y);
        return xfLP.process (dc.process (out));
    }

    struct XfSpec { double lowHz, lpHz; float lowBoost, bias; };
    const XfSpec& xfSpec() const noexcept
    {
        static const XfSpec specs[4] = {
            { 180.0, 17000.0, 1.6f, 0.07f },   // BRIT    — estilo Marinair/Carnhill (Neve): grave gordo, médio quente
            { 120.0, 24000.0, 0.9f, 0.03f },   // US      — estilo Jensen: rápido, limpo e aberto
            { 150.0, 14000.0, 1.2f, 0.05f },   // VINTAGE — estilo UTC (Pultec, LA-2A): macio e redondo
            { 100.0, 20000.0, 1.0f, 0.02f } }; // GERMAN  — estilo Haufe/BV: firme e articulado
        return specs[juce_clampCore ((int) core)];
    }
    static int juce_clampCore (int i) noexcept { return i < 0 ? 0 : (i > 3 ? 3 : i); }

    double fs = 44100.0;
    SatType type = SatType::off;
    TubeModel tube = TubeModel::t12AX7;
    TapeSpeed speed = TapeSpeed::ips15;
    TransformerCore core = TransformerCore::brit;
    float gain = 1.0f, makeup = 1.0f, hyst = 0.0f;
    bool needsUpdate = true;

    DcBlocker dc;
    Biquad preEmph, deEmph, headBump, tapeLP;
    OnePoleLP toneLP, xfLow, xfLow2, xfLP;
};

} // namespace brasa
