#include "PluginEditor.h"

using namespace ui;

namespace
{
    const char* satDescriptions[4][9] = {
        { "No saturation" },
        { "Tape 7.5 ips · fat low end, soft top", "Tape 15 ips · the classic studio balance", "Tape 30 ips · open, tight punch" },
        { "12AX7 · high-gain preamp triode, even harmonics", "12AT7 · medium-gain triode, clean and smooth",
          "12AU7 · low-gain triode (Pultec), almost clean", "EF86 · preamp pentode, bright and present",
          "VF14 · the U47 tube, fat and velvety", "6386 · variable-mu (Fairchild 670), soft and progressive",
          "EL34 · British power pentode, aggressive mids", "6L6 · American power pentode, round with headroom",
          "KT88 · big power tetrode, firm low end" },
        { "Brit · Marinair/Carnhill style (Neve), fat lows, warm mids", "US · Jensen style, fast, clean and open",
          "Vintage · UTC style (Pultec, LA-2A), soft and round", "German · Haufe style, firm and articulate" }
    };

    void paintWood (juce::Graphics& g, juce::Rectangle<float> r, bool left)
    {
        juce::Graphics::ScopedSaveState s (g);
        juce::Path clip;
        clip.addRoundedRectangle (r.getX(), r.getY(), r.getWidth(), r.getHeight(), 6.0f, 6.0f, left, ! left, left, ! left);
        g.reduceClipRegion (clip);
        g.setColour (juce::Colour (0xff5b3621));
        g.fillRect (r);
        juce::Random rng (left ? 7 : 11);
        for (float y = r.getY(); y < r.getBottom(); y += 2.0f)
        {
            const float t = rng.nextFloat();
            const auto c = t < 0.33f ? juce::Colour (0xff6c4128) : t < 0.66f ? juce::Colour (0xff51301d) : juce::Colour (0xff62391f);
            g.setColour (c.withAlpha (0.55f));
            g.fillRect (r.getX(), y + std::sin (y * 0.05f) * 0.8f, r.getWidth(), 1.0f + rng.nextFloat() * 1.5f);
        }
        g.setGradientFill (juce::ColourGradient (juce::Colours::black.withAlpha (0.45f), r.getX(), 0.0f,
                                                 juce::Colours::black.withAlpha (0.35f), r.getRight(), 0.0f, false));
        g.fillRect (r);
        g.setColour (juce::Colours::white.withAlpha (0.06f));
        g.fillRect (r.withWidth (r.getWidth() * 0.2f).withX (r.getX() + r.getWidth() * (left ? 0.4f : 0.5f)));
    }

    void paintScrew (juce::Graphics& g, juce::Point<float> c)
    {
        auto r = juce::Rectangle<float> (10.0f, 10.0f).withCentre (c);
        g.setColour (juce::Colours::black.withAlpha (0.7f));
        g.fillEllipse (r.translated (0.0f, 1.0f));
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffc9c4bb), r.getX() + 3.5f, r.getY() + 3.0f,
                                                 juce::Colour (0xff6f6a63), r.getRight(), r.getBottom(), true));
        g.fillEllipse (r);
        g.setColour (juce::Colour (0xff1a1816));
        g.drawLine (juce::Line<float> (c.translated (-3.5f, -2.0f), c.translated (3.5f, 2.0f)), 1.5f);
    }
}

//==============================================================================
void ABKeys::paint (juce::Graphics& g)
{
    const float w = ((float) getWidth() - 4.0f) * 0.5f;
    for (int i = 0; i < 2; ++i)
    {
        auto r = juce::Rectangle<float> ((w + 4.0f) * (float) i, 0.0f, w, (float) getHeight() - 4.0f);
        const bool on = proc.getCurrentSlot() == i;
        paintKey (g, r, on, false);
        const auto face = on ? r.translated (0.0f, 1.0f) : r;
        paintLamp (g, { face.getX() + 9.0f, face.getCentreY() }, 6.0f, on);
        drawPrint (g, i == 0 ? "A" : "B", face.withTrimmedLeft (15.0f), 10.0f, col::keyInk, juce::Justification::centred, 0.0f);
    }
}

void ABKeys::mouseDown (const juce::MouseEvent& e)
{
    proc.switchAB (e.position.x < (float) getWidth() * 0.5f ? 0 : 1);
    repaint();
}

void BypassSwitch::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    paintLamp (g, { r.getX() + 11.0f, r.getCentreY() }, 13.0f, ! bypassed);

    auto plate = juce::Rectangle<float> (34.0f, 44.0f).withCentre ({ r.getRight() - 19.0f, r.getCentreY() });
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.fillRoundedRectangle (plate.translated (0.0f, 2.0f), 6.0f);
    g.setColour (juce::Colour (0xff1c1a18));
    g.fillRoundedRectangle (plate, 6.0f);
    g.setColour (juce::Colour (0xff3a3632));
    g.drawRoundedRectangle (plate.reduced (0.5f), 6.0f, 1.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2e2b28), plate.getCentreX(), plate.getCentreY(),
                                             juce::Colour (0xff111010), plate.getCentreX() + 10.0f, plate.getCentreY() + 10.0f, true));
    g.fillEllipse (juce::Rectangle<float> (18.0f, 18.0f).withCentre (plate.getCentre()));

    auto lever = juce::Rectangle<float> (8.0f, 22.0f).withCentre (plate.getCentre().translated (0.0f, bypassed ? 8.0f : -8.0f));
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.fillRoundedRectangle (lever.translated (0.0f, 2.0f), 4.0f);
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff8d8a85), lever.getX(), 0.0f, juce::Colour (0xff9a968f), lever.getRight(), 0.0f, false));
    g.fillRoundedRectangle (lever, 4.0f);
    g.setColour (juce::Colour (0xffe8e5df));
    g.fillRoundedRectangle (lever.reduced (2.5f, 1.0f).withX (lever.getX() + 2.0f).withWidth (2.5f), 1.0f);
}

//==============================================================================
BrasaContent::BrasaContent (BrasaProcessor& p)
    : proc (p),
      autoGain (prm (IDs::autoGain), "AUTO GAIN"),
      ab (p),
      bypass (prm (IDs::bypass)),

      filterType (prm (IDs::type), { "RUBBER", "LADDER", "SCREAM", "CREAM", "CLEAN" }),
      filterMode (prm (IDs::mode), { "LP", "BP", "HP" }),
      cleanSlope (prm (IDs::slope), { "6 dB", "12 dB" }),
      linkMode (prm (IDs::dual), { "LINK", "DUAL" }),
      msMode (prm (IDs::msMode), { "L/R", "M/S" }),
      sideTabs ({ "L", "R" }),
      curve (p),
      cutoff (p.apvts, IDs::cutoff, "Cutoff"),
      reso (p.apvts, IDs::reso, "Reso"),
      drive (p.apvts, IDs::drive, "Drive"),
      cutoffR (p.apvts, IDs::cutoffR, "Cutoff · R"),
      resoR (p.apvts, IDs::resoR, "Reso · R"),
      driveR (p.apvts, IDs::driveR, "Drive · R"),
      grave (p.apvts, IDs::grave, "Body"),

      satType (prm (IDs::satType), { "OFF", "TAPE", "TUBE", "IRON" }),
      satPos (prm (IDs::satPos), { "PRE", "POST" }),
      tube (prm (IDs::tube), { "12AX7", "12AT7", "12AU7", "EF86", "VF14", "6386" }, { 0, 1, 2, 3, 4, 5 }),
      tubePower (prm (IDs::tube), { "EL34", "6L6", "KT88" }, { 6, 7, 8 }),
      tape (prm (IDs::tape), { "7.5 IPS", "15 IPS", "30 IPS" }),
      core (prm (IDs::core), { "BRIT", "US", "VINTAGE", "GERMAN" }),
      satDrive (p.apvts, IDs::satDrive, "Drive"),

      lfoViewL (p, 0), lfoViewR (p, 1),
      lfoDivL (p.apvts, IDs::lfoDiv, "Rate"),
      lfoDepthL (p.apvts, IDs::lfoDepth, "Depth"),
      lfoDivR (p.apvts, IDs::lfoDivR, "Rate"),
      lfoDepthR (p.apvts, IDs::lfoDepthR, "Depth"),
      lfoShapeL (prm (IDs::lfoShape), { "1", "2", "3", "4", "5" }),
      lfoShapeR (prm (IDs::lfoShapeR), { "1", "2", "3", "4", "5" }),

      seqOn (prm (IDs::seqOn), "SEQ ON"),
      seqDiv (prm (IDs::seqDiv), { "1/8", "1/16", "1/32", "1/8T" }, { 5, 6, 7, 9 }),
      seqLanes (p),
      seqGlide (p.apvts, IDs::seqGlide, "Glide", Knob::Layout::horizontal),
      seqDepth (p.apvts, IDs::modAmount (2, 0), "Cutoff depth", Knob::Layout::horizontal),
      seqLen (p.apvts, IDs::seqLen, "Length", Knob::Layout::horizontal),

      mix (p.apvts, IDs::mix, "Mix"),
      air (p.apvts, IDs::airGain, "Air"),
      output (p.apvts, IDs::output, "Output"),
      bassFreq (p.apvts, IDs::bassFreq, "Freq.", Knob::Layout::horizontal),
      airFreq (prm (IDs::airFreq), { "2.5K", "5K", "10K", "20K" }),
      bassOn (prm (IDs::bassOn), "BASS LOCK"),
      clipOn (prm (IDs::clipOn), "CLIP"),
      clipDelta (prm (IDs::clipDelta), "DELTA"),
      clipMode (prm (IDs::clipMode), { "SOFT", "HARD" })
{
    setLookAndFeel (&lnf);

    lfoShapeL.setIconPainter (paintWaveIcon);
    lfoShapeR.setIconPainter (paintWaveIcon);

    for (auto* k : { &cutoff, &cutoffR })
    {
        k->setKnobSize (90);
        k->setBigScale ({ 20.0f, 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f, 20000.0f },
                        { "20", "50", "100", "200", "500", "1k", "2k", "5k", "10k", "20k" });
    }
    for (auto* k : { &reso, &drive, &resoR, &driveR, &grave }) k->setKnobSize (38);
    satDrive.setKnobSize (68);
    for (auto* k : { &lfoDivL, &lfoDepthL, &lfoDivR, &lfoDepthR }) k->setKnobSize (36);
    for (auto* k : { &seqGlide, &seqDepth, &seqLen, &bassFreq }) k->setKnobSize (36);
    for (auto* k : { &mix, &air, &output }) k->setKnobSize (46);

    juce::Component* all[] = { &autoGain, &ab, &bypass,
                               &filterType, &filterMode, &curve, &cleanSlope, &linkMode, &msMode, &sideTabs,
                               &cutoff, &reso, &drive, &cutoffR, &resoR, &driveR, &grave,
                               &satType, &satPos, &tube, &tubePower, &tape, &core, &satDrive, &tubeGlow,
                               &lfoViewL, &lfoViewR, &lfoDivL, &lfoDepthL, &lfoDivR, &lfoDepthR, &lfoShapeL, &lfoShapeR,
                               &seqOn, &seqDiv, &seqLanes, &seqGlide, &seqDepth, &seqLen,
                               &mix, &air, &output, &airFreq, &bassFreq, &bassOn, &clipOn, &clipDelta, &clipMode };
    for (auto* c : all)
        addAndMakeVisible (c);

    sideTabs.onChange = [this] (int i) { editSide = i; updateVisibility(); repaint(); };

    setSize (BrasaEditor::baseW, BrasaEditor::baseH);
    setupTooltips();
    updateVisibility();
    startTimerHz (30);
}

BrasaContent::~BrasaContent()
{
    stopTimer();
    if (tooltips) tooltips->setLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

//==============================================================================
void BrasaContent::setupTooltips()
{
    tooltips = std::make_unique<juce::TooltipWindow> (this, 450);
    tooltips->setLookAndFeel (&lnf);

    autoGain.setTooltip ("AUTO GAIN\nKeeps the output level matched to the saturation's input, so you can compare against bypass fairly.");
    ab.setTooltip ("A / B\nCompare two different settings.");
    bypass.setTooltip ("BYPASS\nLever up = on. Down = original signal.");

    filterType.setTips ({
        "RUBBER  -  diode ladder (TB-303 style)\nElastic, \"chewing gum\" resonance. Great for acid and squelch; light on the low end.",
        "LADDER  -  transistor ladder (Moog style)\n24 dB/oct, full and thick. Self-oscillates in tune at max resonance.",
        "SCREAM  -  Sallen-Key with diodes (MS-20 style)\n12 dB/oct. The resonance screams and distorts instead of exploding.",
        "CREAM  -  OTA cascade (SSM2040, Kobol / Prophet-5)\n24 dB/oct with a rounder, creamier resonance.",
        "CLEAN  -  linear filter\nNo resonance, no colour. Smooth 6 or 12 dB/oct slope, like a DJ or mastering filter." });
    filterMode.setTips ({ "LP  -  low-pass\nCuts the highs above the cutoff.",
                          "BP  -  band-pass\nLets only the band around the cutoff through.",
                          "HP  -  high-pass\nCuts the lows below the cutoff." });
    cleanSlope.setTips ({ "6 dB/oct\nVery gentle, almost transparent slope.", "12 dB/oct\nSmooth but more defined, no peak." });
    linkMode.setTips ({ "LINK\nOne filter controls both sides.",
                        "DUAL\nL and R become two independent filters, each with its own cutoff, resonance, drive and LFO." });
    msMode.setTips ({ "L/R\nIn DUAL: one filter for the left, another for the right.",
                      "M/S\nIn DUAL: one filter for the middle (mono), another for the sides." });
    sideTabs.setTips ({ "EDIT L\nThe VCF and LFO controls show the L side (or Mid, in M/S).",
                        "EDIT R\nThe VCF and LFO controls show the R side (or Sides, in M/S)." });
    for (auto* k : { &cutoff, &cutoffR }) k->setTip ("CUTOFF\nFilter cutoff frequency (20 Hz to 20 kHz). Fully open = filter out of the way.");
    for (auto* k : { &reso, &resoR }) k->setTip ("RESONANCE\nEmphasises the cutoff region. At max, Ladder, Scream and Cream self-oscillate.");
    for (auto* k : { &drive, &driveR }) k->setTip ("FILTER DRIVE\nPushes the signal inside the filter itself: the resonance compresses and breaks up. At zero it adds no colour.");
    grave.setTip ("BODY\nRestores the low end that resonance steals. 0% = original behaviour, 100% = low end intact.");

    satType.setTips ({
        "OFF\nNo saturation.",
        "TAPE  -  reel-to-reel machine\nSoft compression, head bump in the lows, rounded top end.",
        "TUBE  -  valve stage\nHarmonics and warmth; pick the tube model below.",
        "IRON  -  audio transformer\nSaturates mostly the low end; adds density and weight." });
    satPos.setTips ({ "PRE  -  before the filter\nThe saturation creates harmonics, then the filter sculpts them.",
                      "POST  -  after the filter\nThe saturation colours the filtered sound (resonance included)." });
    tube.setTips ({ "12AX7  -  high-gain preamp triode\nAsymmetric, even harmonics; warm and full.",
                    "12AT7  -  medium-gain triode\nCleaner and smoother, saturates gently.",
                    "12AU7  -  low-gain triode (Pultec)\nStays almost clean until pushed hard. Just warmth.",
                    "EF86  -  preamp pentode (Vox AC30, Neumann)\nBrighter and more present, sharper knee.",
                    "VF14  -  the Neumann U47 tube\nFat, velvety mids, lots of even harmonics.",
                    "6386  -  variable-mu triode (Fairchild 670)\nGain drops gradually with level: very soft, progressive saturation." });
    tubePower.setTips ({ "EL34  -  British power pentode\nHard knee, odd harmonics, aggressive mids.",
                         "6L6  -  American power pentode\nMore headroom, round and full.",
                         "KT88  -  big power tetrode\nHuge headroom, firm low end, breaks up late." });
    tape.setTips ({ "7.5 IPS\nSlow speed: fat low end, darker top.",
                    "15 IPS\nThe classic studio balance.",
                    "30 IPS\nFast speed: open, tight punch." });
    core.setTips ({ "BRIT  -  Marinair / Carnhill style (Neve 1073)\nFat lows, warm mids, saturates the bass early.",
                    "US  -  Jensen style\nFast, clean and open; light on the low end.",
                    "VINTAGE  -  UTC style (Pultec, LA-2A)\nVery soft knee, round and smooth, gentle top.",
                    "GERMAN  -  Haufe style (Neumann, German desks)\nFirm and articulate, harder knee." });
    satDrive.setTip ("SATURATION DRIVE\nHow hard the tape/tube/iron is pushed. Level is compensated automatically.");
    tubeGlow.setTooltip ("HEAT\nThe filament lights up with the saturation. Push the drive and the plates glow red.");

    for (auto* k : { &lfoDivL, &lfoDivR }) k->setTip ("RATE\nLFO speed, synced to the DAW tempo.");
    for (auto* k : { &lfoDepthL, &lfoDepthR }) k->setTip ("DEPTH\nHow far the LFO moves the cutoff, in octaves. Centre = off.");
    for (auto* s : { &lfoShapeL, &lfoShapeR })
        s->setTips ({ "Sine", "Triangle", "Saw", "Square", "Random (sample & hold)" });

    seqOn.setTooltip ("SEQ ON\nTurns on the 8-step sequencer (in DUAL, L and R have their own rows).");
    seqDiv.setTips ({ "1/8", "1/16", "1/32", "1/8 triplet" });
    seqLanes.setTooltip ("STEPS\nDrag a knob up/down to set each step (Shift = fine). Double-click resets to zero.");
    seqLen.setTip ("LENGTH\nHow many steps the sequence plays before starting over (1 to 8). Odd lengths like 5 or 7 against the 4/4 groove give polyrhythms. You can also click a step number.");
    seqGlide.setTip ("GLIDE\nSlides from one step to the next instead of jumping.");
    seqDepth.setTip ("CUTOFF DEPTH\nHow far the sequence moves the cutoff.");

    mix.setTip ("MIX\nBalance between the original and processed signal (no phase cancellation).");
    output.setTip ("OUTPUT\nFinal level.");
    air.setTip ("AIR\nWide, gentle high shelf on the master: turn right for more air and sparkle, left to soften the top. Centre = flat.");
    airFreq.setTips ({ "2.5K\nBroad: lifts presence and air together.", "5K\nBrightness and clarity.",
                       "10K\nClassic air.", "20K\nUltra-high sheen, very subtle." });
    clipOn.setTooltip ("CLIP\nClipper at the very end, ceiling at -0.3 dBFS. Push the OUTPUT knob into it for loudness and punch. The lamp lights when it is clipping.");
    clipMode.setTips ({ "SOFT\nRounded knee: gentle on transients, a little warmth.",
                        "HARD\nStraight cut: keeps the punch, more aggressive when pushed." });
    clipDelta.setTooltip ("DELTA\nListen only to what the clipper is removing. Silence = nothing is being cut. If you hear the kick or snare body (not just clicks), you are clipping too hard: back off the OUTPUT. Turn DELTA off before bouncing!");
    bassOn.setTooltip ("BASS LOCK\nBelow the chosen frequency the signal skips the filter and saturation.");
    bassFreq.setTip ("FREQ\nHow high the protected low end goes.");
}

//==============================================================================
void BrasaContent::paint (juce::Graphics& g)
{
    g.fillAll (col::bg);
    paintWood (g, { 0.0f, 0.0f, 30.0f, 800.0f }, true);
    paintWood (g, { 1250.0f, 0.0f, 30.0f, 800.0f }, false);

    auto f = face.toFloat();
    g.setColour (col::panel);
    g.fillRect (f);
    g.setColour (juce::Colours::white.withAlpha (0.012f));
    for (float y = f.getY(); y < f.getBottom(); y += 3.0f)
        g.fillRect (f.getX(), y, f.getWidth(), 1.0f);

    for (auto c : { juce::Point<float> (f.getX() + 13.0f, 11.0f), juce::Point<float> (f.getRight() - 13.0f, 11.0f),
                    juce::Point<float> (f.getX() + 13.0f, f.getBottom() - 11.0f), juce::Point<float> (f.getRight() - 13.0f, f.getBottom() - 11.0f) })
        paintScrew (g, c);

    paintHeader (g);

    paintSection (g, filterSec.toFloat(), "VCF");
    paintSection (g, satSec.toFloat(), "SAT");
    paintSection (g, lfoSec.toFloat(), "LFO");
    paintSection (g, seqSec.toFloat(), "SEQ");
    paintSection (g, outSec.toFloat(), "OUT");

    // faixa ESTÉREO
    {
        auto b = stereoBar.toFloat();
        g.setColour (col::print.withAlpha (0.04f));
        g.fillRoundedRectangle (b, 3.0f);
        g.setColour (col::print.withAlpha (0.12f));
        g.drawRoundedRectangle (b.reduced (0.5f), 3.0f, 1.0f);
        drawPrint (g, "STEREO", b.withX (b.getX() + 10.0f).withWidth (70.0f), 8.0f, col::printDim, juce::Justification::centredLeft);
        if (sideTabs.isVisible())
            drawPrint (g, "EDITING", juce::Rectangle<float> ((float) sideTabs.getX() - 86.0f, b.getY(), 80.0f, b.getHeight()),
                       8.0f, col::printDim, juce::Justification::centredRight);
    }

    // SAT: descrição do modelo
    {
        const int st = satType.getSelectedValue();
        const int idx = st == 1 ? tape.getSelectedValue() : st == 2 ? tube.getSelectedValue() : st == 3 ? core.getSelectedValue() : 0;
        const auto sub = tube.getBounds().toFloat().withBottom ((float) tubePower.getBottom());
        g.setColour (col::printDim);
        g.setFont (sans (14.0f));
        if (st == 2)
            drawPrint (g, "POWER", tubePower.getBounds().toFloat().withX ((float) tubePower.getRight() + 12.0f).withWidth (80.0f).withTrimmedBottom (4.0f),
                       8.0f, col::printDim, juce::Justification::centredLeft);
        const char* d = satDescriptions[juce::jlimit (0, 3, st)][juce::jlimit (0, 8, idx)];
        g.drawText (T (d != nullptr ? d : ""),
                    juce::Rectangle<float> (sub.getX(), sub.getBottom() + 4.0f, sub.getWidth(), 18.0f), juce::Justification::centredLeft);
    }

    // LFO: rótulos L / R e forma
    drawPrint (g, "L", lfoViewL.getBounds().toFloat().withX ((float) lfoSec.getX() + 16.0f).withWidth (16.0f), 12.0f, col::print, juce::Justification::centredLeft, 0.0f);
    drawPrint (g, "R", lfoViewR.getBounds().toFloat().withX ((float) lfoSec.getX() + 16.0f).withWidth (16.0f), 12.0f,
               proc.apvts.getRawParameterValue (IDs::dual)->load() > 0.5f ? col::print : col::printDim.withAlpha (0.5f),
               juce::Justification::centredLeft, 0.0f);
    {
        const auto sh = lfoShapeL.getBounds().toFloat();
        const bool dual = proc.apvts.getRawParameterValue (IDs::dual)->load() > 0.5f;
        drawPrint (g, dual ? (editSide == 0 ? T ("SHAPE · L") : T ("SHAPE · R")) : T ("SHAPE"),
                   juce::Rectangle<float> ((float) lfoSec.getX() + 16.0f, sh.getY(), 100.0f, sh.getHeight() - 4.0f),
                   8.0f, col::printDim, juce::Justification::centredLeft);
    }

    // separadores
    g.setColour (col::print.withAlpha (0.2f));
    g.fillRect (juce::Rectangle<float> ((float) seqSec.getX() + 16.0f, (float) seqGlide.getY() - 6.0f, (float) seqSec.getWidth() - 32.0f, 1.5f));
    g.fillRect (juce::Rectangle<float> ((float) outSec.getX() + 14.0f, (float) clipOn.getY() - 12.0f, (float) outSec.getWidth() - 28.0f, 1.5f));
    g.fillRect (juce::Rectangle<float> ((float) outSec.getX() + 14.0f, (float) bassOn.getY() - 10.0f, (float) outSec.getWidth() - 28.0f, 1.0f));
    // lâmpada de clip: acende quando o clipper corta
    {
        // fica na linha divisória, acima do DELTA, com a legenda "CLIPPING"
        const float y = (float) clipOn.getY() - 12.0f;
        const juce::Point<float> c ((float) clipDelta.getRight() - 6.0f, y + 0.75f);
        g.setColour (col::panel);
        g.fillRect (juce::Rectangle<float> (86.0f, 14.0f).withCentre ({ c.x - 34.0f, c.y }));
        drawPrint (g, "CLIPPING", juce::Rectangle<float> (c.x - 78.0f, y - 6.0f, 64.0f, 14.0f), 7.0f, col::printDim, juce::Justification::centredRight);
        paintLamp (g, c, 8.0f, clipLamp > 0.05f && clipOn.isOn());
    }
}

void BrasaContent::paintHeader (juce::Graphics& g)
{
    auto h = header.toFloat();
    g.setColour (col::print.withAlpha (0.3f));
    g.fillRect (h.getX(), h.getBottom() - 1.5f, h.getWidth(), 1.5f);

    auto brand = h.withTrimmedLeft (12.0f);
    drawPrint (g, "BRASA", brand.withWidth (190.0f), 26.0f, col::print, juce::Justification::centredLeft, 0.3f);
    drawPrint (g, "PENTA FILTER", brand.withTrimmedLeft (200.0f).withWidth (200.0f).translated (0.0f, 4.0f),
               9.0f, col::printDim, juce::Justification::centredLeft, 0.32f);
}

//==============================================================================
void BrasaContent::resized()
{
    face = { 30, 0, 1220, 800 };
    auto inner = face.reduced (22, 18);
    header = inner.removeFromTop (58);
    inner.removeFromTop (18);

    auto row1 = inner.removeFromTop (362);
    filterSec = row1.removeFromLeft (710);
    row1.removeFromLeft (16);
    satSec = row1;

    inner.removeFromTop (18);
    lfoSec = inner.removeFromLeft (446);
    inner.removeFromLeft (16);
    seqSec = inner.removeFromLeft (446);
    inner.removeFromLeft (16);
    outSec = inner;

    // cabeçalho
    {
        auto h = header.reduced (12, 0);
        bypass.setBounds (h.removeFromRight (64).withSizeKeepingCentre (64, 48));
        h.removeFromRight (18);
        ab.setBounds (h.removeFromRight (90).withSizeKeepingCentre (90, 34));
        h.removeFromRight (12);
        autoGain.setBounds (h.removeFromRight (128).withSizeKeepingCentre (128, 34));
    }

    // VCF
    {
        auto r = filterSec.withTrimmedTop (22).withTrimmedBottom (14).reduced (18, 0);
        auto keys = r.removeFromTop (34);
        filterMode.setBounds (keys.removeFromRight (150));
        keys.removeFromRight (16);
        filterType.setBounds (keys.removeFromLeft (440));
        r.removeFromTop (10);

        stereoBar = r.removeFromTop (44);
        auto sb = stereoBar.reduced (10, 5).withTrimmedLeft (74);
        linkMode.setBounds (sb.removeFromLeft (130));
        sb.removeFromLeft (10);
        msMode.setBounds (sb.removeFromLeft (120));
        sideTabs.setBounds (sb.removeFromRight (90));
        r.removeFromTop (12);

        auto knobs = r.removeFromRight (256);
        r.removeFromRight (12);
        curve.setBounds (r);
        cleanSlope.setBounds (r.getRight() - 150, r.getBottom() - 54, 130, 34);

        // cutoff grande à esquerda; resson., drive e body empilhados à direita
        auto big = knobs.removeFromLeft (154);
        const auto bigCell = big.withSizeKeepingCentre (154, 172);
        cutoff.setBounds (bigCell);  cutoffR.setBounds (bigCell);
        const int ch = knobs.getHeight() / 3;
        auto c1 = knobs.removeFromTop (ch), c2 = knobs.removeFromTop (ch), c3 = knobs;
        reso.setBounds (c1);   resoR.setBounds (c1);
        drive.setBounds (c2);  driveR.setBounds (c2);
        grave.setBounds (c3);
    }

    // SAT
    {
        auto r = satSec.withTrimmedTop (22).withTrimmedBottom (14).reduced (18, 0);
        auto keys = r.removeFromTop (34);
        satPos.setBounds (keys.removeFromRight (112));
        keys.removeFromRight (12);
        satType.setBounds (keys);
        r.removeFromTop (12);
        auto sub = r.removeFromTop (34);
        tube.setBounds (sub);
        tape.setBounds (sub.withWidth (sub.getWidth() * 3 / 5));
        core.setBounds (sub);
        r.removeFromTop (4);
        auto sub2 = r.removeFromTop (34);
        const int keyW = (sub.getWidth() - 5 * 4) / 6;
        tubePower.setBounds (sub2.withWidth (keyW * 3 + 2 * 4));
        r.removeFromTop (26);
        satDrive.setBounds (r.removeFromLeft (150).withSizeKeepingCentre (110, 118));
        tubeGlow.setBounds (r);
    }

    // LFO
    {
        auto r = lfoSec.withTrimmedTop (22).withTrimmedBottom (12).reduced (16, 0);
        auto shapes = r.removeFromBottom (38);
        lfoShapeL.setBounds (shapes.withTrimmedLeft (110));
        lfoShapeR.setBounds (lfoShapeL.getBounds());
        r.removeFromBottom (10);
        const int rowH = (r.getHeight() - 10) / 2;
        auto rowL = r.removeFromTop (rowH);
        r.removeFromTop (10);
        auto rowR = r.removeFromTop (rowH);
        auto layoutRow = [] (juce::Rectangle<int> row, ui::LfoMini& v, ui::Knob& div, ui::Knob& depth)
        {
            row.removeFromLeft (22);
            depth.setBounds (row.removeFromRight (66));
            div.setBounds (row.removeFromRight (66));
            row.removeFromRight (6);
            v.setBounds (row);
        };
        layoutRow (rowL, lfoViewL, lfoDivL, lfoDepthL);
        layoutRow (rowR, lfoViewR, lfoDivR, lfoDepthR);
    }

    // SEQ
    {
        auto r = seqSec.withTrimmedTop (22).withTrimmedBottom (12).reduced (16, 0);
        auto keys = r.removeFromTop (34);
        seqOn.setBounds (keys.removeFromLeft (100));
        seqDiv.setBounds (keys.removeFromRight (214));
        r.removeFromTop (10);
        auto bottom = r.removeFromBottom (42);
        r.removeFromBottom (12);
        seqLanes.setBounds (r);
        seqLen.setBounds (bottom.removeFromLeft (120));
        seqGlide.setBounds (bottom.removeFromLeft (120));
        seqDepth.setBounds (bottom);
    }

    // OUT
    {
        auto r = outSec.withTrimmedTop (24).withTrimmedBottom (12).reduced (12, 0);
        auto knobs = r.removeFromTop (92);
        const int w = knobs.getWidth() / 3;
        mix.setBounds (knobs.removeFromLeft (w));
        air.setBounds (knobs.removeFromLeft (w));
        output.setBounds (knobs);
        r.removeFromTop (6);
        airFreq.setBounds (r.removeFromTop (30));
        r.removeFromTop (24);
        auto clipRow = r.removeFromTop (34);
        clipOn.setBounds (clipRow.removeFromLeft (56));
        clipRow.removeFromLeft (4);
        clipDelta.setBounds (clipRow.removeFromRight (62));
        clipRow.removeFromRight (4);
        clipMode.setBounds (clipRow);
        r.removeFromTop (22);
        auto bassRow = r.removeFromTop (44);
        bassOn.setBounds (bassRow.removeFromLeft (116).withSizeKeepingCentre (116, 34));
        bassRow.removeFromLeft (8);
        bassFreq.setBounds (bassRow);
    }
}

//==============================================================================
void BrasaContent::updateVisibility()
{
    const bool clean = filterType.getSelectedValue() == 4;
    cleanSlope.setVisible (clean);

    const bool dual = proc.apvts.getRawParameterValue (IDs::dual)->load() > 0.5f;
    msMode.setVisible (dual);
    sideTabs.setVisible (dual);
    if (! dual && editSide != 0) { editSide = 0; sideTabs.setIndex (0); }

    const bool showR = dual && editSide == 1;
    cutoff.setVisible (! showR); reso.setVisible (! showR); drive.setVisible (! showR);
    cutoffR.setVisible (showR);  resoR.setVisible (showR);  driveR.setVisible (showR);
    for (auto* k : { &reso, &resoR, &grave }) k->setEnabled (! clean);

    lfoShapeL.setVisible (! showR);
    lfoShapeR.setVisible (showR);
    lfoDivR.setEnabled (dual);
    lfoDepthR.setEnabled (dual);

    const int st = satType.getSelectedValue();
    tape.setVisible (st == 1);
    tube.setVisible (st == 2);
    tubePower.setVisible (st == 2);
    core.setVisible (st == 3);
    satDrive.setEnabled (st != 0);
    satPos.setEnabled (st != 0);

    bassFreq.setEnabled (bassOn.isOn());
    clipMode.setEnabled (clipOn.isOn());
    clipDelta.setEnabled (clipOn.isOn());
}

// arco âmbar: faixa que o LFO (e a sequência) percorre em volta do cutoff
void BrasaContent::updateModRings()
{
    auto& st = proc.apvts;
    const bool seq = st.getRawParameterValue (IDs::seqOn)->load() > 0.5f;
    const float seqOct = seq ? std::abs (st.getRawParameterValue (IDs::modAmount (2, 0))->load()) * 4.0f : 0.0f;

    auto apply = [&] (Knob& k, const char* cutId, const char* depthId)
    {
        auto* p = st.getParameter (cutId);
        const float base = p->convertFrom0to1 (p->getValue());
        const float oct = std::abs (st.getRawParameterValue (depthId)->load()) + seqOct;
        if (oct < 0.01f) { k.setModRange (0.0f, 0.0f); return; }
        const auto& r = p->getNormalisableRange();
        k.setModRange (p->convertTo0to1 (juce::jlimit (r.start, r.end, base * std::exp2 (-oct))),
                       p->convertTo0to1 (juce::jlimit (r.start, r.end, base * std::exp2 (oct))));
    };
    apply (cutoff, IDs::cutoff, IDs::lfoDepth);
    apply (cutoffR, IDs::cutoffR, IDs::lfoDepthR);
}

void BrasaContent::timerCallback()
{
    curve.tick();
    lfoViewL.repaint();
    lfoViewR.repaint();
    seqLanes.repaint();
    tubeGlow.setState (satType.getSelectedValue(), tube.getSelectedValue(), proc.uiHeat.load());
    updateModRings();
    updateVisibility();
    if (proc.uiClipping.exchange (false)) clipLamp = 1.0f;
    else                                  clipLamp *= 0.85f;
    repaint (outSec);
    repaint (satSec);
    repaint (lfoSec);
}

//==============================================================================
BrasaEditor::BrasaEditor (BrasaProcessor& p)
    : AudioProcessorEditor (p), content (p)
{
    addAndMakeVisible (content);
    setResizable (true, true);
    setResizeLimits (baseW * 3 / 4, baseH * 3 / 4, baseW * 3 / 2, baseH * 3 / 2);
    if (auto* c = getConstrainer())
        c->setFixedAspectRatio ((double) baseW / (double) baseH);
    setSize (baseW, baseH);
}

void BrasaEditor::resized()
{
    const float scale = (float) getWidth() / (float) baseW;
    content.setBounds (0, 0, baseW, baseH);
    content.setTransform (juce::AffineTransform::scale (scale));
}
