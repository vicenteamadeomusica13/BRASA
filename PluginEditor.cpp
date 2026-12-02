#include "PluginEditor.h"

using namespace ui;

namespace
{
    const char* satDescriptions[4][5] = {
        { "Sem saturação", "", "", "", "" },
        { "Fita 7.5 ips · grave gordo, agudo macio", "Fita 15 ips · equilíbrio clássico", "Fita 30 ips · aberta, punch preciso", "", "" },
        { "12AX7 · triodo de pré, harmônicos pares", "12AT7 · triodo médio, limpo e macio", "EL34 · pentodo, médios agressivos",
          "6L6 · pentodo, redondo com headroom", "6386 · variable-mu (Fairchild 670), macia e progressiva" },
        { "Núcleo de níquel · rápido e aberto", "Núcleo de aço · grave denso e escuro", "", "", "" }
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
      reso (p.apvts, IDs::reso, "Resson."),
      drive (p.apvts, IDs::drive, "Drive"),
      cutoffR (p.apvts, IDs::cutoffR, "Cutoff · R"),
      resoR (p.apvts, IDs::resoR, "Resson. · R"),
      driveR (p.apvts, IDs::driveR, "Drive · R"),
      grave (p.apvts, IDs::grave, "Grave"),

      satType (prm (IDs::satType), { "OFF", "FITA", T ("VÁLVULA"), "TRAFO" }),
      satPos (prm (IDs::satPos), { T ("PRÉ"), T ("PÓS") }),
      tube (prm (IDs::tube), { "12AX7", "12AT7", "EL34", "6L6", "6386" }),
      tape (prm (IDs::tape), { "7.5 IPS", "15 IPS", "30 IPS" }),
      core (prm (IDs::core), { T ("NÍQUEL"), T ("AÇO") }),
      satDrive (p.apvts, IDs::satDrive, "Drive"),

      lfoViewL (p, 0), lfoViewR (p, 1),
      lfoDivL (p.apvts, IDs::lfoDiv, "Taxa"),
      lfoDepthL (p.apvts, IDs::lfoDepth, "Prof."),
      lfoDivR (p.apvts, IDs::lfoDivR, "Taxa"),
      lfoDepthR (p.apvts, IDs::lfoDepthR, "Prof."),
      lfoShapeL (prm (IDs::lfoShape), { "1", "2", "3", "4", "5" }),
      lfoShapeR (prm (IDs::lfoShapeR), { "1", "2", "3", "4", "5" }),

      seqOn (prm (IDs::seqOn), "SEQ ON"),
      seqDiv (prm (IDs::seqDiv), { "1/8", "1/16", "1/32", "1/8T" }, { 5, 6, 7, 9 }),
      seqLanes (p),
      seqGlide (p.apvts, IDs::seqGlide, "Glide", Knob::Layout::horizontal),
      seqDepth (p.apvts, IDs::modAmount (2, 0), "Prof. cutoff", Knob::Layout::horizontal),

      mix (p.apvts, IDs::mix, "Mix"),
      output (p.apvts, IDs::output, T ("Saída")),
      bassFreq (p.apvts, IDs::bassFreq, "Freq.", Knob::Layout::horizontal),
      bassOn (prm (IDs::bassOn), "PROT. GRAVE")
{
    setLookAndFeel (&lnf);

    lfoShapeL.setIconPainter (paintWaveIcon);
    lfoShapeR.setIconPainter (paintWaveIcon);

    for (auto* k : { &cutoff, &reso, &drive, &cutoffR, &resoR, &driveR, &grave }) k->setKnobSize (62);
    satDrive.setKnobSize (68);
    for (auto* k : { &lfoDivL, &lfoDepthL, &lfoDivR, &lfoDepthR }) k->setKnobSize (36);
    for (auto* k : { &seqGlide, &seqDepth, &bassFreq }) k->setKnobSize (36);
    for (auto* k : { &mix, &output }) k->setKnobSize (54);

    juce::Component* all[] = { &autoGain, &ab, &bypass,
                               &filterType, &filterMode, &curve, &cleanSlope, &linkMode, &msMode, &sideTabs,
                               &cutoff, &reso, &drive, &cutoffR, &resoR, &driveR, &grave,
                               &satType, &satPos, &tube, &tape, &core, &satDrive, &tubeGlow,
                               &lfoViewL, &lfoViewR, &lfoDivL, &lfoDepthL, &lfoDivR, &lfoDepthR, &lfoShapeL, &lfoShapeR,
                               &seqOn, &seqDiv, &seqLanes, &seqGlide, &seqDepth,
                               &mix, &output, &bassFreq, &bassOn };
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

    autoGain.setTooltip (T ("AUTO GAIN\nMantém o volume de saída igual ao de entrada, para comparar com o bypass de forma justa."));
    ab.setTooltip (T ("A / B\nCompare dois ajustes diferentes."));
    bypass.setTooltip (T ("BYPASS\nAlavanca para cima = ligado. Para baixo = sinal original."));

    filterType.setTips ({
        T ("RUBBER — diode ladder (estilo Roland TB-303)\nRessonância elástica, \"chiclete\". Ótimo para acid e squelch; não pesa no grave."),
        T ("LADDER — transistor ladder (estilo Moog)\n24 dB/oct encorpado e cheio. Auto-oscila afinado no máximo da ressonância."),
        T ("SCREAM — Sallen-Key com diodo (estilo Korg MS-20)\n12 dB/oct. A ressonância grita e satura em vez de explodir."),
        T ("CREAM — cascata OTA (chip SSM2040, Kobol / Prophet-5)\n24 dB/oct com ressonância mais redonda e cremosa."),
        T ("CLEAN — filtro linear\nSem ressonância e sem cor. Corte suave de 6 ou 12 dB/oct, como filtro de DJ ou de master.") });
    filterMode.setTips ({ T ("LP — passa-baixas\nCorta os agudos acima do cutoff."),
                          T ("BP — passa-banda\nDeixa passar só a faixa em volta do cutoff."),
                          T ("HP — passa-altas\nCorta os graves abaixo do cutoff.") });
    cleanSlope.setTips ({ T ("6 dB/oct\nCorte bem suave, quase transparente."), T ("12 dB/oct\nCorte suave e mais definido, sem pico.") });
    linkMode.setTips ({ T ("LINK\nUm filtro só controla os dois lados."),
                        T ("DUAL\nL e R viram dois filtros independentes, cada um com seu cutoff, ressonância, drive e LFO.") });
    msMode.setTips ({ T ("L/R\nNo DUAL, um filtro para a esquerda e outro para a direita."),
                      T ("M/S\nNo DUAL, um filtro para o meio (mono) e outro para os lados.") });
    sideTabs.setTips ({ T ("EDITAR L\nOs botões do VCF e do LFO mostram o lado L (ou o meio, em M/S)."),
                        T ("EDITAR R\nOs botões do VCF e do LFO mostram o lado R (ou os lados, em M/S).") });
    for (auto* k : { &cutoff, &cutoffR }) k->setTip (T ("CUTOFF\nFrequência de corte do filtro (20 Hz a 20 kHz)."));
    for (auto* k : { &reso, &resoR }) k->setTip (T ("RESSONÂNCIA\nRealça a região do corte. No máximo, Ladder, Scream e Cream auto-oscilam."));
    for (auto* k : { &drive, &driveR }) k->setTip (T ("DRIVE do filtro\nEmpurra o sinal dentro do próprio filtro: a ressonância comprime e quebra. Em zero não colore."));
    grave.setTip (T ("GRAVE\nRepõe o grave que a ressonância rouba. 0% = comportamento original, 100% = grave intacto."));

    satType.setTips ({
        T ("OFF\nSem saturação."),
        T ("FITA — gravador de rolo\nCompressão macia, head bump no grave e agudo arredondado."),
        T ("VÁLVULA — estágio valvulado\nHarmônicos e calor; escolha o modelo de válvula abaixo."),
        T ("TRAFO — transformador de áudio\nSatura principalmente o grave, dá densidade e peso.") });
    satPos.setTips ({ T ("PRÉ — antes do filtro\nA saturação gera harmônicos e o filtro esculpe depois."),
                      T ("PÓS — depois do filtro\nA saturação colore o som já filtrado (inclusive a ressonância).") });
    tube.setTips ({ T ("12AX7 — triodo de pré, ganho alto\nAssimétrico, harmônicos pares; quente e cheio."),
                    T ("12AT7 — triodo de ganho médio\nMais limpo e macio, satura com delicadeza."),
                    T ("EL34 — pentodo de potência (britânico)\nJoelho duro, harmônicos ímpares, médios agressivos."),
                    T ("6L6 — pentodo de potência (americano)\nMais headroom, redondo e encorpado."),
                    T ("6386 — triodo variable-mu (Fairchild 670)\nO ganho cai aos poucos com o nível: saturação muito macia e progressiva.") });
    tape.setTips ({ T ("7.5 IPS\nVelocidade baixa: grave gordo, agudo mais escuro."),
                    T ("15 IPS\nO equilíbrio clássico de estúdio."),
                    T ("30 IPS\nVelocidade alta: aberta, punch preciso.") });
    core.setTips ({ T ("NÍQUEL\nNúcleo rápido e aberto; satura pouco o grave."),
                    T ("AÇO\nNúcleo denso: grave mais comprimido, escuro e pesado.") });
    satDrive.setTip (T ("DRIVE da saturação\nQuanto a fita/válvula/trafo é empurrado. O volume é compensado automaticamente."));
    tubeGlow.setTooltip (T ("CALOR\nO filamento acende conforme a saturação esquenta."));

    for (auto* k : { &lfoDivL, &lfoDivR }) k->setTip (T ("TAXA\nVelocidade do LFO, no tempo do DAW."));
    for (auto* k : { &lfoDepthL, &lfoDepthR }) k->setTip (T ("PROFUNDIDADE\nQuanto o LFO move o cutoff, em oitavas. No meio = desligado."));
    for (auto* s : { &lfoShapeL, &lfoShapeR })
        s->setTips ({ T ("Seno"), T ("Triângulo"), T ("Serra"), T ("Quadrada"), T ("Aleatório (sample & hold)") });

    seqOn.setTooltip (T ("SEQ ON\nLiga o sequenciador de 8 passos (no DUAL, L e R têm linhas próprias)."));
    seqDiv.setTips ({ T ("1/8"), T ("1/16"), T ("1/32"), T ("1/8 tercina") });
    seqLanes.setTooltip (T ("PASSOS\nArraste para desenhar cada passo; duplo clique zera."));
    seqGlide.setTip (T ("GLIDE\nDesliza de um passo para o outro em vez de pular."));
    seqDepth.setTip (T ("PROF. CUTOFF\nQuanto a sequência move o cutoff."));

    mix.setTip (T ("MIX\nProporção entre o sinal original e o processado (sem cancelamento de fase)."));
    output.setTip (T ("SAÍDA\nVolume final."));
    bassOn.setTooltip (T ("PROTEÇÃO DE GRAVE\nAbaixo da frequência escolhida o sinal não passa por filtro nem saturação."));
    bassFreq.setTip (T ("FREQ.\nAté onde o grave fica protegido."));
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
        drawPrint (g, T ("ESTÉREO"), b.withX (b.getX() + 10.0f).withWidth (70.0f), 8.0f, col::printDim, juce::Justification::centredLeft);
        if (sideTabs.isVisible())
            drawPrint (g, "EDITANDO", juce::Rectangle<float> ((float) sideTabs.getX() - 86.0f, b.getY(), 80.0f, b.getHeight()),
                       8.0f, col::printDim, juce::Justification::centredRight);
    }

    // SAT: descrição do modelo
    {
        const int st = satType.getSelectedValue();
        const int idx = st == 1 ? tape.getSelectedValue() : st == 2 ? tube.getSelectedValue() : st == 3 ? core.getSelectedValue() : 0;
        const auto sub = tube.getBounds().toFloat();
        g.setColour (col::printDim);
        g.setFont (sans (14.0f));
        g.drawText (T (satDescriptions[juce::jlimit (0, 3, st)][juce::jlimit (0, 4, idx)]),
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
        drawPrint (g, dual ? (editSide == 0 ? T ("FORMA · L") : T ("FORMA · R")) : T ("FORMA"),
                   juce::Rectangle<float> ((float) lfoSec.getX() + 16.0f, sh.getY(), 100.0f, sh.getHeight() - 4.0f),
                   8.0f, col::printDim, juce::Justification::centredLeft);
    }

    // separadores
    g.setColour (col::print.withAlpha (0.2f));
    g.fillRect (juce::Rectangle<float> ((float) seqSec.getX() + 16.0f, (float) seqGlide.getY() - 6.0f, (float) seqSec.getWidth() - 32.0f, 1.5f));
    g.fillRect (juce::Rectangle<float> ((float) outSec.getX() + 14.0f, (float) bassOn.getY() - 12.0f, (float) outSec.getWidth() - 28.0f, 1.5f));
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

        auto knobs = r.removeFromRight (236);
        r.removeFromRight (14);
        curve.setBounds (r);
        cleanSlope.setBounds (r.getRight() - 150, r.getBottom() - 54, 130, 34);

        const int cw = knobs.getWidth() / 2, chh = knobs.getHeight() / 2;
        const juce::Rectangle<int> cells[4] = { { knobs.getX(), knobs.getY(), cw, chh }, { knobs.getX() + cw, knobs.getY(), cw, chh },
                                                { knobs.getX(), knobs.getY() + chh, cw, chh }, { knobs.getX() + cw, knobs.getY() + chh, cw, chh } };
        cutoff.setBounds (cells[0]);  cutoffR.setBounds (cells[0]);
        reso.setBounds (cells[1]);    resoR.setBounds (cells[1]);
        drive.setBounds (cells[2]);   driveR.setBounds (cells[2]);
        grave.setBounds (cells[3]);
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
        core.setBounds (sub.withWidth (sub.getWidth() * 2 / 5));
        r.removeFromTop (28);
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
        seqGlide.setBounds (bottom.removeFromLeft (140));
        seqDepth.setBounds (bottom.removeFromLeft (170));
    }

    // OUT
    {
        auto r = outSec.withTrimmedTop (24).withTrimmedBottom (12).reduced (12, 0);
        auto knobs = r.removeFromTop (100);
        const int w = knobs.getWidth() / 2;
        mix.setBounds (knobs.removeFromLeft (w));
        output.setBounds (knobs);
        r.removeFromTop (26);
        bassOn.setBounds (r.removeFromTop (34).withSizeKeepingCentre (140, 34));
        r.removeFromTop (8);
        bassFreq.setBounds (r.removeFromTop (44).withSizeKeepingCentre (130, 44));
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
    core.setVisible (st == 3);
    satDrive.setEnabled (st != 0);
    satPos.setEnabled (st != 0);

    bassFreq.setEnabled (bassOn.isOn());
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
    tubeGlow.setState (satType.getSelectedValue(), proc.uiHeat.load());
    updateModRings();
    updateVisibility();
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
