#pragma once

#include "PluginProcessor.h"
#include "Views.h"

//==============================================================================
// Teclas A/B (comparação de dois ajustes)
class ABKeys : public juce::Component
{
public:
    explicit ABKeys (BrasaProcessor& p) : proc (p) {}
    void paint (juce::Graphics& g) override;
    void mouseDown (const juce::MouseEvent& e) override;

private:
    BrasaProcessor& proc;
};

// Chave de alavanca de bypass com lâmpada piloto
class BypassSwitch : public juce::Component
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
    void setModSource (int s);
    void paintHeader (juce::Graphics&);

    juce::RangedAudioParameter& prm (const char* id) { return *proc.apvts.getParameter (id); }

    BrasaProcessor& proc;
    ui::LookAndFeel lnf;

    juce::Rectangle<int> face, header, filterSec, satSec, modSec, seqSec, outSec;

    // cabeçalho
    ABKeys ab;
    BypassSwitch bypass;

    // VCF
    ui::Segmented filterType, filterMode, cleanSlope;
    ui::CurveView curve;
    ui::Knob cutoff, reso, drive, grave;

    // SAT
    ui::Segmented satType, satPos, tube, tape, core;
    ui::Knob satDrive;
    ui::VuMeter vu;

    // MOD
    ui::Tabs modTabs;
    ui::Segmented lfoShape;
    ui::ModView modView;
    ui::Knob lfoRate, lfoDiv, lfoPhase, lfoSmooth, envAtk, envRel;
    ui::Toggle lfoSync;
    ui::ModMatrix matrix;
    int modSource = 0;

    // SEQ
    ui::Toggle seqOn, seqLink;
    ui::Segmented seqDiv;
    ui::SeqLanes seqLanes;
    ui::Knob seqGlide, seqDepth;

    // OUT
    ui::Knob spread, mix, output, bassFreq;
    ui::Toggle stereoMod, bassOn;
    ui::Segmented msMode, msTarget;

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
