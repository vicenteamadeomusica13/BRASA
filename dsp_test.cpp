// Teste de estabilidade do DSP do Brasa (C++ puro, sem JUCE).
// Compilar: c++ -std=c++17 -O2 -I../Source tests/dsp_test.cpp -o dsp_test
#include "dsp/Filters.h"
#include "dsp/Saturation.h"
#include "dsp/Crossover.h"
#include <cstdio>
#include <random>
#include <vector>

using namespace brasa;

static const char* typeName[] = { "Borracha", "Ladder", "Grito", "Creme", "Limpo" };
static const char* modeName[] = { "LP", "BP", "HP" };

// Ruído branco 0.5 s + silêncio 0.5 s; retorna pico, rms final, e se ficou finito
struct Result { float peak; float tailRms; bool finite; };

static Result runNoise (FilterType t, FilterMode m, double fs, float cutoff, float res, float amp, float bass = 0.5f)
{
    MultiFilter f; f.prepare (fs); f.setType (t); f.setParams (cutoff, res, m, bass);
    std::mt19937 rng (1); std::uniform_real_distribution<float> d (-1.f, 1.f);
    const int n = (int) (fs * 0.4);
    Result r { 0, 0, true };
    double tail = 0; int tailN = 0;
    for (int i = 0; i < n; ++i)
    {
        const float x = i < n / 2 ? amp * d (rng) : 0.0f;
        const float y = f.process (x);
        if (! std::isfinite (y)) { r.finite = false; break; }
        r.peak = std::max (r.peak, std::abs (y));
        if (i > n - n / 5) { tail += y * y; ++tailN; }
    }
    r.tailRms = tailN ? (float) std::sqrt (tail / tailN) : 0.f;
    return r;
}

// Frequência de auto-oscilação (cruzamentos por zero no final)
static double selfOscFreq (FilterType t, double fs, float cutoff)
{
    MultiFilter f; f.prepare (fs); f.setType (t); f.setParams (cutoff, 1.0f, FilterMode::lowPass);
    const int n = (int) fs;
    int crossings = 0; float prev = 0; int start = n / 2;
    for (int i = 0; i < n; ++i)
    {
        const float y = f.process (i == 0 ? 0.5f : 0.0f);
        if (i >= start) { if ((prev < 0) != (y < 0)) ++crossings; prev = y; }
    }
    return crossings / 2.0 / ((n - start) / fs);
}

int main()
{
    const double rates[] = { 176400.0, 768000.0 };
    const float cutoffs[] = { 20.f, 100.f, 1000.f, 5000.f, 12000.f, 20000.f };
    const float resos[] = { 0.f, 0.5f, 0.9f, 1.0f };
    int failures = 0;

    for (int ti = 0; ti < 5; ++ti)
      for (int mi = 0; mi < 3; ++mi)
        for (double fs : rates)
          for (float fc : cutoffs)
            for (float rs : resos)
              for (float amp : { 0.1f, 1.0f, 8.0f })
               for (float bass : { 0.0f, 1.0f })
              {
                  auto r = runNoise ((FilterType) ti, (FilterMode) mi, fs, fc, rs, amp, bass);
                  if (! r.finite || r.peak > 20.f)
                  {
                      ++failures;
                      std::printf ("FALHA %s %s fs=%.0f fc=%.0f res=%.1f amp=%.1f peak=%.2f finite=%d\n",
                                   typeName[ti], modeName[mi], fs, fc, rs, amp, r.peak, r.finite);
                  }
              }
    std::printf ("Estabilidade: %d falhas\n", failures);

    // Auto-oscilação no máximo da ressonância e afinação
    for (int ti = 0; ti < 5; ++ti)
    {
        std::printf ("%s auto-oscilação (fs 176.4k):", typeName[ti]);
        for (float fc : { 220.f, 1000.f, 4000.f })
        {
            auto r = runNoise ((FilterType) ti, FilterMode::lowPass, 176400.0, fc, 1.0f, 0.1f);
            std::printf ("  fc=%.0f -> cauda rms %.3f, freq %.0f Hz", fc, r.tailRms, selfOscFreq ((FilterType) ti, 176400.0, fc));
        }
        std::printf ("\n");
    }

    // Ressonância 0.9 não deve auto-oscilar
    for (int ti = 0; ti < 5; ++ti)
    {
        auto r = runNoise ((FilterType) ti, FilterMode::lowPass, 176400.0, 1000.f, 0.9f, 0.1f);
        std::printf ("%s res 0.9: cauda rms %.5f\n", typeName[ti], r.tailRms);
    }

    // Ganho em passa-baixas com seno de 100 Hz, cutoff 5k (deve ficar perto de 1)
    for (int ti = 0; ti < 5; ++ti)
      for (float rs : { 0.f, 0.7f, 1.0f })
       for (float bass : { 0.f, 0.5f, 1.f })
      {
          MultiFilter f; f.prepare (176400.0); f.setType ((FilterType) ti); f.setParams (5000.f, rs, FilterMode::lowPass, bass);
          double in = 0, out = 0;
          for (int i = 0; i < 176400; ++i)
          {
              float x = 0.25f * (float) std::sin (2 * kPi * 100.0 * i / 176400.0);
              float y = f.process (x);
              if (i > 88200) { in += x * x; out += y * y; }
          }
          std::printf ("%s res %.1f grave %.1f ganho LP 100Hz: %.2f dB\n", typeName[ti], rs, bass, 10 * std::log10 (out / in));
      }

    // Saturação: finito e nível de saída com seno 1 kHz a -12 dBFS
    static const char* satName[] = { "off", "Fita", "Valvula", "Transf" };
    for (int st = 1; st <= 3; ++st)
      for (int sub = 0; sub < (st == 2 ? 4 : (st == 1 ? 3 : 2)); ++sub)
        for (float drive : { 0.f, 12.f, 24.f })
          for (double freq : { 60.0, 1000.0 })
          {
              Saturator s; s.prepare (176400.0); s.setType ((SatType) st);
              s.setTubeModel ((TubeModel) (st == 2 ? sub : 0));
              s.setTapeSpeed ((TapeSpeed) (st == 1 ? sub : 1));
              s.setCore ((TransformerCore) (st == 3 ? sub : 0));
              s.update(); s.setDriveDb (drive);
              double in = 0, out = 0; bool ok = true;
              for (int i = 0; i < 176400; ++i)
              {
                  float x = 0.25f * (float) std::sin (2 * kPi * freq * i / 176400.0);
                  float y = s.process (x);
                  if (! std::isfinite (y)) ok = false;
                  if (i > 88200) { in += x * x; out += y * y; }
              }
              std::printf ("%s/%d drive %2.0f dB %5.0f Hz: nivel %+.1f dB %s\n", satName[st], sub, drive, freq,
                           10 * std::log10 (out / in), ok ? "" : "NAO FINITO");
          }
    // Limpo: resposta sem pico (nenhuma frequência acima de 0 dB) nos dois slopes
    for (int sl = 0; sl < 2; ++sl)
    {
        double maxDb = -999;
        for (double f = 50; f < 20000; f *= 1.25)
        {
            MultiFilter flt; flt.prepare (176400.0); flt.setType (FilterType::limpo); flt.setCleanSlope12 (sl == 1);
            flt.setParams (1000.f, 1.0f, FilterMode::lowPass);
            double in = 0, out = 0;
            for (int i = 0; i < 88200; ++i)
            {
                float x = (float) std::sin (2 * kPi * f * i / 176400.0);
                float y = flt.process (x);
                if (i > 44100) { in += x * x; out += y * y; }
            }
            maxDb = std::max (maxDb, 10 * std::log10 (out / in));
        }
        std::printf ("Limpo %s dB/oct: ganho máximo %.3f dB (com ressonância no máximo, deve ser ignorada)\n", sl ? "12" : "6", maxDb);
    }

    // Crossover: grave + agudo deve ser plano em amplitude
    {
        double worst = 0;
        for (double f = 20; f < 20000; f *= 1.2)
        {
            LinkwitzRiley4 xo; xo.prepare (176400.0); xo.setFrequency (120.f);
            double in = 0, out = 0;
            for (int i = 0; i < 176400; ++i)
            {
                float x = (float) std::sin (2 * kPi * f * i / 176400.0), lo, hi;
                xo.process (x, lo, hi);
                if (i > 88200) { in += x * x; out += (lo + hi) * (lo + hi); }
            }
            worst = std::max (worst, std::abs (10 * std::log10 (out / in)));
        }
        std::printf ("Crossover LR4 120 Hz: desvio máximo da soma %.4f dB\n", worst);
    }

    return failures ? 1 : 0;
}
