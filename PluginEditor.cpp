#include "PluginEditor.h"

using namespace ui;

namespace
{
    const char* satDescriptions[4][4] = {
        { "Sem saturação", "", "", "" },
        { "Fita 7.5 ips · grave gordo, agudo macio", "Fita 15 ips · equilíbrio clássico", "Fita 30 ips · aberta, punch preciso", "" },
        { "12AX7 · triodo de pré, harmônicos pares", "12AT7 · triodo médio, limpo e macio", "EL34 · pentodo, médios agressivos", "6L6 · pentodo, redondo com headroom" },
        { "Núcleo de níquel · rápido e aberto", "Núcleo de aço · grave denso e escuro", "", "" }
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
    // lâmpada piloto: acesa quando o efeito está ativo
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

    // alavanca: para cima = ativo, para baixo = bypass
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
      ab (p),
      bypass (prm (IDs::bypass)),

      filterType (prm (IDs::type), { "RUBBER", "LADDER", "SCREAM", "CREAM", "CLEAN" }),
      filterMode (prm (IDs::mode), { "LP", "BP", "HP" }),
      cleanSlope (prm (IDs::slope), { "6 dB", "12 dB" }),
      curve (p),
      cutoff (p.apvts, IDs::cutoff, "Cutoff"),
      reso (p.apvts, IDs::reso, "Resson."),
      drive (p.apvts, IDs::drive, "Drive"),
      grave (p.apvts, IDs::grave, "Grave"),

      satType (prm (IDs::satType), { "OFF", "FITA", T ("VÁLVULA"), "TRAFO" }),
      satPos (prm (IDs::satPos), { T ("PRÉ"), T ("PÓS") }),
      tube (prm (IDs::tube), { "12AX7", "12AT7", "EL34", "6L6" }),
      tape (prm (IDs::tape), { "7.5 IPS", "15 IPS", "30 IPS" }),
      core (prm (IDs::core), { T ("NÍQUEL"), T ("AÇO") }),
      satDrive (p.apvts, IDs::satDrive, "Drive"),

      modTabs ({ "LFO", "ENV", "SEQ" }),
      lfoShape (prm (IDs::lfoShape), { "1", "2", "3", "4", "5" }),
      modView (p),
      lfoRate (p.apvts, IDs::lfoRate, "Taxa", Knob::Layout::horizontal),
      lfoDiv (p.apvts, IDs::lfoDiv, T ("Divisão"), Knob::Layout::horizontal),
      lfoPhase (p.apvts, IDs::lfoPhase, "Fase L/R", Knob::Layout::horizontal),
      lfoSmooth (p.apvts, IDs::lfoSmooth, "Forma", Knob::Layout::horizontal),
      envAtk (p.apvts, IDs::envAtk, "Ataque", Knob::Layout::horizontal),
      envRel (p.apvts, IDs::envRel, "Release", Knob::Layout::horizontal),
      lfoSync (prm (IDs::lfoSync), "SYNC"),
      matrix (p),

      seqOn (prm (IDs::seqOn), "SEQ ON"),
      seqLink (prm (IDs::seqLink), "L/R JUNTOS"),
      seqDiv (prm (IDs::seqDiv), { "1/8", "1/16", "1/32", "1/8T" }, { 5, 6, 7, 9 }),
      seqLanes (p),
      seqGlide (p.apvts, IDs::seqGlide, "Glide", Knob::Layout::horizontal),
      seqDepth (p.apvts, IDs::modAmount (2, 0), "Prof. cutoff", Knob::Layout::horizontal),

      spread (p.apvts, IDs::spread, "Spread"),
      mix (p.apvts, IDs::mix, "Mix"),
      output (p.apvts, IDs::output, T ("Saída")),
      bassFreq (p.apvts, IDs::bassFreq, "Freq.", Knob::Layout::horizontal),
      stereoMod (prm (IDs::stereoMod), T ("MOD ESTÉREO")),
      bassOn (prm (IDs::bassOn), "PROT. GRAVE"),
      msMode (prm (IDs::msMode), { "L/R", "M/S" }),
      msTarget (prm (IDs::msTarget), { "M+S", "MID", "SIDE" })
{
    setLookAndFeel (&lnf);

    lfoShape.setIconPainter (paintWaveIcon);

    for (auto* k : { &cutoff, &reso, &drive, &grave }) k->setKnobSize (64);
    satDrive.setKnobSize (68);
    for (auto* k : { &lfoRate, &lfoDiv, &lfoPhase, &lfoSmooth, &envAtk, &envRel, &seqGlide, &seqDepth, &bassFreq }) k->setKnobSize (40);
    for (auto* k : { &spread, &mix, &output }) k->setKnobSize (50);

    juce::Component* all[] = { &ab, &bypass,
                               &filterType, &filterMode, &curve, &cleanSlope, &cutoff, &reso, &drive, &grave,
                               &satType, &satPos, &tube, &tape, &core, &satDrive, &vu,
                               &modTabs, &lfoShape, &modView, &lfoRate, &lfoDiv, &lfoPhase, &lfoSmooth, &envAtk, &envRel, &lfoSync, &matrix,
                               &seqOn, &seqLink, &seqDiv, &seqLanes, &seqGlide, &seqDepth,
                               &spread, &mix, &output, &bassFreq, &stereoMod, &bassOn, &msMode, &msTarget };
    for (auto* c : all)
        addAndMakeVisible (c);

    modTabs.onChange = [this] (int i) { setModSource (i); };
    matrix.onSourceClicked = [this] (int s) { modTabs.setIndex (s); };
    setModSource (0);

    setSize (BrasaEditor::baseW, BrasaEditor::baseH);
    updateVisibility();
    startTimerHz (30);
}

BrasaContent::~BrasaContent()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void BrasaContent::setModSource (int s)
{
    modSource = s;
    modView.setSource (s);
    matrix.setHighlightedSource (s);
    updateVisibility();
}

//==============================================================================
void BrasaContent::paint (juce::Graphics& g)
{
    g.fillAll (col::bg);

    // laterais de madeira
    paintWood (g, { 0.0f, 0.0f, 30.0f, 800.0f }, true);
    paintWood (g, { 1250.0f, 0.0f, 30.0f, 800.0f }, false);

    // painel frontal com textura escovada
    auto f = face.toFloat();
    g.setColour (col::panel);
    g.fillRect (f);
    g.setColour (juce::Colours::white.withAlpha (0.012f));
    for (float y = f.getY(); y < f.getBottom(); y += 3.0f)
        g.fillRect (f.getX(), y, f.getWidth(), 1.0f);
    g.setColour (juce::Colours::white.withAlpha (0.06f));
    g.drawHorizontalLine ((int) f.getY(), f.getX(), f.getRight());

    for (auto c : { juce::Point<float> (f.getX() + 13.0f, 11.0f), juce::Point<float> (f.getRight() - 13.0f, 11.0f),
                    juce::Point<float> (f.getX() + 13.0f, f.getBottom() - 11.0f), juce::Point<float> (f.getRight() - 13.0f, f.getBottom() - 11.0f) })
        paintScrew (g, c);

    paintHeader (g);

    paintSection (g, filterSec.toFloat(), "VCF");
    paintSection (g, satSec.toFloat(), "SAT");
    paintSection (g, modSec.toFloat(), "MOD");
    paintSection (g, seqSec.toFloat(), "SEQ");
    paintSection (g, outSec.toFloat(), "OUT");

    // SAT: rótulo da fileira de modelos e descrição
    {
        const int st = satType.getSelectedValue();
        const char* rowLabel = st == 1 ? "FITA" : st == 2 ? "VÁLVULA" : st == 3 ? "NÚCLEO" : "";
        const auto sub = tube.getBounds().toFloat();
        drawPrint (g, T (rowLabel), juce::Rectangle<float> ((float) satSec.getX() + 18.0f, sub.getY(), 70.0f, sub.getHeight() - 4.0f),
                   8.0f, col::printDim, juce::Justification::centredLeft);
        const int idx = st == 1 ? tape.getSelectedValue() : st == 2 ? tube.getSelectedValue() : st == 3 ? core.getSelectedValue() : 0;
        g.setColour (col::printDim);
        g.setFont (sans (14.0f));
        g.drawText (T (satDescriptions[juce::jlimit (0, 3, st)][juce::jlimit (0, 3, idx)]),
                    juce::Rectangle<float> (sub.getX(), sub.getBottom() + 4.0f, (float) satSec.getRight() - 18.0f - sub.getX(), 18.0f),
                    juce::Justification::centredLeft);
    }

    // separadores serigrafados
    g.setColour (col::print.withAlpha (0.2f));
    const auto mtx = matrix.getBounds();
    g.fillRect (juce::Rectangle<float> ((float) modSec.getX() + 16.0f, (float) mtx.getY() - 8.0f, (float) modSec.getWidth() - 32.0f, 1.5f));
    const auto seqBottom = seqGlide.getBounds();
    g.fillRect (juce::Rectangle<float> ((float) seqSec.getX() + 16.0f, (float) seqBottom.getY() - 6.0f, (float) seqSec.getWidth() - 32.0f, 1.5f));
    const auto outRows = stereoMod.getBounds();
    g.fillRect (juce::Rectangle<float> ((float) outSec.getX() + 14.0f, (float) outRows.getY() - 10.0f, (float) outSec.getWidth() - 28.0f, 1.5f));

    // OUT: rótulos das fileiras
    auto rowLabel = [&] (juce::Component& c, const juce::String& s)
    {
        drawPrint (g, s, juce::Rectangle<float> ((float) outSec.getX() + 16.0f, (float) c.getY(), 70.0f, (float) c.getHeight() - 4.0f),
                   8.0f, col::printDim, juce::Justification::centredLeft);
    };
    rowLabel (stereoMod, T ("L ≠ R"));
    rowLabel (msMode, "MODO");
    rowLabel (msTarget, "ALVO");

    if (modSource == 2)
    {
        g.setColour (col::printDim);
        g.setFont (sans (14.0f));
        g.drawFittedText (T ("Os passos ficam na seção SEQ. Aqui você liga os pinos da linha SEQ na matriz."),
                          lfoSync.getBounds().withRight (modSec.getRight() - 18), juce::Justification::centredLeft, 2);
    }
}

void BrasaContent::paintHeader (juce::Graphics& g)
{
    auto h = header.toFloat();
    g.setColour (col::print.withAlpha (0.35f));
    g.fillRect (h.getX(), h.getBottom() - 1.5f, h.getWidth(), 1.5f);

    auto brand = h.withTrimmedLeft (14.0f).withWidth (360.0f);
    drawPrint (g, "BRASA", brand.withTrimmedBottom (22.0f).withTrimmedTop (6.0f), 26.0f, col::print, juce::Justification::bottomLeft, 0.3f);
    drawPrint (g, T ("PENTA FILTER · SATURAÇÃO · SEQUÊNCIA"), brand.withTrimmedTop (h.getHeight() - 26.0f).withHeight (14.0f),
               9.0f, col::printDim, juce::Justification::centredLeft, 0.3f);

    // fluxo de sinal serigrafado: IN → SAT → VCF → SAT → OUT
    const int st = satType.getSelectedValue();
    const bool pre = satPos.getSelectedValue() == 0;
    struct Block { const char* name; int state; };   // 0 contorno, 1 aceso, 2 inativo
    const Block blocks[] = { { "IN", 0 }, { "SAT", st != 0 && pre ? 1 : 2 }, { "VCF", 0 }, { "SAT", st != 0 && ! pre ? 1 : 2 }, { "OUT", 0 } };
    auto fnt = display (9.0f).withExtraKerningFactor (0.12f);
    float total = 0.0f;
    float widths[5];
    for (int i = 0; i < 5; ++i) { widths[i] = juce::GlyphArrangement::getStringWidth (fnt, blocks[i].name) + 20.0f; total += widths[i]; }
    const float link = 24.0f;
    total += link * 4.0f;
    float x = h.getCentreX() - total * 0.5f + 10.0f;
    const float y = h.getCentreY() - 13.0f;
    for (int i = 0; i < 5; ++i)
    {
        auto b = juce::Rectangle<float> (x, y, widths[i], 24.0f);
        const float dashes[] = { 3.0f, 3.0f };
        if (blocks[i].state == 1)
        {
            g.setColour (col::print);
            g.fillRect (b);
            g.setColour (col::panel);
        }
        else if (blocks[i].state == 2)
        {
            g.setColour (col::print.withAlpha (0.35f));
            g.drawDashedLine ({ b.getX(), b.getY(), b.getRight(), b.getY() }, dashes, 2, 1.5f);
            g.drawDashedLine ({ b.getX(), b.getBottom(), b.getRight(), b.getBottom() }, dashes, 2, 1.5f);
            g.drawDashedLine ({ b.getX(), b.getY(), b.getX(), b.getBottom() }, dashes, 2, 1.5f);
            g.drawDashedLine ({ b.getRight(), b.getY(), b.getRight(), b.getBottom() }, dashes, 2, 1.5f);
            g.setColour (col::printDim);
        }
        else
        {
            g.setColour (col::print.withAlpha (0.7f));
            g.drawRect (b, 1.5f);
            g.setColour (col::print);
        }
        g.setFont (fnt);
        g.drawText (blocks[i].name, b, juce::Justification::centred, false);
        x = b.getRight();
        if (i < 4)
        {
            g.setColour (col::print.withAlpha (0.7f));
            g.fillRect (x, b.getCentreY() - 0.75f, link, 1.5f);
            x += link;
        }
    }

    // sobreamostragem e latência
    auto info = juce::Rectangle<float> ((float) ab.getX() - 200.0f, h.getY() + 14.0f, 186.0f, h.getHeight() - 28.0f);
    drawPhosphorText (g, T ("4× · FASE LINEAR"), info.withHeight (18.0f), 14.0f, juce::Justification::right);
    drawPrint (g, juce::String (proc.latencySamples.load()) + " AMOSTRAS", info.withTrimmedTop (20.0f), 8.0f, col::printDim, juce::Justification::right, 0.2f);
}

//==============================================================================
void BrasaContent::resized()
{
    face = { 30, 0, 1220, 800 };
    auto inner = face.reduced (20, 18);
    header = inner.removeFromTop (64);
    inner.removeFromTop (16);

    auto row1 = inner.removeFromTop (326);
    filterSec = row1.removeFromLeft (712);
    row1.removeFromLeft (14);
    satSec = row1;

    inner.removeFromTop (16);
    modSec = inner.removeFromLeft (454);
    inner.removeFromLeft (14);
    seqSec = inner.removeFromLeft (414);
    inner.removeFromLeft (14);
    outSec = inner;

    // cabeçalho
    {
        auto h = header.reduced (14, 0);
        bypass.setBounds (h.removeFromRight (64).withSizeKeepingCentre (64, 48));
        h.removeFromRight (22);
        ab.setBounds (h.removeFromRight (90).withSizeKeepingCentre (90, 34));
    }

    // VCF
    {
        auto r = filterSec.withTrimmedTop (22).withTrimmedBottom (14).reduced (18, 0);
        auto keys = r.removeFromTop (34);
        filterMode.setBounds (keys.removeFromRight (150));
        keys.removeFromRight (16);
        filterType.setBounds (keys.removeFromLeft (440));
        r.removeFromTop (10);

        auto knobs = r.removeFromRight (236);
        r.removeFromRight (14);
        curve.setBounds (r);
        cleanSlope.setBounds (r.getRight() - 150, r.getBottom() - 54, 130, 34);

        const int cw = knobs.getWidth() / 2, chh = knobs.getHeight() / 2;
        cutoff.setBounds (knobs.getX(),      knobs.getY(),        cw, chh);
        reso.setBounds   (knobs.getX() + cw, knobs.getY(),        cw, chh);
        drive.setBounds  (knobs.getX(),      knobs.getY() + chh,  cw, chh);
        grave.setBounds  (knobs.getX() + cw, knobs.getY() + chh,  cw, chh);
    }

    // SAT
    {
        auto r = satSec.withTrimmedTop (22).withTrimmedBottom (14).reduced (18, 0);
        auto keys = r.removeFromTop (34);
        satPos.setBounds (keys.removeFromRight (112));
        keys.removeFromRight (12);
        satType.setBounds (keys);
        r.removeFromTop (12);
        auto sub = r.removeFromTop (34).withTrimmedLeft (72);
        tube.setBounds (sub);
        tape.setBounds (sub.withWidth (sub.getWidth() * 3 / 4));
        core.setBounds (sub.withWidth (sub.getWidth() / 2));
        r.removeFromTop (30);
        satDrive.setBounds (r.removeFromLeft (104).withSizeKeepingCentre (104, 112));
        r.removeFromLeft (14);
        vu.setBounds (r.withSizeKeepingCentre (r.getWidth(), juce::jmin (r.getHeight(), 136)));
    }

    // MOD
    {
        auto r = modSec.withTrimmedTop (22).withTrimmedBottom (12).reduced (16, 0);
        auto keys = r.removeFromTop (34);
        modTabs.setBounds (keys.removeFromLeft (168));
        lfoShape.setBounds (keys.removeFromRight (232));
        r.removeFromTop (8);

        auto screenRow = r.removeFromTop (96);
        auto side = screenRow.removeFromRight (128);
        screenRow.removeFromRight (6);
        modView.setBounds (screenRow);
        lfoRate.setBounds (side.removeFromTop (48));
        lfoDiv.setBounds (lfoRate.getBounds());
        envAtk.setBounds (lfoRate.getBounds());
        lfoPhase.setBounds (side.withTrimmedTop (0).removeFromTop (48));
        envRel.setBounds (lfoPhase.getBounds());
        r.removeFromTop (6);

        auto row = r.removeFromTop (40);
        lfoSync.setBounds (row.removeFromLeft (84).withSizeKeepingCentre (84, 34));
        row.removeFromLeft (14);
        lfoSmooth.setBounds (row.removeFromLeft (140));
        r.removeFromTop (16);
        matrix.setBounds (r);
    }

    // SEQ
    {
        auto r = seqSec.withTrimmedTop (22).withTrimmedBottom (12).reduced (16, 0);
        auto keys = r.removeFromTop (34);
        seqOn.setBounds (keys.removeFromLeft (100));
        seqDiv.setBounds (keys.removeFromRight (214));
        r.removeFromTop (10);
        auto bottom = r.removeFromBottom (44);
        r.removeFromBottom (14);
        seqLanes.setBounds (r);
        seqGlide.setBounds (bottom.removeFromLeft (120));
        seqDepth.setBounds (bottom.removeFromLeft (140));
        seqLink.setBounds (bottom.removeFromRight (126).withSizeKeepingCentre (126, 34));
    }

    // OUT
    {
        auto r = outSec.withTrimmedTop (22).withTrimmedBottom (12).reduced (14, 0);
        auto knobs = r.removeFromTop (88);
        const int w = knobs.getWidth() / 3;
        spread.setBounds (knobs.removeFromLeft (w));
        mix.setBounds (knobs.removeFromLeft (w));
        output.setBounds (knobs);
        r.removeFromTop (20);

        auto rowRight = [&r] (int width)
        {
            auto row = r.removeFromTop (34);
            r.removeFromTop (8);
            return row.removeFromRight (width);
        };
        stereoMod.setBounds (rowRight (160));
        msMode.setBounds (rowRight (120));
        msTarget.setBounds (rowRight (176));
        auto bass = r.removeFromTop (40);
        bassOn.setBounds (bass.removeFromLeft (128).withSizeKeepingCentre (128, 34));
        bass.removeFromLeft (8);
        bassFreq.setBounds (bass);
    }
}

//==============================================================================
void BrasaContent::updateVisibility()
{
    const bool clean = filterType.getSelectedValue() == 4;
    cleanSlope.setVisible (clean);
    reso.setEnabled (! clean);
    grave.setEnabled (! clean);

    const int st = satType.getSelectedValue();
    tape.setVisible (st == 1);
    tube.setVisible (st == 2);
    core.setVisible (st == 3);
    satDrive.setEnabled (st != 0);
    satPos.setEnabled (st != 0);

    const bool lfoTab = modSource == 0, envTab = modSource == 1;
    const bool sync = lfoSync.isOn();
    lfoShape.setVisible (lfoTab);
    lfoSync.setVisible (lfoTab);
    lfoSmooth.setVisible (lfoTab);
    lfoRate.setVisible (lfoTab && ! sync);
    lfoDiv.setVisible (lfoTab && sync);
    lfoPhase.setVisible (lfoTab);
    envAtk.setVisible (envTab);
    envRel.setVisible (envTab);

    const bool stereo = stereoMod.isOn();
    lfoPhase.setEnabled (stereo);
    seqLink.setEnabled (stereo);

    msTarget.setEnabled (msMode.getSelectedValue() == 1);
    bassFreq.setEnabled (bassOn.isOn());
}

// arco âmbar: faixa total que a modulação pode percorrer em cada botão
void BrasaContent::updateModRings()
{
    auto& st = proc.apvts;
    auto range = [&] (int dst, float& lo, float& hi)
    {
        lo = hi = 0.0f;
        for (int s = 0; s < 3; ++s)
        {
            if (s == 2 && st.getRawParameterValue (IDs::seqOn)->load() < 0.5f) continue;
            const float a = st.getRawParameterValue (IDs::modAmount (s, dst))->load();
            if (s == 1) { lo += juce::jmin (0.0f, a); hi += juce::jmax (0.0f, a); }   // envelope é unipolar
            else        { lo -= std::abs (a);       hi += std::abs (a); }
        }
    };

    auto apply = [&] (Knob& k, const char* id, int dst, float scale, bool octaves)
    {
        auto* p = st.getParameter (id);
        const float base = p->convertFrom0to1 (p->getValue());
        float lo, hi;
        range (dst, lo, hi);
        if (std::abs (lo) < 1.0e-6f && std::abs (hi) < 1.0e-6f) { k.setModRange (0.0f, 0.0f); return; }
        const auto& r = p->getNormalisableRange();
        const float vLo = octaves ? base * std::exp2 (lo * scale) : base + lo * scale;
        const float vHi = octaves ? base * std::exp2 (hi * scale) : base + hi * scale;
        k.setModRange (p->convertTo0to1 (juce::jlimit (r.start, r.end, vLo)),
                       p->convertTo0to1 (juce::jlimit (r.start, r.end, vHi)));
    };

    apply (cutoff,   IDs::cutoff,   (int) ModDest::cutoff, 4.0f,  true);
    apply (reso,     IDs::reso,     (int) ModDest::reso,   1.0f,  false);
    apply (drive,    IDs::drive,    (int) ModDest::drive,  24.0f, false);
    apply (satDrive, IDs::satDrive, (int) ModDest::sat,    24.0f, false);
    apply (mix,      IDs::mix,      (int) ModDest::mix,    1.0f,  false);
}

void BrasaContent::timerCallback()
{
    curve.tick();
    modView.repaint();
    seqLanes.repaint();
    matrix.repaint();
    vu.setLevel (proc.uiHeat.load());
    updateModRings();
    updateVisibility();
    repaint (header);
    repaint (satSec);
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
