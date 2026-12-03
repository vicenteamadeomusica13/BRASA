#pragma once
// Brasa — telas e controles especiais: curva do filtro + analisador, LFO/envelope,
// matriz de pinos, faders da sequência e VU de calor.

#include "UI.h"
#include "PluginProcessor.h"
#include <complex>

namespace ui
{
using cd = std::complex<double>;

//==============================================================================
// Resposta linear aproximada de cada modelo (só para desenhar a curva)
inline cd filterResponse (double f, int type, int mode, double res, double grave, bool slope12, double fc)
{
    const cd j (0.0, 1.0);
    const cd s = j * (f / fc);
    const cd one (1.0, 0.0);

    if (type == 0 || type == 1 || type == 3)   // Rubber, Ladder, Cream (4 polos)
    {
        const double kMax = type == 0 ? 4.0 : (type == 1 ? 4.3 : 4.15);
        const double k = res * kMax;
        const double b = mode == 2 ? 0.0 : grave;
        const cd h1 = one / (one + s);
        const cd h4 = h1 * h1 * h1 * h1;
        cd u;
        if (type == 0)
        {
            const cd sh = j * (f / 110.0);
            const cd hp = sh / (one + sh);
            u = (one + k * b * hp) / (one + k * hp * h4);
        }
        else
            u = (one + k * b) / (one + k * h4);

        switch (mode)
        {
            case 1:  return type == 0 ? 2.5 * u * (h1 * h1 - h4) : 4.0 * u * (h1 * h1 - 2.0 * h1 * h1 * h1 + h4);
            case 2:  return type == 0 ? u * (one - h4) : u * std::pow (one - h1, 4);
            default: return u * h4;
        }
    }

    if (type == 4 && ! slope12 && mode != 1)   // Clean 6 dB
        return mode == 2 ? s / (one + s) : one / (one + s);

    const double R = type == 2 ? juce::jmax (0.03, 1.0 - res * 1.06) : 0.70710678;
    const cd d = s * s + 2.0 * R * s + one;
    switch (mode)
    {
        case 1:  return (type == 4 ? 2.0 * R : 1.0) * s / d;
        case 2:  return s * s / d;
        default: return one / d;
    }
}

//==============================================================================
// Tela de fósforo com a curva do filtro (L e R) e o espectro da saída ao fundo
class CurveView : public juce::Component
{
public:
    explicit CurveView (BrasaProcessor& p) : proc (p), fft (fftOrder), window (fftSize, juce::dsp::WindowingFunction<float>::hann)
    {
        smoothed.fill (-120.0f);
        setInterceptsMouseClicks (false, true);
    }

    void tick()
    {
        std::array<float, fftSize * 2> data {};
        proc.analyzerOut.copyLatest (data.data(), fftSize);
        window.multiplyWithWindowingTable (data.data(), fftSize);
        fft.performFrequencyOnlyForwardTransform (data.data());
        const float norm = 4.0f / (float) fftSize;
        for (int i = 0; i < fftSize / 2; ++i)
        {
            const float db = juce::Decibels::gainToDecibels (data[(size_t) i] * norm, -120.0f);
            auto& sm = smoothed[(size_t) i];
            sm = db > sm ? db : sm + (db - sm) * 0.18f;
        }
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (7.0f);
        paintScreenBase (g, r);
        auto plot = r.reduced (2.0f);
        const double sr = proc.getSampleRate() > 0 ? proc.getSampleRate() : 44100.0;

        // grade
        g.setColour (col::amber.withAlpha (0.10f));
        for (double f : { 100.0, 1000.0, 10000.0 })
            g.drawVerticalLine ((int) xForFreq (f, plot), plot.getY(), plot.getBottom());
        for (float db : { 12.0f, 0.0f, -12.0f, -24.0f, -36.0f })
            g.drawHorizontalLine ((int) yForDb (db, plot), plot.getX(), plot.getRight());

        // espectro
        {
            juce::Path spec;
            spec.startNewSubPath (plot.getX(), plot.getBottom());
            const int cols = (int) plot.getWidth();
            for (int x = 0; x < cols; x += 2)
            {
                const double f0 = freqForX (plot.getX() + (float) x, plot), f1 = freqForX (plot.getX() + (float) x + 2.0f, plot);
                const int b0 = juce::jlimit (1, fftSize / 2 - 1, (int) (f0 / sr * fftSize));
                const int b1 = juce::jlimit (b0, fftSize / 2 - 1, (int) (f1 / sr * fftSize));
                float mx = -120.0f;
                for (int b = b0; b <= b1; ++b) mx = juce::jmax (mx, smoothed[(size_t) b]);
                const float y = juce::jmap (juce::jlimit (-90.0f, 0.0f, mx), -90.0f, 0.0f, plot.getBottom(), plot.getY() + plot.getHeight() * 0.15f);
                spec.lineTo (plot.getX() + (float) x, y);
            }
            spec.lineTo (plot.getRight(), plot.getBottom());
            spec.closeSubPath();
            g.setColour (col::amber.withAlpha (0.09f));
            g.fillPath (spec);
        }

        // curvas
        auto& st = proc.apvts;
        const int type = juce::roundToInt (st.getRawParameterValue (IDs::type)->load());
        const int mode = juce::roundToInt (st.getRawParameterValue (IDs::mode)->load());
        const bool slope12 = juce::roundToInt (st.getRawParameterValue (IDs::slope)->load()) == 1;
        const double grave = st.getRawParameterValue (IDs::grave)->load();
        const bool bassOn = st.getRawParameterValue (IDs::bassOn)->load() > 0.5f;
        const double bassF = st.getRawParameterValue (IDs::bassFreq)->load();
        const bool bypass = st.getRawParameterValue (IDs::bypass)->load() > 0.5f;

        for (int ch = 1; ch >= 0; --ch)
        {
            const double fc  = proc.uiCutoffHz[ch].load();
            const double res = proc.uiModValue[ch][(int) ModDest::reso].load();
            const double mix = proc.uiModValue[ch][(int) ModDest::mix].load();

            juce::Path curve;
            const int cols = (int) plot.getWidth();
            for (int x = 0; x <= cols; x += 2)
            {
                const double f = freqForX (plot.getX() + (float) x, plot);
                cd h = filterResponse (f, type, mode, res, grave, slope12, fc);
                if (bassOn)
                {
                    const cd j (0.0, 1.0), one (1.0, 0.0);
                    const cd sx = j * (f / bassF);
                    const cd bw = one / (one + std::sqrt (2.0) * sx + sx * sx);
                    h = bw * bw + (sx * sx * bw) * (sx * sx * bw) * h;
                }
                h = (1.0 - mix) + mix * h;
                if (bypass) h = cd (1.0, 0.0);
                const float db = (float) juce::Decibels::gainToDecibels (std::abs (h), -100.0);
                const float y = yForDb (juce::jlimit (-60.0f, 30.0f, db), plot);
                if (x == 0) curve.startNewSubPath (plot.getX(), y);
                else        curve.lineTo (plot.getX() + (float) x, y);
            }

            if (ch == 0)
                strokePhosphor (g, curve, 2.0f);
            else
            {
                juce::Path dashed;
                const float dashes[] = { 4.0f, 4.0f };
                juce::PathStrokeType (1.4f).createDashedStroke (dashed, curve, dashes, 2);
                g.setColour (col::amber.withAlpha (0.45f));
                g.fillPath (dashed);
            }
        }

        if (bassOn)
        {
            const float xb = xForFreq (bassF, plot);
            g.setColour (col::amber.withAlpha (0.06f));
            g.fillRect (juce::Rectangle<float> (plot.getX(), plot.getY(), xb - plot.getX(), plot.getHeight()));
            g.setColour (col::amber.withAlpha (0.5f));
            const float dashes[] = { 3.0f, 3.0f };
            g.drawDashedLine ({ xb, plot.getY(), xb, plot.getBottom() }, dashes, 2, 1.0f);
        }

        static const char* names[] = { "RUBBER", "LADDER", "SCREAM", "CREAM", "CLEAN" };
        static const char* slopes[] = { "18-24 dB", "24 dB", "12 dB", "24 dB", "" };
        static const char* modes[] = { "LP", "BP", "HP" };
        juce::String tag = juce::String (names[juce::jlimit (0, 4, type)]) + juce::String::fromUTF8 (" · ")
                               + (type == 4 ? juce::String (slope12 ? "12 dB" : "6 dB") : juce::String (slopes[juce::jlimit (0, 4, type)]))
                               + juce::String::fromUTF8 (" · ") + modes[juce::jlimit (0, 2, mode)];
        auto top = plot.reduced (12.0f, 8.0f).removeFromTop (16.0f);
        if (st.getRawParameterValue (IDs::dual)->load() > 0.5f)
            tag = juce::String::fromUTF8 (juce::roundToInt (st.getRawParameterValue (IDs::msMode)->load()) == 1 ? "DUAL M/S · " : "DUAL L/R · ") + tag;
        drawPhosphorText (g, tag, top, 13.0f, juce::Justification::left);
        drawPhosphorText (g, juce::String::fromUTF8 ("L ── R ┄┄"), top, 13.0f, juce::Justification::right);

        auto bottom = plot.reduced (12.0f, 6.0f).removeFromBottom (14.0f);
        for (auto [f, txt] : std::initializer_list<std::pair<double, const char*>> { { 100.0, "100" }, { 1000.0, "1k" }, { 10000.0, "10k" } })
            drawPhosphorText (g, txt, juce::Rectangle<float> (xForFreq (f, plot) + 4.0f, bottom.getY(), 40.0f, 14.0f), 11.0f, juce::Justification::left, 0.65f);

        paintScreenFinish (g, r);
    }

private:
    static float xForFreq (double f, juce::Rectangle<float> r)  { return r.getX() + r.getWidth() * (float) (std::log (f / 20.0) / std::log (1000.0)); }
    static double freqForX (float x, juce::Rectangle<float> r) { return 20.0 * std::pow (1000.0, (double) ((x - r.getX()) / r.getWidth())); }
    static float yForDb (float db, juce::Rectangle<float> r)    { return juce::jmap (db, 24.0f, -48.0f, r.getY() + 26.0f, r.getBottom() - 4.0f); }

    static constexpr int fftOrder = 12, fftSize = 1 << fftOrder;
    BrasaProcessor& proc;
    juce::dsp::FFT fft;
    juce::dsp::WindowingFunction<float> window;
    std::array<float, fftSize / 2> smoothed {};
};

//==============================================================================
// Tela da modulação: LFO (L/R), envelope ou passos da sequência
class ModView : public juce::Component
{
public:
    explicit ModView (BrasaProcessor& p) : proc (p) {}
    void setSource (int s) { source = s; repaint(); }

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (6.0f);
        paintScreenBase (g, r, 8.0f);
        auto plot = r.reduced (10.0f, 8.0f).withTrimmedTop (14.0f);
        g.setColour (col::amber.withAlpha (0.12f));
        g.drawHorizontalLine ((int) plot.getCentreY(), r.getX(), r.getRight());

        auto& st = proc.apvts;
        auto label = r.reduced (10.0f, 5.0f).removeFromTop (14.0f);

        if (source == 0)
        {
            const int shape = juce::roundToInt (st.getRawParameterValue (IDs::lfoShape)->load());
            const bool stereo = st.getRawParameterValue (IDs::stereoMod)->load() > 0.5f;
            const float off = stereo ? st.getRawParameterValue (IDs::lfoPhase)->load() / 360.0f : 0.0f;
            const bool sync = st.getRawParameterValue (IDs::lfoSync)->load() > 0.5f;
            const float phase = proc.uiLfoPhase.load();

            for (int ch = 1; ch >= 0; --ch)
            {
                if (ch == 1 && ! stereo) continue;
                juce::Path p;
                const int n = (int) plot.getWidth();
                for (int x = 0; x <= n; x += 2)
                {
                    const float t = (float) x / (float) n * 2.0f + (ch == 1 ? off : 0.0f);
                    const float y = plot.getCentreY() - shapeValue (shape, t) * plot.getHeight() * 0.45f;
                    if (x == 0) p.startNewSubPath (plot.getX(), y); else p.lineTo (plot.getX() + (float) x, y);
                }
                if (ch == 0) strokePhosphor (g, p, 1.8f);
                else
                {
                    juce::Path d;
                    const float dashes[] = { 4.0f, 4.0f };
                    juce::PathStrokeType (1.4f).createDashedStroke (d, p, dashes, 2);
                    g.setColour (col::amber.withAlpha (0.45f));
                    g.fillPath (d);
                }
            }

            const float xh = plot.getX() + phase * plot.getWidth() * 0.5f;
            g.setColour (col::amberHot.withAlpha (0.45f));
            g.drawVerticalLine ((int) xh, r.getY() + 3.0f, r.getBottom() - 3.0f);
            const float yl = plot.getCentreY() - shapeValue (shape, phase) * plot.getHeight() * 0.45f;
            g.setColour (col::amberGlow.withAlpha (0.5f));
            g.fillEllipse (juce::Rectangle<float> (16.0f, 16.0f).withCentre ({ xh, yl }));
            g.setColour (juce::Colour (0xffffe2b0));
            g.fillEllipse (juce::Rectangle<float> (8.0f, 8.0f).withCentre ({ xh, yl }));

            static const char* shapes[] = { "SINE", "TRIANGLE", "SAW", "SQUARE", "RANDOM" };
            const juce::String rate = sync ? st.getParameter (IDs::lfoDiv)->getCurrentValueAsText() + " SYNC"
                                           : st.getParameter (IDs::lfoRate)->getCurrentValueAsText();
            juce::String txt = juce::String (shapes[juce::jlimit (0, 4, shape)]) + juce::String::fromUTF8 (" · ") + rate;
            if (stereo) txt << juce::String::fromUTF8 (" · R +") << juce::roundToInt (off * 360.0f) << juce::String::fromUTF8 ("°");
            drawPhosphorText (g, txt, label, 12.0f, juce::Justification::left);
        }
        else if (source == 1)
        {
            const float atk = st.getRawParameterValue (IDs::envAtk)->load();
            const float rel = st.getRawParameterValue (IDs::envRel)->load();
            const float total = atk + rel + 120.0f;
            const float xa = plot.getX() + plot.getWidth() * (atk + 20.0f) / total;
            const float xs = xa + plot.getWidth() * 60.0f / total;
            juce::Path p;
            p.startNewSubPath (plot.getX(), plot.getBottom());
            p.lineTo (plot.getX() + plot.getWidth() * 20.0f / total, plot.getBottom());
            p.quadraticTo (xa - 4.0f, plot.getY() + 6.0f, xa, plot.getY());
            p.lineTo (xs, plot.getY());
            p.quadraticTo (xs + 8.0f, plot.getBottom() - 4.0f, plot.getRight(), plot.getBottom());
            strokePhosphor (g, p, 1.8f);
            drawPhosphorText (g, juce::String::fromUTF8 ("ENVELOPE · ATQ ") + st.getParameter (IDs::envAtk)->getCurrentValueAsText()
                              + juce::String::fromUTF8 (" · REL ") + st.getParameter (IDs::envRel)->getCurrentValueAsText(),
                              label, 12.0f, juce::Justification::left);
        }
        else
        {
            const int cur = proc.uiSeqStep.load();
            const bool on = st.getRawParameterValue (IDs::seqOn)->load() > 0.5f;
            const float w = plot.getWidth() / 8.0f;
            for (int i = 0; i < 8; ++i)
            {
                const float v = st.getRawParameterValue (IDs::seqStep (0, i))->load();
                auto cell = juce::Rectangle<float> (plot.getX() + w * (float) i, plot.getY(), w, plot.getHeight()).reduced (4.0f, 0.0f);
                const float h = std::abs (v) * cell.getHeight() * 0.5f;
                auto bar = v >= 0 ? cell.withY (cell.getCentreY() - h).withHeight (juce::jmax (2.0f, h))
                                  : cell.withY (cell.getCentreY()).withHeight (juce::jmax (2.0f, h));
                const bool lit = on && i == cur;
                g.setColour (col::amber.withAlpha (lit ? 0.95f : 0.35f));
                g.fillRect (bar);
            }
            drawPhosphorText (g, on ? juce::String::fromUTF8 ("SEQUÊNCIA · PASSOS NO PAINEL SEQ") : juce::String::fromUTF8 ("SEQUÊNCIA DESLIGADA"),
                              label, 12.0f, juce::Justification::left);
        }

        paintScreenFinish (g, r, 8.0f);
    }

private:
    static float shapeValue (int shape, float t)
    {
        const float p = t - std::floor (t);
        switch (shape)
        {
            case 0:  return std::sin (p * juce::MathConstants<float>::twoPi);
            case 1:  return p < 0.5f ? 4.0f * p - 1.0f : 3.0f - 4.0f * p;
            case 2:  return 2.0f * p - 1.0f;
            case 3:  return p < 0.5f ? 1.0f : -1.0f;
            default:
            {
                static const float sh[] = { 0.4f, -0.7f, 0.9f, -0.2f, 0.6f, -0.9f, 0.1f, 0.75f };
                return sh[(int) std::floor (t) & 7];
            }
        }
    }

    BrasaProcessor& proc;
    int source = 0;
};

//==============================================================================
// Matriz de pinos (fontes x destinos), no espírito do EMS VCS3.
// Arraste o pino para cima/baixo para mudar a quantidade; duplo clique tira o pino.
class ModMatrix : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit ModMatrix (BrasaProcessor& p) : proc (p) {}

    std::function<void (int)> onSourceClicked;
    void setHighlightedSource (int s) { if (s != highlighted) { highlighted = s; repaint(); } }

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        auto head = r.removeFromTop (14.0f);
        head.removeFromLeft (labelW);
        const float cw = head.getWidth() / 5.0f;
        static const char* dst[] = { "CUTOFF", "RESSON.", "DRIVE", "SAT", "MIX" };
        for (int d = 0; d < 5; ++d)
            drawPrint (g, dst[d], head.withX (head.getX() + cw * (float) d).withWidth (cw), 8.0f, col::printDim, juce::Justification::centred);

        static const char* src[] = { "LFO", "ENV", "SEQ" };
        for (int s = 0; s < 3; ++s)
        {
            auto row = rowBounds (s);
            if (s == highlighted)
            {
                g.setColour (col::print.withAlpha (0.06f));
                g.fillRect (row);
            }
            drawPrint (g, src[s], row.withWidth (labelW), 9.0f, s == highlighted ? col::print : col::printDim, juce::Justification::centredLeft);
            for (int d = 0; d < 5; ++d)
            {
                auto cell = cellBounds (s, d);
                g.setColour (col::print.withAlpha (0.12f));
                g.drawVerticalLine ((int) cell.getX(), cell.getY() + 2.0f, cell.getBottom() - 2.0f);

                const float v = amount (s, d);
                const bool on = std::abs (v) > 0.001f;
                const auto pc = juce::Point<float> (cell.getX() + 16.0f, cell.getCentreY());
                if (! on)
                {
                    g.setColour (juce::Colour (0xff050404));
                    g.fillEllipse (juce::Rectangle<float> (8.0f, 8.0f).withCentre (pc));
                    g.setColour (juce::Colour (0xff2c2824));
                    g.drawEllipse (juce::Rectangle<float> (8.0f, 8.0f).withCentre (pc), 1.0f);
                }
                else
                {
                    const float d0 = 9.0f + 4.0f * std::abs (v);
                    auto pin = juce::Rectangle<float> (d0, d0).withCentre (pc);
                    g.setColour (juce::Colours::black.withAlpha (0.8f));
                    g.fillEllipse (pin.translated (0.0f, 1.5f));
                    const auto a = v > 0 ? juce::Colour (0xfffff7e6) : juce::Colour (0xffff9a8a);
                    const auto b = v > 0 ? juce::Colour (0xffd8ccb0) : col::vuRed;
                    g.setGradientFill (juce::ColourGradient (a, pin.getX() + d0 * 0.35f, pin.getY() + d0 * 0.3f, b, pin.getRight(), pin.getBottom(), true));
                    g.fillEllipse (pin);
                    g.setColour (juce::Colours::black);
                    g.drawEllipse (pin, 1.0f);
                    g.setColour (col::amber);
                    g.setFont (mono (12.0f));
                    g.drawText (amountText (d, v), cell.withTrimmedLeft (28.0f), juce::Justification::centredLeft, false);
                }
            }
        }
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        for (int s = 0; s < 3; ++s)
        {
            if (rowBounds (s).withWidth (labelW).contains (e.position))
            {
                if (onSourceClicked) onSourceClicked (s);
                return;
            }
            for (int d = 0; d < 5; ++d)
                if (cellBounds (s, d).contains (e.position))
                {
                    dragS = s; dragD = d;
                    startValue = amount (s, d);
                    param (s, d)->beginChangeGesture();
                    if (onSourceClicked) onSourceClicked (s);
                    return;
                }
        }
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (dragS < 0) return;
        const float v = juce::jlimit (-1.0f, 1.0f, startValue - (float) e.getDistanceFromDragStartY() / 120.0f);
        auto* p = param (dragS, dragD);
        p->setValueNotifyingHost (p->convertTo0to1 (v));
        repaint();
    }

    void mouseUp (const juce::MouseEvent&) override
    {
        if (dragS >= 0) param (dragS, dragD)->endChangeGesture();
        dragS = dragD = -1;
    }

    void mouseDoubleClick (const juce::MouseEvent& e) override
    {
        for (int s = 0; s < 3; ++s)
            for (int d = 0; d < 5; ++d)
                if (cellBounds (s, d).contains (e.position))
                {
                    auto* p = param (s, d);
                    p->beginChangeGesture();
                    p->setValueNotifyingHost (p->convertTo0to1 (0.0f));
                    p->endChangeGesture();
                    repaint();
                    return;
                }
    }

private:
    static constexpr float labelW = 48.0f;

    juce::Rectangle<float> rowBounds (int s) const
    {
        const float h = ((float) getHeight() - 16.0f) / 3.0f;
        return { 0.0f, 16.0f + h * (float) s, (float) getWidth(), h };
    }
    juce::Rectangle<float> cellBounds (int s, int d) const
    {
        auto row = rowBounds (s).withTrimmedLeft (labelW);
        const float cw = row.getWidth() / 5.0f;
        return row.withX (row.getX() + cw * (float) d).withWidth (cw);
    }

    juce::RangedAudioParameter* param (int s, int d) const { return proc.apvts.getParameter (IDs::modAmount (s, d)); }
    float amount (int s, int d) const { return proc.apvts.getRawParameterValue (IDs::modAmount (s, d))->load(); }

    static juce::String amountText (int d, float v)
    {
        const juce::String sign = v > 0 ? "+" : "-";
        switch (d)
        {
            case 0:  return sign + juce::String (std::abs (v) * 4.0f, 1);
            case 2:
            case 3:  return sign + juce::String (juce::roundToInt (std::abs (v) * 24.0f));
            default: return sign + juce::String (juce::roundToInt (std::abs (v) * 100.0f));
        }
    }

    BrasaProcessor& proc;
    int highlighted = 0, dragS = -1, dragD = -1;
    float startValue = 0.0f;
};

//==============================================================================
// Sequenciador de 8 passos no estilo de módulo eurorack (Doepfer A-155):
// placa de alumínio, LED vermelho e knob preto com linha branca em cada passo.
// Arraste para cima/baixo sobre um knob para girar; duplo clique zera.
class SeqLanes : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit SeqLanes (BrasaProcessor& p) : proc (p) {}

    void paint (juce::Graphics& g) override
    {
        auto& st = proc.apvts;
        const bool on = st.getRawParameterValue (IDs::seqOn)->load() > 0.5f;
        const bool rActive = st.getRawParameterValue (IDs::dual)->load() > 0.5f;
        const int cur = proc.uiSeqStep.load();
        const int len = juce::jlimit (1, 8, juce::roundToInt (st.getRawParameterValue (IDs::seqLen)->load()));

        paintPlate (g);
        const auto ink = juce::Colour (0xff17191b);

        // passos fora do comprimento: área levemente sombreada
        if (len < 8)
        {
            const float x0 = columnBounds (0, len).getX() + 2.0f;
            auto shade = juce::Rectangle<float> (x0, 4.0f, columnBounds (0, 7).getRight() - x0, (float) getHeight() - 8.0f);
            g.setColour (juce::Colours::black.withAlpha (0.16f));
            g.fillRoundedRectangle (shade, 4.0f);
        }

        for (int lane = 0; lane < 2; ++lane)
        {
            const bool active = lane == 0 || rActive;
            auto row = laneBounds (lane);
            drawPrint (g, lane == 0 ? (rActive ? "L" : "L+R") : "R", row.withWidth (labelW).withTrimmedLeft (8.0f), 10.0f,
                       active ? ink : ink.withAlpha (0.35f), juce::Justification::centredLeft, 0.05f);

            for (int s = 0; s < 8; ++s)
            {
                paintLed (g, ledCentre (lane, s), on && s == cur && active, s < len);
                const float v = st.getRawParameterValue (IDs::seqStep (lane, s))->load();
                paintStepKnob (g, knobBounds (lane, s), v, active && s < len, dragLane == lane && dragStep == s);
            }
        }

        // números dos passos, gravados na placa
        for (int s = 0; s < 8; ++s)
        {
            auto c = columnBounds (1, s);
            g.setColour (on && s == cur ? juce::Colour (0xffc4271b) : ink.withAlpha (s < len ? 0.8f : 0.3f));
            g.setFont (display (9.0f));
            g.drawText (juce::String (s + 1), juce::Rectangle<float> (c.getX(), (float) getHeight() - 15.0f, c.getWidth(), 12.0f), juce::Justification::centred);

        }
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        // clique nos números de baixo: define o comprimento da sequência
        if (e.position.y > (float) getHeight() - 17.0f)
        {
            for (int s = 0; s < 8; ++s)
                if (e.position.x >= columnBounds (1, s).getX() && e.position.x < columnBounds (1, s).getRight())
                {
                    auto* p = proc.apvts.getParameter (IDs::seqLen);
                    p->beginChangeGesture();
                    p->setValueNotifyingHost (p->convertTo0to1 ((float) (s + 1)));
                    p->endChangeGesture();
                    repaint();
                }
            return;
        }
        int lane, step;
        if (! hit (e.position, lane, step)) return;
        dragLane = lane; dragStep = step;
        auto* p = param (lane, step);
        startValue = p->convertFrom0to1 (p->getValue());
        p->beginChangeGesture();
        repaint();
    }

    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (dragLane < 0) return;
        auto* p = param (dragLane, dragStep);
        const float sens = e.mods.isShiftDown() ? 600.0f : 120.0f;
        const float v = juce::jlimit (-1.0f, 1.0f, startValue - (float) e.getDistanceFromDragStartY() / sens);
        p->setValueNotifyingHost (p->convertTo0to1 (v));
        repaint();
    }

    void mouseUp (const juce::MouseEvent&) override
    {
        if (dragLane >= 0) param (dragLane, dragStep)->endChangeGesture();
        dragLane = dragStep = -1;
        repaint();
    }

    void mouseDoubleClick (const juce::MouseEvent& e) override
    {
        int lane, step;
        if (hit (e.position, lane, step))
        {
            auto* p = param (lane, step);
            p->beginChangeGesture();
            p->setValueNotifyingHost (p->convertTo0to1 (0.0f));
            p->endChangeGesture();
            repaint();
        }
    }

private:
    static constexpr float labelW = 36.0f;

    juce::RangedAudioParameter* param (int lane, int step) const { return proc.apvts.getParameter (IDs::seqStep (lane, step)); }

    void paintPlate (juce::Graphics& g) const
    {
        auto r = getLocalBounds().toFloat();
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.fillRoundedRectangle (r.translated (0.0f, 2.0f), 3.0f);
        // alumínio escovado
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffd2d3d1), r.getX(), r.getY(),
                                                 juce::Colour (0xffa9aaa8), r.getRight(), r.getBottom(), false));
        g.fillRoundedRectangle (r, 3.0f);
        juce::Random rng (21);
        for (float y = r.getY() + 1.0f; y < r.getBottom() - 1.0f; y += 1.0f)
        {
            g.setColour ((rng.nextBool() ? juce::Colours::white : juce::Colours::black).withAlpha (0.025f + 0.03f * rng.nextFloat()));
            g.fillRect (r.getX() + 1.0f, y, r.getWidth() - 2.0f, 1.0f);
        }
        g.setColour (juce::Colours::white.withAlpha (0.5f));
        g.drawHorizontalLine ((int) r.getY() + 1, r.getX() + 2.0f, r.getRight() - 2.0f);
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.drawRoundedRectangle (r.reduced (0.5f), 3.0f, 1.0f);

        // parafusos de trilho nos cantos
        for (auto c : { juce::Point<float> (r.getX() + 9.0f, r.getY() + 9.0f), juce::Point<float> (r.getRight() - 9.0f, r.getY() + 9.0f),
                        juce::Point<float> (r.getX() + 9.0f, r.getBottom() - 9.0f), juce::Point<float> (r.getRight() - 9.0f, r.getBottom() - 9.0f) })
        {
            auto sr = juce::Rectangle<float> (8.0f, 8.0f).withCentre (c);
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xffe9e9e6), sr.getX() + 2.0f, sr.getY() + 2.0f,
                                                     juce::Colour (0xff77787a), sr.getRight(), sr.getBottom(), true));
            g.fillEllipse (sr);
            g.setColour (juce::Colours::black.withAlpha (0.55f));
            g.drawEllipse (sr, 0.8f);
            g.drawLine (c.x - 2.5f, c.y, c.x + 2.5f, c.y, 1.0f);
            g.drawLine (c.x, c.y - 2.5f, c.x, c.y + 2.5f, 1.0f);
        }

        // linha divisória gravada entre as fileiras (no meio do espaço livre)
        const float mid = (knobBounds (0, 0).getBottom() + ledCentre (1, 0).y) * 0.5f;
        g.setColour (juce::Colour (0xff17191b).withAlpha (0.22f));
        g.fillRect (r.getX() + 12.0f, mid, r.getWidth() - 24.0f, 1.0f);
        g.setColour (juce::Colours::white.withAlpha (0.35f));
        g.fillRect (r.getX() + 12.0f, mid + 1.0f, r.getWidth() - 24.0f, 1.0f);
    }

    static void paintLed (juce::Graphics& g, juce::Point<float> c, bool lit, bool inUse = true)
    {
        if (! inUse) { g.setColour (juce::Colours::black.withAlpha (0.35f)); g.fillEllipse (juce::Rectangle<float> (7.0f, 7.0f).withCentre (c)); return; }
        auto r = juce::Rectangle<float> (7.0f, 7.0f).withCentre (c);
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.fillEllipse (r.expanded (1.5f));
        if (lit)
        {
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xffff3b2f).withAlpha (0.6f), c.x, c.y,
                                                     juce::Colour (0x00ff3b2f), c.x + 11.0f, c.y, true));
            g.fillEllipse (r.expanded (8.0f));
        }
        g.setGradientFill (juce::ColourGradient (lit ? juce::Colour (0xffffb0a0) : juce::Colour (0xff8a2a22), c.x - 1.0f, c.y - 1.5f,
                                                 lit ? juce::Colour (0xffe0261a) : juce::Colour (0xff4a120e), r.getRight(), r.getBottom(), true));
        g.fillEllipse (r);
    }

    // knob preto pequeno de módulo: linha branca, base com flange
    static void paintStepKnob (juce::Graphics& g, juce::Rectangle<float> r, float v, bool active, bool grabbed)
    {
        const auto c = r.getCentre();
        const float rad = r.getWidth() * 0.5f;
        const float a0 = juce::degreesToRadians (-150.0f), a1 = juce::degreesToRadians (150.0f);
        const float ang = a0 + (v * 0.5f + 0.5f) * (a1 - a0);
        auto pt = [c] (float a, float rr) { return juce::Point<float> (c.x + std::sin (a) * rr, c.y - std::cos (a) * rr); };
        const auto ink = juce::Colour (0xff17191b);

        // escala serigrafada: -, 0, +
        g.setColour (ink.withAlpha (active ? 0.8f : 0.3f));
        for (int i = 0; i <= 10; ++i)
        {
            const float a = a0 + (float) i / 10.0f * (a1 - a0);
            const float len = i % 5 == 0 ? 4.0f : 2.0f;
            g.drawLine ({ pt (a, rad + 5.0f), pt (a, rad + 5.0f - len) }, i % 5 == 0 ? 1.2f : 0.8f);
        }

        // flange (saia) e corpo
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillEllipse (r.translated (0.0f, 2.0f).expanded (0.5f));
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3a3c3e), c.x - rad * 0.5f, c.y - rad * 0.6f,
                                                 juce::Colour (0xff0b0b0c), c.x + rad, c.y + rad, true));
        g.fillEllipse (r);
        auto top = r.reduced (rad * 0.22f);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff4b4d50), top.getX() + top.getWidth() * 0.3f, top.getY() + top.getHeight() * 0.2f,
                                                 juce::Colour (0xff151617), top.getRight(), top.getBottom(), true));
        g.fillEllipse (top);
        g.setColour (juce::Colours::black.withAlpha (0.7f));
        g.drawEllipse (top, 0.8f);
        g.drawEllipse (r, 1.0f);

        // linha branca
        g.setColour (active ? (grabbed ? juce::Colour (0xffffffff) : juce::Colour (0xffe9e9e4)) : juce::Colour (0xff8a8a86));
        g.drawLine ({ pt (ang, rad * 0.15f), pt (ang, rad - 1.0f) }, 2.0f);
    }

    juce::Rectangle<float> laneBounds (int lane) const
    {
        auto r = getLocalBounds().toFloat().reduced (0.0f, 6.0f).withTrimmedBottom (14.0f);
        const float h = (r.getHeight() - 6.0f) * 0.5f;
        return { r.getX(), r.getY() + (float) lane * (h + 6.0f), r.getWidth(), h };
    }
    juce::Rectangle<float> columnBounds (int lane, int s) const
    {
        auto r = laneBounds (lane).withTrimmedLeft (labelW).withTrimmedRight (14.0f);
        const float w = r.getWidth() / 8.0f;
        return r.withX (r.getX() + w * (float) s).withWidth (w);
    }
    juce::Point<float> ledCentre (int lane, int s) const
    {
        auto c = columnBounds (lane, s);
        return { c.getCentreX(), c.getY() + 6.0f };
    }
    juce::Rectangle<float> knobBounds (int lane, int s) const
    {
        auto c = columnBounds (lane, s).withTrimmedTop (14.0f);
        const float d = juce::jmin (c.getWidth() - 16.0f, c.getHeight() - 12.0f, 34.0f);
        return juce::Rectangle<float> (d, d).withCentre (c.getCentre().translated (0.0f, 2.0f));
    }

    bool hit (juce::Point<float> pt, int& lane, int& step) const
    {
        for (lane = 0; lane < 2; ++lane)
            for (step = 0; step < 8; ++step)
                if (columnBounds (lane, step).contains (pt))
                    return true;
        return false;
    }

    BrasaProcessor& proc;
    int dragLane = -1, dragStep = -1;
    float startValue = 0.0f;
};

//==============================================================================
// VU de ponteiro com mostrador creme: "calor" da saturação
class VuMeter : public juce::Component
{
public:
    void setLevel (float target)
    {
        // balística simples de VU (~300 ms a 30 Hz)
        level += (target - level) * 0.25f;
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        auto outer = getLocalBounds().toFloat();
        g.setColour (juce::Colour (0xff3a3530));
        g.fillRoundedRectangle (outer, 6.0f);
        g.setColour (juce::Colour (0xff0a0908));
        g.fillRoundedRectangle (outer.reduced (1.0f), 5.0f);
        auto face = outer.reduced (6.0f);

        g.setGradientFill (juce::ColourGradient (juce::Colour (0xfff6eccf), face.getCentreX(), face.getBottom() + face.getHeight() * 0.1f,
                                                 juce::Colour (0xffd4c191), face.getX(), face.getY(), true));
        g.fillRoundedRectangle (face, 3.0f);

        juce::Graphics::ScopedSaveState s (g);
        g.reduceClipRegion (face.toNearestInt());

        const auto pivot = juce::Point<float> (face.getCentreX(), face.getBottom() + face.getHeight() * 0.18f);
        const float radius = face.getHeight() * 0.95f;
        const float a0 = juce::degreesToRadians (-48.0f), a1 = juce::degreesToRadians (48.0f);
        const float aRed = a0 + (a1 - a0) * 0.72f;

        juce::Path scale, red;
        scale.addCentredArc (pivot.x, pivot.y, radius, radius, 0.0f, a0, aRed, true);
        red.addCentredArc (pivot.x, pivot.y, radius, radius, 0.0f, aRed, a1, true);
        g.setColour (col::keyInk);
        g.strokePath (scale, juce::PathStrokeType (1.5f));
        g.setColour (col::vuRed);
        g.strokePath (red, juce::PathStrokeType (4.0f));

        static const char* marks[] = { "-20", "-10", "-5", "-3", "0", "+3" };
        static const float pos[] = { 0.0f, 0.3f, 0.5f, 0.62f, 0.72f, 1.0f };
        g.setFont (mono (11.0f));
        for (int i = 0; i < 6; ++i)
        {
            const float a = a0 + (a1 - a0) * pos[i];
            const juce::Point<float> p1 (pivot.x + std::sin (a) * radius, pivot.y - std::cos (a) * radius);
            const juce::Point<float> p2 (pivot.x + std::sin (a) * (radius + 6.0f), pivot.y - std::cos (a) * (radius + 6.0f));
            g.setColour (i == 5 ? col::vuRed : col::keyInk);
            g.drawLine ({ p1, p2 }, 1.4f);
            const juce::Point<float> pt (pivot.x + std::sin (a) * (radius + 15.0f), pivot.y - std::cos (a) * (radius + 15.0f));
            g.drawText (marks[i], juce::Rectangle<float> (30.0f, 12.0f).withCentre (pt), juce::Justification::centred);
        }

        drawPrint (g, "CALOR", face.withTrimmedTop (face.getHeight() * 0.52f).withHeight (14.0f), 10.0f, col::keyInk, juce::Justification::centred, 0.25f);

        // ponteiro
        const float a = a0 + (a1 - a0) * juce::jlimit (0.0f, 1.0f, level);
        const juce::Point<float> tip (pivot.x + std::sin (a) * (radius + 4.0f), pivot.y - std::cos (a) * (radius + 4.0f));
        g.setColour (juce::Colours::black.withAlpha (0.25f));
        g.drawLine ({ pivot.translated (2.0f, 2.0f), tip.translated (2.0f, 2.0f) }, 1.8f);
        g.setColour (juce::Colour (0xff111111));
        g.drawLine ({ pivot, tip }, 1.8f);
        g.setColour (col::keyInk);
        g.fillEllipse (juce::Rectangle<float> (26.0f, 26.0f).withCentre (pivot));

        // reflexo do vidro
        g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.35f), face.getX(), face.getY(),
                                                 juce::Colours::transparentWhite, face.getX() + face.getWidth() * 0.4f, face.getCentreY(), false));
        g.fillRect (face);
    }

private:
    float level = 0.0f;
};

//==============================================================================
// Válvula aquecendo: cada modelo tem o seu desenho (formato do vidro, base, placas, nome).
// O filamento acende com a saturação; com muito drive a placa fica vermelha ("red plating").
// Com a saturação desligada, a válvula fica apagada.
class TubeGlow : public juce::Component, public juce::SettableTooltipClient
{
public:
    enum Base  { noval, octal, octalBlack };
    enum Shape { straight, bottle, tall };
    enum Plate { greyRibbed, graphite, darkFinned, shieldCan };

    struct Spec { float hScale, wRatio; Base base; Shape shape; Plate plate; int plates; float plateH; const char* name; };

    static const Spec& spec (int m)
    {
        static const Spec specs[9] = {
            { 0.66f, 0.36f, noval,      straight, greyRibbed, 2, 0.34f, "12AX7" },   // pré
            { 0.66f, 0.36f, noval,      straight, greyRibbed, 2, 0.26f, "12AT7" },
            { 0.66f, 0.36f, noval,      straight, graphite,   2, 0.30f, "12AU7" },
            { 0.68f, 0.36f, noval,      straight, shieldCan,  1, 0.36f, "EF86"  },
            { 0.94f, 0.34f, octalBlack, tall,     graphite,   1, 0.40f, "VF14"  },   // U47
            { 0.70f, 0.36f, noval,      straight, graphite,   2, 0.30f, "6386"  },   // Fairchild
            { 1.00f, 0.42f, octal,      straight, darkFinned, 1, 0.44f, "EL34"  },   // potência
            { 1.00f, 0.50f, octal,      bottle,   greyRibbed, 1, 0.38f, "6L6"   },
            { 1.00f, 0.56f, octal,      bottle,   darkFinned, 1, 0.40f, "KT88"  } };
        return specs[juce::jlimit (0, 8, m)];
    }

    void setState (int satType, int tubeModel, float heat)
    {
        model = juce::jlimit (0, 8, tubeModel);
        const float h = juce::jlimit (0.0f, 1.0f, heat * 1.6f);
        const float target = satType == 0 ? 0.0f : 0.45f + 0.55f * h;
        level += (target - level) * 0.12f;                       // aquece e esfria devagar
        flicker = 0.97f + 0.03f * rng.nextFloat();               // leve tremulação do filamento
        repaint();
    }

    void paint (juce::Graphics& g) override
    {
        const auto& sp = spec (model);
        auto area = getLocalBounds().toFloat().withTrimmedBottom (14.0f);
        const float fullH = juce::jmin (area.getHeight() - 4.0f, 160.0f);
        const float h = fullH * sp.hScale;
        const float w = fullH * sp.wRatio;
        const float bottom = area.getCentreY() + fullH * 0.5f;
        auto bulb = juce::Rectangle<float> (w, h).withCentre ({ area.getCentreX(), bottom - h * 0.5f });

        const float glow = level * flicker;
        const float red = juce::jlimit (0.0f, 1.0f, (level - 0.72f) / 0.26f);   // drive alto → placa vermelha
        const auto amber = juce::Colour (0xffff7a1a);
        const auto hot = amber.interpolatedWith (juce::Colour (0xffff2a10), red);

        // halo
        if (glow > 0.01f)
        {
            g.setGradientFill (juce::ColourGradient (hot.withAlpha ((0.38f + 0.25f * red) * glow), bulb.getCentreX(), bulb.getCentreY() + h * 0.05f,
                                                     hot.withAlpha (0.0f), bulb.getCentreX() + w * (1.5f + 0.5f * red), bulb.getCentreY(), true));
            g.fillEllipse (bulb.expanded (w * (1.0f + 0.4f * red), h * 0.22f));
        }

        // sombra no painel
        g.setColour (juce::Colours::black.withAlpha (0.45f));
        g.fillEllipse (juce::Rectangle<float> (w * 1.3f, fullH * 0.06f).withCentre ({ bulb.getCentreX(), bulb.getBottom() + fullH * 0.035f }));

        // base
        float glassBottom = bulb.getBottom();
        if (sp.base == noval)
        {
            glassBottom = bulb.getBottom() - fullH * 0.03f;
            for (int i = 0; i < 7; ++i)
            {
                const float px = bulb.getX() + w * (0.14f + 0.12f * (float) i);
                g.setGradientFill (juce::ColourGradient (juce::Colour (0xffd8d4cc), px - 0.8f, 0.0f, juce::Colour (0xff6c6964), px + 0.8f, 0.0f, false));
                g.fillRect (px - 0.8f, glassBottom - 2.0f, 1.6f, fullH * 0.06f);
            }
        }
        else
        {
            auto base = juce::Rectangle<float> (w * (sp.shape == bottle ? 0.78f : 0.9f), fullH * 0.13f)
                            .withCentre ({ bulb.getCentreX(), bulb.getBottom() - fullH * 0.065f });
            const auto c1 = sp.base == octal ? juce::Colour (0xff6a4429) : juce::Colour (0xff2b2a29);
            const auto c2 = sp.base == octal ? juce::Colour (0xff1e120a) : juce::Colour (0xff0a0a0a);
            juce::ColourGradient bg (c2, base.getX(), 0.0f, c2, base.getRight(), 0.0f, false);
            bg.addColour (0.35, c1);
            g.setGradientFill (bg);
            g.fillRoundedRectangle (base, 3.0f);
            g.setColour (juce::Colours::black.withAlpha (0.35f));      // anéis moldados
            for (int i = 1; i < 4; ++i)
                g.drawHorizontalLine ((int) (base.getY() + base.getHeight() * 0.25f * (float) i), base.getX() + 1.5f, base.getRight() - 1.5f);
            g.setColour (juce::Colours::white.withAlpha (0.12f));
            g.drawHorizontalLine ((int) base.getY() + 1, base.getX() + 2.0f, base.getRight() - 2.0f);
            for (int i = 0; i < 4; ++i)
            {
                const float px = base.getX() + base.getWidth() * (0.2f + 0.2f * (float) i);
                g.setGradientFill (juce::ColourGradient (juce::Colour (0xffcfcac1), px - 1.3f, 0.0f, juce::Colour (0xff66625c), px + 1.3f, 0.0f, false));
                g.fillRect (px - 1.3f, base.getBottom(), 2.6f, fullH * 0.045f);
            }
            glassBottom = base.getY() + 1.0f;
        }

        // vidro
        auto gb = bulb.withBottom (glassBottom);
        const juce::Path glass = glassPath (sp, gb, w);
        g.setColour (juce::Colour (0xff17130f).withAlpha (0.92f));
        g.fillPath (glass);

        {
            juce::Graphics::ScopedSaveState s (g);
            g.reduceClipRegion (glass);

            // estrutura interna entre duas micas
            const float micaTop = gb.getY() + gb.getHeight() * (sp.shape == bottle ? 0.30f : 0.20f);
            const float micaBot = gb.getBottom() - gb.getHeight() * (sp.base == noval ? 0.24f : 0.22f);
            const float plateH = juce::jmin (micaBot - micaTop - 8.0f, h * sp.plateH);
            const float plateCy = (micaTop + micaBot) * 0.5f;
            const float innerW = sp.shape == bottle ? w * 0.62f : w * 0.78f;

            // hastes de suporte
            g.setColour (juce::Colour (0xff8e8a83));
            for (float sx : { -0.46f, 0.46f })
                g.fillRect (gb.getCentreX() + sx * innerW - 0.6f, micaTop - 2.0f, 1.2f, micaBot - micaTop + 8.0f);

            // fios que descem até os pinos
            g.setColour (juce::Colour (0xff6d6a64).withAlpha (0.8f));
            for (int i = 0; i < 4; ++i)
            {
                const float px = gb.getX() + w * (0.25f + 0.17f * (float) i);
                g.drawLine (px, micaBot + 2.0f, px + (px < gb.getCentreX() ? -1.5f : 1.5f), gb.getBottom(), 0.7f);
            }

            const float plateW = sp.plates == 2 ? innerW * 0.4f : innerW * 0.72f;
            for (int p = 0; p < sp.plates; ++p)
            {
                const float px = sp.plates == 2 ? gb.getCentreX() + (p == 0 ? -1.0f : 1.0f) * innerW * 0.24f : gb.getCentreX();
                paintPlate (g, sp, juce::Rectangle<float> (plateW, plateH).withCentre ({ px, plateCy }), glow, red, hot);
            }

            // micas (discos isolantes translúcidos)
            for (float my : { micaTop, micaBot })
            {
                auto m = juce::Rectangle<float> (innerW * 1.02f, 3.0f).withCentre ({ gb.getCentreX(), my });
                g.setColour (juce::Colour (0xffcbbf9f).withAlpha (0.55f));
                g.fillRoundedRectangle (m, 1.0f);
                g.setColour (juce::Colours::white.withAlpha (0.25f));
                g.drawHorizontalLine ((int) m.getY(), m.getX() + 1.0f, m.getRight() - 1.0f);
                // o filamento aparece pelas frestas da mica
                if (glow > 0.01f)
                    for (int p = 0; p < sp.plates; ++p)
                    {
                        const float fx = sp.plates == 2 ? gb.getCentreX() + (p == 0 ? -1.0f : 1.0f) * innerW * 0.24f : gb.getCentreX();
                        g.setColour (juce::Colour (0xffffb070).withAlpha (juce::jmin (1.0f, glow * 1.2f)));
                        g.fillEllipse (juce::Rectangle<float> (3.0f, 3.0f).withCentre ({ fx, my + (my < plateCy ? 3.5f : -3.5f) }));
                    }
            }

            // espelho do getter no topo (camada prateada por dentro do vidro)
            {
                const float gh = gb.getHeight() * (sp.shape == bottle ? 0.22f : 0.15f);
                auto top = gb.withHeight (gh);
                g.setGradientFill (juce::ColourGradient (juce::Colour (0xffb8b4ac).withAlpha (0.95f), top.getCentreX(), top.getY(),
                                                         juce::Colour (0xff6b6760).withAlpha (0.0f), top.getCentreX(), top.getBottom(), false));
                g.fillRect (top);
                g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.55f), top.getX() + top.getWidth() * 0.3f, top.getY() + gh * 0.2f,
                                                         juce::Colours::transparentWhite, top.getX() + top.getWidth() * 0.6f, top.getY() + gh * 0.5f, true));
                g.fillRect (top);
            }

            // nome impresso no vidro
            auto lab = juce::Rectangle<float> (gb.getX(), micaBot + 4.0f, gb.getWidth(), juce::jmax (9.0f, fullH * 0.07f));
            drawPrint (g, sp.name, lab, juce::jmax (6.5f, fullH * 0.05f), juce::Colours::white.withAlpha (0.6f), juce::Justification::centred, 0.04f);

            // escurece as bordas (espessura do vidro) e reflexos verticais
            juce::ColourGradient edge (juce::Colours::black.withAlpha (0.55f), gb.getX(), 0.0f,
                                       juce::Colours::black.withAlpha (0.55f), gb.getRight(), 0.0f, false);
            edge.addColour (0.18, juce::Colours::transparentBlack);
            edge.addColour (0.82, juce::Colours::transparentBlack);
            g.setGradientFill (edge);
            g.fillRect (gb);
            auto hl = [&] (float x0, float ww, float a)
            {
                auto r = juce::Rectangle<float> (gb.getX() + w * x0, gb.getY() + w * 0.25f, w * ww, gb.getHeight() - w * 0.3f);
                juce::ColourGradient hg (juce::Colours::white.withAlpha (0.0f), r.getX(), 0.0f,
                                         juce::Colours::white.withAlpha (0.0f), r.getRight(), 0.0f, false);
                hg.addColour (0.5, juce::Colours::white.withAlpha (a));
                g.setGradientFill (hg);
                g.fillRect (r);
            };
            hl (0.12f, 0.14f, 0.32f);
            hl (0.30f, 0.05f, 0.12f);
            hl (0.78f, 0.06f, 0.10f);
        }
        g.setColour (juce::Colours::white.withAlpha (0.16f));
        g.strokePath (glass, juce::PathStrokeType (1.2f));

        // bico de vidro selado no topo das miniaturas
        if (sp.base == noval)
        {
            juce::Path tip;
            const float tx = gb.getCentreX(), ty = gb.getY();
            tip.startNewSubPath (tx - w * 0.09f, ty + 2.0f);
            tip.quadraticTo (tx - w * 0.05f, ty - fullH * 0.03f, tx, ty - fullH * 0.035f);
            tip.quadraticTo (tx + w * 0.05f, ty - fullH * 0.03f, tx + w * 0.09f, ty + 2.0f);
            g.setColour (juce::Colour (0xff8f8a82).withAlpha (0.8f));
            g.fillPath (tip);
            g.setColour (juce::Colours::white.withAlpha (0.3f));
            g.strokePath (tip, juce::PathStrokeType (0.8f));
        }

        // legenda serigrafada
        auto cap = getLocalBounds().toFloat();
        drawPrint (g, "HEAT", juce::Rectangle<float> (cap.getX(), cap.getBottom() - 12.0f, cap.getWidth(), 12.0f),
                   8.0f, red > 0.3f ? juce::Colour (0xffff6a3a) : col::printDim, juce::Justification::centred, 0.25f);
    }

private:
    static juce::Path glassPath (const Spec& sp, juce::Rectangle<float> gb, float w)
    {
        juce::Path p;
        if (sp.shape == bottle)
        {
            // garrafa: base mais estreita, barriga, pescoço e cúpula
            const float cx = gb.getCentreX(), top = gb.getY(), bot = gb.getBottom(), gh = gb.getHeight();
            const float wb = w * 0.38f, wm = w * 0.5f, wn = w * 0.33f;
            p.startNewSubPath (cx - wb, bot);
            p.quadraticTo (cx - wm * 1.08f, bot - gh * 0.22f, cx - wm, bot - gh * 0.44f);
            p.quadraticTo (cx - wm * 0.95f, bot - gh * 0.62f, cx - wn, bot - gh * 0.75f);
            p.quadraticTo (cx - wn, top, cx, top);
            p.quadraticTo (cx + wn, top, cx + wn, bot - gh * 0.75f);
            p.quadraticTo (cx + wm * 0.95f, bot - gh * 0.62f, cx + wm, bot - gh * 0.44f);
            p.quadraticTo (cx + wm * 1.08f, bot - gh * 0.22f, cx + wb, bot);
            p.closeSubPath();
        }
        else
        {
            const float rTop = sp.shape == tall ? w * 0.42f : w * 0.5f;
            p.addRoundedRectangle (gb.getX(), gb.getY(), gb.getWidth(), gb.getHeight(), rTop, rTop, true, true, false, false);
        }
        return p;
    }

    static void paintPlate (juce::Graphics& g, const Spec& sp, juce::Rectangle<float> plate, float glow, float red, juce::Colour hot)
    {
        // cor base de cada tipo de placa
        juce::Colour light, dark;
        switch (sp.plate)
        {
            case greyRibbed: light = juce::Colour (0xff6d6862); dark = juce::Colour (0xff2c2925); break;
            case graphite:   light = juce::Colour (0xff3e3c3a); dark = juce::Colour (0xff121110); break;
            case darkFinned: light = juce::Colour (0xff4a4641); dark = juce::Colour (0xff1a1816); break;
            case shieldCan:  light = juce::Colour (0xff8a8781); dark = juce::Colour (0xff3a3835); break;
        }
        const auto redHot = juce::Colour (0xffd8301a);
        light = light.interpolatedWith (juce::Colour (0xffff5a2a), red * 0.85f);
        dark  = dark.interpolatedWith (redHot, red * 0.7f);

        // aletas laterais (dissipação) nas placas de potência
        if (sp.plate == darkFinned)
        {
            g.setColour (dark.brighter (0.15f));
            g.fillRect (plate.getX() - 4.0f, plate.getY() + 3.0f, 4.0f, plate.getHeight() - 6.0f);
            g.fillRect (plate.getRight(), plate.getY() + 3.0f, 4.0f, plate.getHeight() - 6.0f);
        }

        // sombreamento cilíndrico
        juce::ColourGradient grad (dark, plate.getX(), 0.0f, dark, plate.getRight(), 0.0f, false);
        grad.addColour (0.35, light);
        g.setGradientFill (grad);
        if (sp.plate == shieldCan) g.fillRoundedRectangle (plate, plate.getWidth() * 0.2f);
        else                       g.fillRect (plate);

        if (sp.plate == greyRibbed || sp.plate == darkFinned)
        {
            // nervuras verticais estampadas
            g.setColour (juce::Colours::black.withAlpha (0.35f));
            const int ribs = plate.getWidth() > 20.0f ? 3 : 2;
            for (int i = 1; i <= ribs; ++i)
            {
                const float x = plate.getX() + plate.getWidth() * (float) i / (float) (ribs + 1);
                g.fillRect (x - 0.6f, plate.getY() + 2.0f, 1.2f, plate.getHeight() - 4.0f);
            }
            g.setColour (juce::Colours::white.withAlpha (0.08f));
            g.drawVerticalLine ((int) plate.getX() + 1, plate.getY() + 1.0f, plate.getBottom() - 1.0f);
        }
        if (sp.plate == shieldCan)
        {
            // cilindro de blindagem com furos
            g.setColour (juce::Colours::black.withAlpha (0.4f));
            for (float y = plate.getY() + 5.0f; y < plate.getBottom() - 4.0f; y += 5.0f)
                for (float x = plate.getX() + 4.0f; x < plate.getRight() - 3.0f; x += 5.0f)
                    g.fillEllipse (x - 0.8f, y - 0.8f, 1.6f, 1.6f);
        }

        // brilho vermelho do "red plating"
        if (red > 0.01f)
        {
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xffff6a30).withAlpha (red * 0.8f), plate.getCentreX(), plate.getCentreY(),
                                                     juce::Colour (0xffff5a2a).withAlpha (0.0f), plate.getRight(), plate.getBottom(), true));
            g.fillRect (plate);
        }

        // brilho do filamento pela fresta da placa
        if (glow > 0.01f)
        {
            auto slot = plate.withSizeKeepingCentre (juce::jmax (2.0f, plate.getWidth() * 0.1f), plate.getHeight() * 0.86f);
            g.setGradientFill (juce::ColourGradient (juce::Colour (0xffffd9a0).withAlpha (juce::jmin (1.0f, glow * 1.3f)), slot.getCentreX(), slot.getCentreY(),
                                                     hot.withAlpha (0.0f), slot.getCentreX() + plate.getWidth() * 0.7f, slot.getCentreY(), true));
            g.fillEllipse (slot.expanded (plate.getWidth() * 0.45f, plate.getHeight() * 0.1f));
            g.setColour (hot.withAlpha (0.18f * glow));
            g.fillRect (plate);
            g.setColour (juce::Colour (0xff1a0d06).withAlpha (0.8f));
            g.fillRect (slot);
            g.setColour (juce::Colour (0xffffe6c0).withAlpha (juce::jmin (1.0f, glow * 1.3f)));
            g.fillRoundedRectangle (slot.withSizeKeepingCentre (1.6f, slot.getHeight() - 2.0f), 0.8f);
        }
        g.setColour (juce::Colours::black.withAlpha (0.5f));
        g.drawRect (plate, 0.8f);
    }

    float level = 0.0f, flicker = 1.0f;
    int model = 0;
    juce::Random rng;
};

//==============================================================================
// Mini tela de um LFO (um por lado): forma de onda, divisão e o ponto de leitura.
class LfoMini : public juce::Component
{
public:
    LfoMini (BrasaProcessor& p, int sideIn) : proc (p), side (sideIn) { setInterceptsMouseClicks (false, false); }

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced (5.0f);
        paintScreenBase (g, r, 6.0f);
        auto& st = proc.apvts;
        const bool dual = st.getRawParameterValue (IDs::dual)->load() > 0.5f;
        const bool follows = side == 1 && ! dual;     // em LINK o R segue o L
        const char* shapeId = side == 0 || follows ? IDs::lfoShape : IDs::lfoShapeR;
        const char* divId   = side == 0 || follows ? IDs::lfoDiv : IDs::lfoDivR;
        const char* depthId = side == 0 || follows ? IDs::lfoDepth : IDs::lfoDepthR;
        const int shape = juce::roundToInt (st.getRawParameterValue (shapeId)->load());
        const float depth = st.getRawParameterValue (depthId)->load();
        const float alpha = follows ? 0.35f : (std::abs (depth) < 0.01f ? 0.55f : 1.0f);

        auto plot = r.reduced (8.0f, 6.0f).withTrimmedTop (12.0f);
        juce::Path p;
        const int n = (int) plot.getWidth();
        for (int x = 0; x <= n; x += 2)
        {
            const float t = (float) x / (float) n * 2.0f;
            const float y = plot.getCentreY() - shapeValue (shape, t) * plot.getHeight() * 0.45f;
            if (x == 0) p.startNewSubPath (plot.getX(), y); else p.lineTo (plot.getX() + (float) x, y);
        }
        g.setOpacity (alpha);
        strokePhosphor (g, p, 1.6f);
        g.setOpacity (1.0f);

        if (! follows)
        {
            const float ph = side == 0 ? proc.uiLfoPhase.load() : proc.uiLfoPhaseR.load();
            const float xh = plot.getX() + ph * plot.getWidth() * 0.5f;
            const float yh = plot.getCentreY() - shapeValue (shape, ph) * plot.getHeight() * 0.45f;
            g.setColour (col::amberGlow.withAlpha (0.45f * alpha));
            g.fillEllipse (juce::Rectangle<float> (13.0f, 13.0f).withCentre ({ xh, yh }));
            g.setColour (juce::Colour (0xffffe2b0).withAlpha (alpha));
            g.fillEllipse (juce::Rectangle<float> (6.0f, 6.0f).withCentre ({ xh, yh }));
        }

        static const char* shapes[] = { "SINE", "TRIANGLE", "SAW", "SQUARE", "RANDOM" };
        const juce::String txt = follows ? juce::String ("= L (LINK)")
                                         : juce::String (shapes[juce::jlimit (0, 4, shape)]) + juce::String::fromUTF8 (" · ")
                                               + st.getParameter (divId)->getCurrentValueAsText();
        drawPhosphorText (g, txt, r.reduced (8.0f, 3.0f).removeFromTop (14.0f), 11.0f, juce::Justification::left, follows ? 0.6f : 1.0f);
        paintScreenFinish (g, r, 6.0f);
    }

private:
    static float shapeValue (int shape, float t)
    {
        const float p = t - std::floor (t);
        switch (shape)
        {
            case 0:  return std::sin (p * juce::MathConstants<float>::twoPi);
            case 1:  return p < 0.5f ? 4.0f * p - 1.0f : 3.0f - 4.0f * p;
            case 2:  return 2.0f * p - 1.0f;
            case 3:  return p < 0.5f ? 1.0f : -1.0f;
            default:
            {
                static const float sh[] = { 0.4f, -0.7f, 0.9f, -0.2f, 0.6f, -0.9f, 0.1f, 0.75f };
                return sh[(int) std::floor (t) & 7];
            }
        }
    }

    BrasaProcessor& proc;
    int side;
};

} // namespace ui
