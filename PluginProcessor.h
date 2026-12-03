#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>

#include "dsp/Filters.h"
#include "dsp/Saturation.h"
#include "dsp/Crossover.h"
#include "dsp/Modulation.h"

#include <array>
#include <atomic>

//==============================================================================
namespace IDs
{
    // filtro
    inline constexpr const char* type      = "type";
    inline constexpr const char* mode      = "mode";
    inline constexpr const char* cutoff    = "cutoff";
    inline constexpr const char* reso      = "reso";
    inline constexpr const char* drive     = "drive";
    inline constexpr const char* grave     = "grave";
    inline constexpr const char* slope     = "slope";
    // saturação
    inline constexpr const char* satType   = "satType";
    inline constexpr const char* tube      = "tube";
    inline constexpr const char* tape      = "tape";
    inline constexpr const char* core      = "core";
    inline constexpr const char* satDrive  = "satDrive";
    inline constexpr const char* satPos    = "satPos";
    // LFO
    inline constexpr const char* lfoShape  = "lfoShape";
    inline constexpr const char* lfoSync   = "lfoSync";
    inline constexpr const char* lfoRate   = "lfoRate";
    inline constexpr const char* lfoDiv    = "lfoDiv";
    inline constexpr const char* lfoPhase  = "lfoPhase";
    inline constexpr const char* lfoSmooth = "lfoSmooth";
    // envelope
    inline constexpr const char* envAtk    = "envAtk";
    inline constexpr const char* envRel    = "envRel";
    // sequência
    inline constexpr const char* seqOn     = "seqOn";
    inline constexpr const char* seqDiv    = "seqDiv";
    inline constexpr const char* seqGlide  = "seqGlide";
    inline constexpr const char* seqLink   = "seqLink";
    // estéreo / saída
    inline constexpr const char* stereoMod = "stereoMod";
    inline constexpr const char* msMode    = "msMode";
    inline constexpr const char* msTarget  = "msTarget";
    inline constexpr const char* bassOn    = "bassOn";
    inline constexpr const char* bassFreq  = "bassFreq";
    inline constexpr const char* spread    = "spread";
    inline constexpr const char* mix       = "mix";
    inline constexpr const char* output    = "output";
    inline constexpr const char* bypass    = "bypass";
    // v0.2: modo Dual, segundo LFO e Auto Gain
    inline constexpr const char* dual      = "dual";
    inline constexpr const char* cutoffR   = "cutoffR";
    inline constexpr const char* resoR     = "resoR";
    inline constexpr const char* driveR    = "driveR";
    inline constexpr const char* lfoDepth  = "lfoDepth";
    inline constexpr const char* lfoShapeR = "lfoShapeR";
    inline constexpr const char* lfoDivR   = "lfoDivR";
    inline constexpr const char* lfoDepthR = "lfoDepthR";
    inline constexpr const char* autoGain  = "autoGain";
    // v0.3: shelf de AIR na saída
    inline constexpr const char* airGain   = "airGain";
    inline constexpr const char* airFreq   = "airFreq";
    // v0.3: clipper no fim da cadeia
    inline constexpr const char* clipOn    = "clipOn";
    inline constexpr const char* clipMode  = "clipMode";
    inline constexpr const char* clipDelta = "clipDelta";
    inline constexpr const char* seqLen    = "seqLen";

    inline juce::String seqStep (int lane, int step)   { return "seq" + juce::String (lane == 0 ? "L" : "R") + juce::String (step + 1); }

    // matriz: fontes x destinos
    inline const juce::StringArray sources      { "lfo", "env", "seq" };
    inline const juce::StringArray destinations { "cut", "res", "drv", "sat", "mix" };
    inline juce::String modAmount (int src, int dst) { return "m_" + sources[src] + "_" + destinations[dst]; }
}

enum class ModDest { cutoff = 0, reso, drive, sat, mix, count };
enum class ModSource { lfo = 0, env, seq, count };

//==============================================================================
// FIFO simples (um produtor/um consumidor) para o analisador de espectro
class AnalyzerFifo
{
public:
    static constexpr int size = 1 << 14;

    void push (float x) noexcept
    {
        const auto w = writePos.load (std::memory_order_relaxed);
        buffer[(size_t) (w & (size - 1))] = x;
        writePos.store (w + 1, std::memory_order_release);
    }

    // copia as últimas n amostras (n <= size)
    void copyLatest (float* dest, int n) const noexcept
    {
        const auto w = writePos.load (std::memory_order_acquire);
        for (int i = 0; i < n; ++i)
            dest[i] = buffer[(size_t) ((w - (uint64_t) n + (uint64_t) i) & (size - 1))];
    }

private:
    std::array<float, size> buffer {};
    std::atomic<uint64_t> writePos { 0 };
};

//==============================================================================
class BrasaProcessor : public juce::AudioProcessor
{
public:
    BrasaProcessor();
    ~BrasaProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Brasa"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.5; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorParameter* getBypassParameter() const override { return bypassParam; }

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    juce::AudioProcessorValueTreeState apvts;

    // A/B
    void switchAB (int slot);
    int getCurrentSlot() const noexcept { return currentSlot; }

    //== dados para a interface (escritos no áudio, lidos na interface) ==
    std::atomic<int>   uiSeqStep { 0 };
    std::atomic<float> uiLfoPhase { 0.0f };          // fase do LFO (ciclos, canal L)
    std::atomic<float> uiLfoPhaseR { 0.0f };         // fase do LFO do lado R
    std::atomic<float> uiModValue[2][(int) ModDest::count] {};   // valor final de cada destino, por canal
    std::atomic<float> uiCutoffHz[2] { { 1000.0f }, { 1000.0f } };
    std::atomic<bool> uiClipping { false };            // o clipper cortou algo neste bloco
    std::atomic<float> uiHeat { 0.0f };               // nível de saturação efetiva 0..1
    AnalyzerFifo analyzerIn, analyzerOut;
    std::atomic<int> latencySamples { 0 };

private:
    void updateLatency();

    template <typename T>
    T* param (const char* id) { return dynamic_cast<T*> (apvts.getParameter (id)); }

    // ponteiros dos parâmetros (leitura rápida no áudio)
    std::atomic<float>* p (const juce::String& id) { return apvts.getRawParameterValue (id); }

    std::atomic<float> *pType, *pMode, *pCutoff, *pReso, *pDrive, *pGrave, *pSlope,
                       *pSatType, *pTube, *pTape, *pCore, *pSatDrive, *pSatPos,
                       *pLfoShape, *pLfoSync, *pLfoRate, *pLfoDiv, *pLfoPhase, *pLfoSmooth,
                       *pEnvAtk, *pEnvRel, *pSeqOn, *pSeqDiv, *pSeqGlide, *pSeqLink,
                       *pStereoMod, *pMsMode, *pMsTarget, *pBassOn, *pBassFreq,
                       *pSpread, *pMix, *pOutput, *pBypass,
                       *pDual, *pCutoffR, *pResoR, *pDriveR, *pLfoDepth, *pLfoShapeR, *pLfoDivR, *pLfoDepthR, *pAutoGain;
    std::atomic<float>* pSeq[2][8] {};
    std::atomic<float>* pAmt[(int) ModSource::count][(int) ModDest::count] {};
    juce::AudioParameterBool* bypassParam = nullptr;

    // DSP
    static constexpr int osFactorLog2 = 2;           // 4x
    static constexpr int osFactor = 1 << osFactorLog2;
    std::unique_ptr<juce::dsp::Oversampling<float>> oversampling;

    brasa::MultiFilter filters[2];
    brasa::Saturator saturators[2];
    brasa::LinkwitzRiley4 crossovers[2];
    brasa::Lfo lfos[2];
    brasa::EnvelopeFollower envs[2];
    brasa::Glide glides[2];

    double sampleRate = 44100.0;
    int maxBlock = 512;

    // controle por amostra (taxa base)
    juce::HeapBlock<float> ctrl[2][(int) ModDest::count];
    juce::AudioBuffer<float> dryBuffer;
    juce::AudioBuffer<float> dryDelay;
    int dryDelayWrite = 0;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> cutoffSmooth;
    juce::SmoothedValue<float> resoSmooth, driveSmooth, satSmooth, mixSmooth, outSmooth, spreadSmooth;
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Multiplicative> cutoffSmoothR;
    juce::SmoothedValue<float> resoSmoothR, driveSmoothR;
    juce::SmoothedValue<float> airSmooth;          // ganho linear do shelf de AIR
    float airLp[2] {};                             // estado do passa-baixas de 1 polo (TPT)
    float airG = 0.0f;                             // coeficiente prewarped
    float clipU1[2] {};                            // amostra anterior do clipper (anti-aliasing ADAA)
    float agIn = 1.0e-6f, agOut = 1.0e-6f, agGain = 1.0f, agCoef = 0.999f;

    // relógio próprio quando o DAW não está tocando
    double freePpq = 0.0;
    double freeLfoPhase = 0.0;
    float lfoSmoothState[2] {};
    float heatState = 0.0f;

    // A/B
    juce::ValueTree slots[2];
    int currentSlot = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BrasaProcessor)
};
