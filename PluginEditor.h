#pragma once

#include "PluginProcessor.h"
#include "Views.h"

//==============================================================================
// Teclas A/B (comparação de dois ajustes)
class ABKeys : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit ABKeys (BrasaProcessor& p) : proc (p) {}
    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override;

private:
    BrasaProcessor& proc;
};

// Chave de alavanca de bypass com lâmpada piloto
class BypassSwitch : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit BypassSwitch (juce::RangedAudioParameter& p)
        : attachment (p, [this] (float v) { bypassed = v > 0.5f; repaint(); }, nullptr)
    {
        attachment.sendInitialUpdate();
        setTitle ("Bypass");
    }

    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent&) override { attachment.setValueAsCompleteGesture (bypassed ? 0.0f : 1.0f); }

private:
    bool bypassed = false;
    juce::ParameterAttachment attachment;
};

//==============================================================================
// Todo o conteúdo em 1280 x 800; o editor só escala
class BrasaContent : public juce::Component, private juce::Timer
{
public:
    explicit BrasaContent (BrasaProcessor&);
    ~BrasaContent() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void updateVisibility();
    void updateModRings();
    void setupTooltips();
    void paintHeader (juce::Graphics&);

    juce::RangedAudioParameter& prm (const char* id) { return *proc.apvts.getParameter (id); }

    BrasaProcessor& proc;
    ui::LookAndFeel lnf;
    std::unique_ptr<juce::TooltipWindow> tooltips;

    juce::Rectangle<int> face, header, filterSec, satSec, lfoSec, seqSec, outSec, stereoBar;
    int editSide = 0;     // 0 = L, 1 = R (só no modo DUAL)

    // cabeçalho
    ui::Toggle autoGain;
    ABKeys ab;
    BypassSwitch bypass;

    // VCF
    ui::Segmented filterType, filterMode, cleanSlope, linkMode, msMode;
    ui::Tabs sideTabs;
    ui::CurveView curve;
    ui::Knob cutoff, reso, drive, cutoffR, resoR, driveR, grave;

    // SAT
    ui::Segmented satType, satPos, tube, tubePower, tape, core;
    ui::Knob satDrive;
    ui::TubeGlow tubeGlow;

    // LFO (um por lado)
    ui::LfoMini lfoViewL, lfoViewR;
    ui::Knob lfoDivL, lfoDepthL, lfoDivR, lfoDepthR;
    ui::Segmented lfoShapeL, lfoShapeR;

    // SEQ
    ui::Toggle seqOn;
    ui::Segmented seqDiv;
    ui::SeqLanes seqLanes;
    ui::Knob seqGlide, seqDepth, seqLen;

    // OUT
    ui::Knob mix, air, output, bassFreq;
    ui::Segmented airFreq;
    ui::Toggle bassOn, clipOn, clipDelta;
    ui::Segmented clipMode;
    float clipLamp = 0.0f;   // lâmpada de clip (decai devagar)

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BrasaContent)
};

//==============================================================================
class BrasaEditor : public juce::AudioProcessorEditor
{
public:
    explicit BrasaEditor (BrasaProcessor&);
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (ui::col::bg); }

    static constexpr int baseW = 1280, baseH = 800;

private:
    BrasaContent content;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (BrasaEditor)
};
