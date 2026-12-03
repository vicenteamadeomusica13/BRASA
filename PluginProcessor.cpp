#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace brasa;

namespace
{
    const juce::StringArray kDivisions { "4 bars", "2 bars", "1 bar", "1/2", "1/4", "1/8", "1/16", "1/32",
                                         "1/4T", "1/8T", "1/16T", "1/4.", "1/8.", "1/16." };

    juce::NormalisableRange<float> skewed (float lo, float hi, float centre)
    {
        juce::NormalisableRange<float> r (lo, hi);
        r.setSkewForCentre (centre);
        return r;
    }

    // Clipper com anti-aliasing por antiderivada (ADAA de 1ª ordem): sem oversampling e sem latência.
    // Soft: linear até o joelho e depois curva suave até o teto. Hard: corte reto no teto.
    constexpr float kClipKnee = 0.6f;

    inline float logCosh (float x)
    {
        const float a = std::abs (x);
        return a + std::log1p (std::exp (-2.0f * a)) - 0.69314718f;
    }
    inline float clipF (float u, bool hard)
    {
        const float a = std::abs (u), s = u < 0.0f ? -1.0f : 1.0f;
        if (hard) return s * std::min (a, 1.0f);
        if (a <= kClipKnee) return u;
        const float r = 1.0f - kClipKnee;
        return s * (kClipKnee + r * std::tanh ((a - kClipKnee) / r));
    }
    inline float clipAD (float u, bool hard)       // antiderivada de clipF
    {
        const float a = std::abs (u);
        if (hard) return a <= 1.0f ? 0.5f * u * u : a - 0.5f;
        if (a <= kClipKnee) return 0.5f * u * u;
        const float r = 1.0f - kClipKnee;
        return 0.5f * kClipKnee * kClipKnee + kClipKnee * (a - kClipKnee) + r * r * logCosh ((a - kClipKnee) / r);
    }

    juce::String hzText (float v, int)
    {
        return v >= 1000.0f ? juce::String (v / 1000.0f, 2) + " kHz" : juce::String (juce::roundToInt (v)) + " Hz";
    }

    // escala de cada destino da matriz (quantidade 1.0 = isto)
    constexpr float kCutOct  = 4.0f;    // oitavas
    constexpr float kResAmt  = 1.0f;    // 0..1
    constexpr float kDrvDb   = 24.0f;   // dB
    constexpr float kSatDb   = 24.0f;   // dB
    constexpr float kMixAmt  = 1.0f;    // 0..1
}

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout BrasaProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    auto addFloat = [&layout] (const String& id, const String& name, NormalisableRange<float> range, float def,
                               const String& label = {},
                               std::function<String (float, int)> toText = nullptr)
    {
        auto attrs = AudioParameterFloatAttributes().withLabel (label);
        if (toText != nullptr)
            attrs = attrs.withStringFromValueFunction (std::move (toText));
        layout.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, range, def, attrs));
    };
    auto addChoice = [&layout] (const String& id, const String& name, const StringArray& items, int def)
    {
        layout.add (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, items, def));
    };
    auto addBool = [&layout] (const String& id, const String& name, bool def)
    {
        layout.add (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, def));
    };

    // Filtro
    addChoice (IDs::type, "Filter", { "Rubber", "Ladder", "Scream", "Cream", "Clean" }, 1);
    addChoice (IDs::mode, "Mode", { "LP", "BP", "HP" }, 0);
    addFloat  (IDs::cutoff, "Cutoff", skewed (20.0f, 20000.0f, 1000.0f), 20000.0f, "Hz", hzText);
    addFloat  (IDs::reso, "Resonance", { 0.0f, 1.0f }, 0.0f, "",
               [] (float v, int) { return String (roundToInt (v * 100.0f)) + " %"; });
    addFloat  (IDs::drive, "Drive", { 0.0f, 24.0f }, 0.0f, "dB",
               [] (float v, int) { return "+" + String (v, 1) + " dB"; });
    addFloat  (IDs::grave, "Body", { 0.0f, 1.0f }, 1.0f, "",
               [] (float v, int) { return String (roundToInt (v * 100.0f)) + " %"; });
    addChoice (IDs::slope, "Clean slope", { "6 dB", "12 dB" }, 1);

    // Saturação
    addChoice (IDs::satType, "Saturation", { "Off", "Tape", "Tube", "Iron" }, 0);
    addChoice (IDs::tube, "Tube", { "12AX7", "12AT7", "12AU7", "EF86", "VF14", "6386", "EL34", "6L6", "KT88" }, 0);
    addChoice (IDs::tape, "Tape speed", { "7.5 ips", "15 ips", "30 ips" }, 1);
    addChoice (IDs::core, "Iron style", { "Brit", "US", "Vintage", "German" }, 0);
    addFloat  (IDs::satDrive, "Saturation drive", { 0.0f, 24.0f }, 6.0f, "dB",
               [] (float v, int) { return "+" + String (v, 1) + " dB"; });
    addChoice (IDs::satPos, "Saturation position", { "Pre", "Post" }, 0);

    // LFO
    addChoice (IDs::lfoShape, "LFO shape", { "Sine", "Triangle", "Saw", "Square", "Random" }, 0);
    addBool   (IDs::lfoSync, "LFO sync", true);
    addFloat  (IDs::lfoRate, "LFO rate", skewed (0.01f, 20.0f, 1.0f), 1.0f, "Hz",
               [] (float v, int) { return String (v, v < 1.0f ? 2 : 1) + " Hz"; });
    addChoice (IDs::lfoDiv, "LFO division", kDivisions, 5);
    addFloat  (IDs::lfoPhase, "LFO phase L/R", { 0.0f, 180.0f }, 90.0f, juce::String::fromUTF8 ("°"),
               [] (float v, int) { return String (roundToInt (v)) + juce::String::fromUTF8 ("°"); });
    addFloat  (IDs::lfoSmooth, "LFO smooth", { 0.0f, 1.0f }, 0.0f, "",
               [] (float v, int) { return String (roundToInt (v * 100.0f)) + " %"; });

    // Envelope
    addFloat  (IDs::envAtk, "Envelope attack", skewed (0.1f, 200.0f, 10.0f), 5.0f, "ms",
               [] (float v, int) { return String (v, v < 10.0f ? 1 : 0) + " ms"; });
    addFloat  (IDs::envRel, "Envelope release", skewed (5.0f, 2000.0f, 150.0f), 150.0f, "ms",
               [] (float v, int) { return String (roundToInt (v)) + " ms"; });

    // Sequência
    addBool   (IDs::seqOn, "Seq on", false);
    addChoice (IDs::seqDiv, "Seq division", kDivisions, 6);
    addFloat  (IDs::seqGlide, "Seq glide", { 0.0f, 500.0f }, 0.0f, "ms",
               [] (float v, int) { return String (roundToInt (v)) + " ms"; });
    addBool   (IDs::seqLink, "Seq L/R linked", true);
    for (int lane = 0; lane < 2; ++lane)
        for (int s = 0; s < 8; ++s)
            addFloat (IDs::seqStep (lane, s), "Step " + String (lane == 0 ? "L" : "R") + String (s + 1),
                      { -1.0f, 1.0f }, 0.0f);

    // Matriz de modulação
    const StringArray srcNames { "LFO", "Envelope", "Seq" };
    const StringArray dstNames { "Cutoff", "Resonance", "Drive", "Saturation", "Mix" };
    for (int s = 0; s < (int) ModSource::count; ++s)
        for (int d = 0; d < (int) ModDest::count; ++d)
            addFloat (IDs::modAmount (s, d), srcNames[s] + " > " + dstNames[d], { -1.0f, 1.0f }, 0.0f, {},
                      [d] (float v, int)
                      {
                          const String sign = v >= 0.0f ? "+" : "-";
                          const float a = std::abs (v);
                          if (d == 0)           return sign + String (a * 4.0f, 2) + " oct";
                          if (d == 2 || d == 3) return sign + String (a * 24.0f, 1) + " dB";
                          return sign + String (roundToInt (a * 100.0f)) + " %";
                      });

    // Estéreo, grave e saída
    addBool   (IDs::stereoMod, "Stereo mod", false);
    addChoice (IDs::msMode, "Stereo", { "L/R", "Mid/Side" }, 0);
    addChoice (IDs::msTarget, "Process", { "Both", "Mid only", "Side only" }, 0);
    addBool   (IDs::bassOn, "Bass lock", false);
    addFloat  (IDs::bassFreq, "Bass lock freq", skewed (20.0f, 300.0f, 100.0f), 100.0f, "Hz", hzText);
    addFloat  (IDs::spread, "Spread", { 0.0f, 2.0f }, 0.0f, "oct",
               [] (float v, int) { return String (v, 2) + " oct"; });
    addFloat  (IDs::mix, "Mix", { 0.0f, 1.0f }, 1.0f, "",
               [] (float v, int) { return String (roundToInt (v * 100.0f)) + " %"; });
    addFloat  (IDs::output, "Output", { -24.0f, 12.0f }, 0.0f, "dB",
               [] (float v, int) { return (v >= 0 ? "+" : "") + String (v, 1) + " dB"; });
    addBool   (IDs::bypass, "Bypass", false);

    // v0.2
    addBool   (IDs::dual, "Dual", false);
    addFloat  (IDs::cutoffR, "Cutoff R", skewed (20.0f, 20000.0f, 1000.0f), 20000.0f, "Hz", hzText);
    addFloat  (IDs::resoR, "Resonance R", { 0.0f, 1.0f }, 0.0f, "",
               [] (float v, int) { return String (roundToInt (v * 100.0f)) + " %"; });
    addFloat  (IDs::driveR, "Drive R", { 0.0f, 24.0f }, 0.0f, "dB",
               [] (float v, int) { return "+" + String (v, 1) + " dB"; });
    auto octText = [] (float v, int) { return (v >= 0 ? "+" : "-") + String (std::abs (v), 1) + " oct"; };
    addFloat  (IDs::lfoDepth, "LFO depth", { -4.0f, 4.0f }, 0.0f, "oct", octText);
    addChoice (IDs::lfoShapeR, "LFO R shape", { "Sine", "Triangle", "Saw", "Square", "Random" }, 0);
    addChoice (IDs::lfoDivR, "LFO R division", kDivisions, 5);
    addFloat  (IDs::lfoDepthR, "LFO R depth", { -4.0f, 4.0f }, 0.0f, "oct", octText);
    addBool   (IDs::autoGain, "Auto Gain", false);
    addFloat  (IDs::airGain, "Air", { -12.0f, 12.0f }, 0.0f, "dB",
               [] (float v, int) { return (v >= 0 ? "+" : "") + String (v, 1) + " dB"; });
    addChoice (IDs::airFreq, "Air freq", { "2.5 kHz", "5 kHz", "10 kHz", "20 kHz" }, 2);
    addBool   (IDs::clipOn, "Clipper", false);
    addChoice (IDs::clipMode, "Clipper mode", { "Soft", "Hard" }, 0);
    addBool   (IDs::clipDelta, "Clipper delta", false);
    addFloat  (IDs::seqLen, "Seq length", { 1.0f, 8.0f, 1.0f }, 8.0f, "",
               [] (float v, int) { return String (roundToInt (v)) + (roundToInt (v) == 1 ? " step" : " steps"); });

    return layout;
}

//==============================================================================
BrasaProcessor::BrasaProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input", juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "Brasa", createLayout())
{
    pType = p (IDs::type);         pMode = p (IDs::mode);        pCutoff = p (IDs::cutoff);
    pReso = p (IDs::reso);         pDrive = p (IDs::drive);      pGrave = p (IDs::grave);
    pSlope = p (IDs::slope);
    pSatType = p (IDs::satType);   pTube = p (IDs::tube);        pTape = p (IDs::tape);
    pCore = p (IDs::core);         pSatDrive = p (IDs::satDrive); pSatPos = p (IDs::satPos);
    pLfoShape = p (IDs::lfoShape); pLfoSync = p (IDs::lfoSync);  pLfoRate = p (IDs::lfoRate);
    pLfoDiv = p (IDs::lfoDiv);     pLfoPhase = p (IDs::lfoPhase); pLfoSmooth = p (IDs::lfoSmooth);
    pEnvAtk = p (IDs::envAtk);     pEnvRel = p (IDs::envRel);
    pSeqOn = p (IDs::seqOn);       pSeqDiv = p (IDs::seqDiv);    pSeqGlide = p (IDs::seqGlide);
    pSeqLink = p (IDs::seqLink);
    pStereoMod = p (IDs::stereoMod); pMsMode = p (IDs::msMode);  pMsTarget = p (IDs::msTarget);
    pBassOn = p (IDs::bassOn);     pBassFreq = p (IDs::bassFreq);
    pSpread = p (IDs::spread);     pMix = p (IDs::mix);          pOutput = p (IDs::output);
    pBypass = p (IDs::bypass);
    pDual = p (IDs::dual);         pCutoffR = p (IDs::cutoffR);  pResoR = p (IDs::resoR);
    pDriveR = p (IDs::driveR);     pLfoDepth = p (IDs::lfoDepth); pLfoShapeR = p (IDs::lfoShapeR);
    pLfoDivR = p (IDs::lfoDivR);   pLfoDepthR = p (IDs::lfoDepthR); pAutoGain = p (IDs::autoGain);

    for (int lane = 0; lane < 2; ++lane)
        for (int s = 0; s < 8; ++s)
            pSeq[lane][s] = p (IDs::seqStep (lane, s));

    for (int s = 0; s < (int) ModSource::count; ++s)
        for (int d = 0; d < (int) ModDest::count; ++d)
            pAmt[s][d] = p (IDs::modAmount (s, d));

    bypassParam = dynamic_cast<juce::AudioParameterBool*> (apvts.getParameter (IDs::bypass));
}

bool BrasaProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainInputChannelSet() == out;
}

//==============================================================================
void BrasaProcessor::prepareToPlay (double sr, int samplesPerBlock)
{
    sampleRate = sr;
    maxBlock = juce::jmax (1, samplesPerBlock);

    // sobreamostragem 4x com FIR de fase linear: a latência é um atraso puro, sem desvio de fase
    oversampling = std::make_unique<juce::dsp::Oversampling<float>> (
        2, osFactorLog2, juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true);
    oversampling->initProcessing ((size_t) maxBlock);

    const double osRate = sr * osFactor;
    for (int ch = 0; ch < 2; ++ch)
    {
        filters[ch].prepare (osRate);
        saturators[ch].prepare (osRate);
        crossovers[ch].prepare (osRate);
        envs[ch].prepare (sr);
        glides[ch].prepare (sr);
        for (int d = 0; d < (int) ModDest::count; ++d)
            ctrl[ch][d].allocate ((size_t) maxBlock, true);
        lfoSmoothState[ch] = 0.0f;
    }

    dryBuffer.setSize (2, maxBlock);
    updateLatency();

    cutoffSmooth.reset (sr, 0.03);  cutoffSmooth.setCurrentAndTargetValue (pCutoff->load());
    resoSmooth.reset (sr, 0.03);    resoSmooth.setCurrentAndTargetValue (pReso->load());
    driveSmooth.reset (sr, 0.03);   driveSmooth.setCurrentAndTargetValue (pDrive->load());
    satSmooth.reset (sr, 0.03);     satSmooth.setCurrentAndTargetValue (pSatDrive->load());
    mixSmooth.reset (sr, 0.03);     mixSmooth.setCurrentAndTargetValue (pMix->load());
    outSmooth.reset (sr, 0.03);     outSmooth.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (pOutput->load()));
    airSmooth.reset (sr, 0.03);
    airSmooth.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (apvts.getRawParameterValue (IDs::airGain)->load()));
    airLp[0] = airLp[1] = 0.0f;
    clipU1[0] = clipU1[1] = 0.0f;
    spreadSmooth.reset (sr, 0.05);  spreadSmooth.setCurrentAndTargetValue (pSpread->load());
    cutoffSmoothR.reset (sr, 0.03); cutoffSmoothR.setCurrentAndTargetValue (pCutoffR->load());
    resoSmoothR.reset (sr, 0.03);   resoSmoothR.setCurrentAndTargetValue (pResoR->load());
    driveSmoothR.reset (sr, 0.03);  driveSmoothR.setCurrentAndTargetValue (pDriveR->load());
    agIn = agOut = 1.0e-6f; agGain = 1.0f;
    agCoef = (float) std::exp (-(double) maxBlock / (0.3 * sr));   // janela de ~300 ms (atualiza por bloco)

    freePpq = 0.0;
    freeLfoPhase = 0.0;
}

void BrasaProcessor::updateLatency()
{
    const int lat = oversampling != nullptr ? juce::roundToInt (oversampling->getLatencyInSamples()) : 0;
    latencySamples.store (lat);
    setLatencySamples (lat);

    dryDelay.setSize (2, lat + 1);
    dryDelay.clear();
    dryDelayWrite = 0;
}

//==============================================================================
void BrasaProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numCh = juce::jmin (2, getTotalNumOutputChannels(), buffer.getNumChannels());
    for (int ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear (ch, 0, buffer.getNumSamples());
    if (numCh == 0 || oversampling == nullptr)
        return;

    const bool stereo = numCh == 2;

    //== tempo do DAW ==
    double bpm = 120.0, hostPpq = 0.0;
    bool playing = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
        {
            if (auto b = pos->getBpm()) bpm = *b;
            if (auto q = pos->getPpqPosition()) hostPpq = *q;
            playing = pos->getIsPlaying();
        }
    const double ppqPerSample = bpm / 60.0 / sampleRate;

    //== leitura dos parâmetros ==
    const auto ftype   = (FilterType) juce::roundToInt (pType->load());
    const auto fmode   = (FilterMode) juce::roundToInt (pMode->load());
    const float grave  = pGrave->load();
    const auto satType = (SatType) juce::roundToInt (pSatType->load());
    const bool satPre  = juce::roundToInt (pSatPos->load()) == 0;
    const bool lfoSync = pLfoSync->load() > 0.5f;
    const double lfoBeats = divisionToBeats (juce::roundToInt (pLfoDiv->load()));
    const float lfoRate = pLfoRate->load();
    const float lfoPhaseOff = pLfoPhase->load() / 360.0f;
    const float lfoSmooth = pLfoSmooth->load();
    const bool seqOn   = pSeqOn->load() > 0.5f;
    const double seqBeats = divisionToBeats (juce::roundToInt (pSeqDiv->load()));
    const double seqLen = (double) juce::jlimit (1, 8, juce::roundToInt (apvts.getRawParameterValue (IDs::seqLen)->load()));
    const bool dual    = stereo && pDual->load() > 0.5f;
    const bool midSide = dual && juce::roundToInt (pMsMode->load()) == 1;
    const bool autoGain = pAutoGain->load() > 0.5f;
    const double lfoBeatsR = divisionToBeats (juce::roundToInt (pLfoDivR->load()));
    const float lfoDepth[2] = { pLfoDepth->load(), dual ? pLfoDepthR->load() : pLfoDepth->load() };
    const bool bassOn  = pBassOn->load() > 0.5f;
    const bool bypassed = pBypass->load() > 0.5f;

    lfos[0].setShape ((LfoShape) juce::roundToInt (pLfoShape->load()));
    lfos[1].setShape ((LfoShape) juce::roundToInt ((dual ? pLfoShapeR : pLfoShape)->load()));
    for (int ch = 0; ch < 2; ++ch)
    {
        filters[ch].setType (ftype);
        filters[ch].setCleanSlope12 (juce::roundToInt (pSlope->load()) == 1);
        saturators[ch].setType (satType);
        saturators[ch].setTubeModel ((TubeModel) juce::roundToInt (pTube->load()));
        saturators[ch].setTapeSpeed ((TapeSpeed) juce::roundToInt (pTape->load()));
        saturators[ch].setCore ((TransformerCore) juce::roundToInt (pCore->load()));
        saturators[ch].update();
        crossovers[ch].setFrequency (pBassFreq->load());
        envs[ch].setTimes (pEnvAtk->load(), pEnvRel->load());
        glides[ch].setTimeMs (pSeqGlide->load());
    }

    float amt[(int) ModSource::count][(int) ModDest::count];
    for (int s = 0; s < (int) ModSource::count; ++s)
        for (int d = 0; d < (int) ModDest::count; ++d)
            amt[s][d] = pAmt[s][d]->load();

    float seqVals[2][8];
    for (int lane = 0; lane < 2; ++lane)
        for (int s = 0; s < 8; ++s)
            seqVals[lane][s] = pSeq[lane][s]->load();

    cutoffSmooth.setTargetValue (pCutoff->load());
    resoSmooth.setTargetValue (pReso->load());
    driveSmooth.setTargetValue (pDrive->load());
    satSmooth.setTargetValue (pSatDrive->load());
    mixSmooth.setTargetValue (pMix->load());
    outSmooth.setTargetValue (juce::Decibels::decibelsToGain (pOutput->load()));
    airSmooth.setTargetValue (juce::Decibels::decibelsToGain (apvts.getRawParameterValue (IDs::airGain)->load()));
    {
        static const float airHz[] = { 2500.0f, 5000.0f, 10000.0f, 20000.0f };
        const int fi = juce::jlimit (0, 3, juce::roundToInt (apvts.getRawParameterValue (IDs::airFreq)->load()));
        const double fc = std::min ((double) airHz[fi], getSampleRate() * 0.45);
        airG = (float) std::tan (juce::MathConstants<double>::pi * fc / getSampleRate());
    }
    cutoffSmoothR.setTargetValue (pCutoffR->load());
    resoSmoothR.setTargetValue (pResoR->load());
    driveSmoothR.setTargetValue (pDriveR->load());

    const int total = buffer.getNumSamples();
    const int lat = dryDelay.getNumSamples() - 1;

    for (int start = 0; start < total; start += maxBlock)
    {
        const int n = juce::jmin (maxBlock, total - start);
        juce::AudioBuffer<float> sub (buffer.getArrayOfWritePointers(), numCh, start, n);

        // cópia seca (para mix e envelope)
        for (int ch = 0; ch < numCh; ++ch)
            dryBuffer.copyFrom (ch, 0, sub, ch, 0, n);

        //== modulação na taxa base ==
        for (int i = 0; i < n; ++i)
        {
            const double ppq = playing ? hostPpq + (start + i) * ppqPerSample : freePpq;
            freePpq += ppqPerSample;

            // fase dos LFOs: no tempo do DAW (sincronizado) ou livre
            double phase[2];
            if (lfoSync)
            {
                phase[0] = ppq / lfoBeats;
                phase[1] = dual ? ppq / lfoBeatsR : phase[0] + lfoPhaseOff;
            }
            else
            {
                freeLfoPhase += lfoRate / sampleRate;
                phase[0] = freeLfoPhase;
                phase[1] = freeLfoPhase + lfoPhaseOff;
            }

            int step = 0;
            if (seqOn)
            {
                const double s = std::floor (ppq / seqBeats);
                step = (int) (s - seqLen * std::floor (s / seqLen));   // volta ao passo 1 depois do último
            }

            const float baseCut[2]   = { cutoffSmooth.getNextValue(), cutoffSmoothR.getNextValue() };
            const float baseRes[2]   = { resoSmooth.getNextValue(),   resoSmoothR.getNextValue() };
            const float baseDrive[2] = { driveSmooth.getNextValue(),  driveSmoothR.getNextValue() };
            const float baseSat      = satSmooth.getNextValue();
            const float baseMix      = mixSmooth.getNextValue();

            for (int ch = 0; ch < numCh; ++ch)
            {
                const int side = dual ? ch : 0;      // LINK: os dois lados seguem os ajustes do L

                float l = lfos[side].valueAt (phase[ch], side);
                if (lfoSmooth > 0.001f)
                {
                    const double periodSec = lfoSync ? lfoBeats * 60.0 / bpm : 1.0 / juce::jmax (0.01f, lfoRate);
                    const double tau = lfoSmooth * 0.25 * periodSec;
                    const float a = (float) std::exp (-1.0 / (tau * sampleRate));
                    lfoSmoothState[ch] = a * lfoSmoothState[ch] + (1.0f - a) * l;
                    l = lfoSmoothState[ch];
                }
                else
                    lfoSmoothState[ch] = l;

                float sq = 0.0f;
                if (seqOn)
                    sq = glides[ch].process (seqVals[dual ? ch : 0][step]);

                const float e = envs[ch].process (dryBuffer.getSample (ch, i));

                // v0.2: só a sequência modula (o cutoff); a matriz antiga (LFO/ENV) não tem mais efeito
                juce::ignoreUnused (e);
                float sum[(int) ModDest::count] {};
                sum[(int) ModDest::cutoff] = sq * amt[2][(int) ModDest::cutoff];

                const float cutOct = l * lfoDepth[ch] + sum[(int) ModDest::cutoff] * kCutOct;
                // com o cutoff no máximo o filtro "abre de vez" (vai além de 20 kHz), para não escurecer o som
                const float open = juce::jlimit (0.0f, 1.0f, (baseCut[side] - 16000.0f) / 4000.0f);
                const float cut = juce::jlimit (20.0f, 20000.0f + 60000.0f * open,
                                                baseCut[side] * std::exp2 (cutOct) * (1.0f + 3.0f * open));

                ctrl[ch][(int) ModDest::cutoff][i] = cut;
                ctrl[ch][(int) ModDest::reso][i]   = juce::jlimit (0.0f, 1.0f, baseRes[side] + sum[(int) ModDest::reso] * kResAmt);
                ctrl[ch][(int) ModDest::drive][i]  = juce::jlimit (0.0f, 36.0f, baseDrive[side] + sum[(int) ModDest::drive] * kDrvDb);
                ctrl[ch][(int) ModDest::sat][i]    = juce::jlimit (0.0f, 36.0f, baseSat + sum[(int) ModDest::sat] * kSatDb);
                ctrl[ch][(int) ModDest::mix][i]    = juce::jlimit (0.0f, 1.0f, baseMix + sum[(int) ModDest::mix] * kMixAmt);
            }

            if (i == n - 1)
            {
                uiSeqStep.store (step);
                uiLfoPhase.store ((float) (phase[0] - std::floor (phase[0])));
                uiLfoPhaseR.store ((float) (phase[1] - std::floor (phase[1])));
            }
        }

        //== Mid/Side ==
        if (midSide)
        {
            auto* l = sub.getWritePointer (0);
            auto* r = sub.getWritePointer (1);
            for (int i = 0; i < n; ++i)
            {
                const float m = 0.5f * (l[i] + r[i]), s = 0.5f * (l[i] - r[i]);
                l[i] = m; r[i] = s;
            }
        }

        //== processamento sobreamostrado ==
        if (! bypassed)
        {
            juce::dsp::AudioBlock<float> block (sub);
            auto osBlock = oversampling->processSamplesUp (block);
            const int osN = (int) osBlock.getNumSamples();

            float heatAcc = 0.0f;
            double colIn = 0.0, colOut = 0.0;     // energia antes/depois da saturação (para o Auto Gain)
            for (int ch = 0; ch < numCh; ++ch)
            {
                // em Mid/Side, o canal fora do alvo passa direto (já atrasado igual pela sobreamostragem)
                auto* x = osBlock.getChannelPointer ((size_t) ch);
                auto& flt = filters[ch];
                auto& sat = saturators[ch];
                auto& xo  = crossovers[ch];
                float driveGain = 1.0f, makeup = 1.0f;

                for (int j = 0; j < osN; ++j)
                {
                    const int i = j >> osFactorLog2;
                    if ((j & (osFactor - 1)) == 0)
                    {
                        flt.setParams (ctrl[ch][(int) ModDest::cutoff][i], ctrl[ch][(int) ModDest::reso][i], fmode, grave);
                        sat.setDriveDb (ctrl[ch][(int) ModDest::sat][i]);
                        driveGain = juce::Decibels::decibelsToGain (ctrl[ch][(int) ModDest::drive][i]);
                        makeup = 1.0f / std::sqrt (driveGain);
                    }

                    float in = x[j], low = 0.0f;
                    if (bassOn)
                    {
                        float high;
                        xo.process (in, low, high);
                        in = high;
                    }

                    float v = in * driveGain;
                    if (satPre)  { const float a = v; v = sat.process (v); colIn += a * a; colOut += v * v; }
                    v = flt.process (v) * makeup;
                    if (! satPre) { const float a = v; v = sat.process (v); colIn += a * a; colOut += v * v; }

                    x[j] = v + low;
                }

                if (satType != SatType::off)
                    heatAcc += ctrl[ch][(int) ModDest::sat][n - 1] / 24.0f;
            }

            oversampling->processSamplesDown (block);
            // inclui o drive do filtro: o makeup já compensa parte; o resto entra aqui
            if (satType != SatType::off && colIn > 1.0e-12 && colOut > 1.0e-12)
            {
                agIn  = agCoef * agIn  + (1.0f - agCoef) * (float) colIn;
                agOut = agCoef * agOut + (1.0f - agCoef) * (float) colOut;
            }
            heatState = 0.8f * heatState + 0.2f * juce::jlimit (0.0f, 1.0f, heatAcc / (float) numCh);
            uiHeat.store (satType != SatType::off ? heatState : 0.0f);
        }

        //== volta de Mid/Side ==
        if (midSide)
        {
            auto* m = sub.getWritePointer (0);
            auto* s = sub.getWritePointer (1);
            for (int i = 0; i < n; ++i)
            {
                const float l = m[i] + s[i], r = m[i] - s[i];
                m[i] = l; s[i] = r;
            }
        }

        const bool clipOn = apvts.getRawParameterValue (IDs::clipOn)->load() > 0.5f;
        const bool clipHard = apvts.getRawParameterValue (IDs::clipMode)->load() > 0.5f;
        const bool clipDelta = clipOn && apvts.getRawParameterValue (IDs::clipDelta)->load() > 0.5f;
        constexpr float clipCeil = 0.966f;             // teto em -0.3 dBFS
        bool clipped = false;

        //== mix com o seco atrasado (alinhado à latência) + saída ==
        const int delaySize = lat + 1;
        for (int i = 0; i < n; ++i)
        {
            const int w = dryDelayWrite;
            const int rIdx = (w - lat + delaySize) % delaySize;
            const float outGain = outSmooth.getNextValue();
            const float air = airSmooth.getNextValue();   // ganho do shelf em alta frequência
            float monoIn = 0.0f, monoOut = 0.0f;

            for (int ch = 0; ch < numCh; ++ch)
            {
                dryDelay.setSample (ch, w, dryBuffer.getSample (ch, i));
                const float dry = dryDelay.getSample (ch, rIdx);
                float out;
                if (bypassed)
                    out = dry;
                else
                {
                    const float m = ctrl[ch][(int) ModDest::mix][i];
                    const float wet = sub.getSample (ch, i);
                    out = dry * (1.0f - m) + wet * agGain * m;
                    // AIR: shelf de 1ª ordem, largo e suave (out + (A-1)·passa-altas)
                    const float v = (out - airLp[ch & 1]) * airG / (1.0f + airG);
                    const float lp = v + airLp[ch & 1];
                    airLp[ch & 1] = lp + v;
                    out = (out + (air - 1.0f) * (out - lp)) * outGain;

                    // CLIPPER: segura os picos no teto, sem aliasing audível
                    if (clipOn)
                    {
                        const float u = out / clipCeil, u1 = clipU1[ch & 1];
                        const float d = u - u1;
                        const float y = std::abs (d) > 1.0e-4f ? (clipAD (u, clipHard) - clipAD (u1, clipHard)) / d
                                                              : clipF (0.5f * (u + u1), clipHard);
                        clipU1[ch & 1] = u;
                        if (std::abs (u) > (clipHard ? 1.0f : kClipKnee)) clipped = true;
                        // DELTA: só o que o clipper tirou. A referência linear tem o mesmo meio-sample
                        // de atraso do ADAA, então abaixo do teto o delta é silêncio exato.
                        out = clipDelta ? (0.5f * (u + u1) - y) * clipCeil : y * clipCeil;
                    }
                }
                sub.setSample (ch, i, out);
                monoIn += dry;
                monoOut += out;
            }
            dryDelayWrite = (w + 1) % delaySize;

            // Auto Gain: iguala o volume do processado ao da entrada (limite de ±18 dB, movimento lento)
            {
                float target = 1.0f;
                if (autoGain && ! bypassed && satType != SatType::off && agOut > 1.0e-12f && agIn > 1.0e-12f)
                    target = juce::jlimit (0.25f, 4.0f, std::sqrt (agIn / agOut));
                agGain += (target - agGain) * 0.0005f;
            }

            analyzerIn.push (monoIn / (float) numCh);
            analyzerOut.push (monoOut / (float) numCh);
        }

        if (clipped) uiClipping.store (true);

        for (int ch = 0; ch < numCh; ++ch)
        {
            for (int d = 0; d < (int) ModDest::count; ++d)
                uiModValue[ch][d].store (ctrl[ch][d][n - 1]);
            uiCutoffHz[ch].store (ctrl[ch][(int) ModDest::cutoff][n - 1]);
        }
        if (numCh == 1)
        {
            for (int d = 0; d < (int) ModDest::count; ++d)
                uiModValue[1][d].store (ctrl[0][d][n - 1]);
            uiCutoffHz[1].store (ctrl[0][(int) ModDest::cutoff][n - 1]);
        }
    }
}

//==============================================================================
void BrasaProcessor::switchAB (int slot)
{
    if (slot == currentSlot || slot < 0 || slot > 1)
        return;

    slots[currentSlot] = apvts.copyState();
    if (slots[slot].isValid())
        apvts.replaceState (slots[slot].createCopy());
    currentSlot = slot;
}

void BrasaProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void BrasaProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* BrasaProcessor::createEditor()
{
    return new BrasaEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new BrasaProcessor();
}
