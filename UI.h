#pragma once
// Brasa — componentes de interface no estilo de equipamento analógico dos anos 70:
// painel preto com serigrafia creme, botões de baquelite, teclas com lâmpada, telas de fósforo âmbar.

#include <juce_gui_basics/juce_gui_basics.h>
#include <juce_audio_processors/juce_audio_processors.h>
#include "BinaryData.h"
#include <functional>

namespace ui
{
//==============================================================================
namespace col
{
    const juce::Colour bg        { 0xff0b0a09 };
    const juce::Colour panel     { 0xff151412 };
    const juce::Colour print     { 0xffede6d6 };   // serigrafia creme
    const juce::Colour printDim  { 0xffa89f8d };
    const juce::Colour line      { 0x73ede6d6 };   // contorno das seções
    const juce::Colour amber     { 0xffffb347 };   // fósforo
    const juce::Colour amberHot  { 0xffffd08a };
    const juce::Colour amberGlow { 0xffff9a1f };
    const juce::Colour screenHi  { 0xff22160a };
    const juce::Colour screenLo  { 0xff0d0904 };
    const juce::Colour lamp      { 0xffff3b2f };
    const juce::Colour lampOff   { 0xff6e6455 };
    const juce::Colour keyHi     { 0xfff1e9d6 };
    const juce::Colour keyLo     { 0xffd9ceb4 };
    const juce::Colour keyInk    { 0xff1a1714 };
    const juce::Colour vuFace    { 0xffefe2bf };
    const juce::Colour vuRed     { 0xffc4271b };
}

//==============================================================================
// Fontes embutidas (Michroma para serigrafia, Share Tech Mono para leituras)
inline juce::Typeface::Ptr displayTypeface()
{
    static auto t = juce::Typeface::createSystemTypefaceFor (BinaryData::MichromaRegular_ttf, BinaryData::MichromaRegular_ttfSize);
    return t;
}

inline juce::Typeface::Ptr monoTypeface()
{
    static auto t = juce::Typeface::createSystemTypefaceFor (BinaryData::ShareTechMonoRegular_ttf, BinaryData::ShareTechMonoRegular_ttfSize);
    return t;
}

inline juce::Font display (float h)  { return juce::Font (juce::FontOptions().withTypeface (displayTypeface()).withHeight (h)); }
inline juce::Font mono (float h)     { return juce::Font (juce::FontOptions().withTypeface (monoTypeface()).withHeight (h)); }
inline juce::Font sans (float h, bool bold = false)
{
    return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain));
}

inline juce::String T (const char* s) { return juce::String::fromUTF8 (s); }

// texto serigrafado (maiúsculas com espaçamento)
inline void drawPrint (juce::Graphics& g, const juce::String& s, juce::Rectangle<float> r, float h,
                       juce::Colour c, juce::Justification just, float tracking = 0.14f)
{
    g.setColour (c);
    g.setFont (display (h).withExtraKerningFactor (tracking));
    g.drawText (s, r, just, false);
}

//==============================================================================
// Lâmpada (acesa ou apagada)
inline void paintLamp (juce::Graphics& g, juce::Point<float> c, float d, bool on, juce::Colour lampCol = col::lamp)
{
    auto r = juce::Rectangle<float> (d, d).withCentre (c);
    if (on)
    {
        g.setColour (lampCol.withAlpha (0.35f));
        g.fillEllipse (r.expanded (d * 0.7f));
        g.setGradientFill (juce::ColourGradient (lampCol.brighter (0.8f), r.getX() + d * 0.35f, r.getY() + d * 0.3f,
                                                 lampCol.darker (0.3f), r.getRight(), r.getBottom(), true));
        g.fillEllipse (r);
    }
    else
    {
        g.setColour (col::lampOff);
        g.fillEllipse (r);
        g.setColour (juce::Colours::black.withAlpha (0.35f));
        g.drawEllipse (r.reduced (0.5f), 0.8f);
    }
}

// Tecla de pressão creme (relevo quando solta, afundada quando acionada)
inline void paintKey (juce::Graphics& g, juce::Rectangle<float> r, bool on, bool hover, bool enabled = true)
{
    if (! on)
    {
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.fillRoundedRectangle (r.translated (0.0f, 3.0f), 3.0f);
        g.setColour (juce::Colour (0xff8d836f));
        g.fillRoundedRectangle (r.translated (0.0f, 2.0f), 3.0f);
    }
    auto face = on ? r.translated (0.0f, 1.0f) : r;
    const auto hi = on ? juce::Colour (0xffcfc4aa) : (hover ? col::keyHi.brighter (0.05f) : col::keyHi);
    const auto lo = on ? juce::Colour (0xffddd2b8) : col::keyLo;
    g.setGradientFill (juce::ColourGradient (hi, 0.0f, face.getY(), lo, 0.0f, face.getBottom(), false));
    g.fillRoundedRectangle (face, 3.0f);
    g.setColour (juce::Colours::black);
    g.drawRoundedRectangle (face.reduced (0.5f), 3.0f, 1.0f);
    if (on)
    {
        g.setColour (juce::Colours::black.withAlpha (0.25f));
        g.drawHorizontalLine ((int) face.getY() + 1, face.getX() + 2.0f, face.getRight() - 2.0f);
    }
    if (! enabled)
    {
        g.setColour (col::panel.withAlpha (0.55f));
        g.fillRoundedRectangle (r.expanded (1.0f, 3.0f), 3.0f);
    }
}

//==============================================================================
// Botão de baquelite: escala impressa, borda serrilhada, capa e ponteiro creme,
// e um arco âmbar por fora mostrando a faixa da modulação
class LookAndFeel : public juce::LookAndFeel_V4
{
public:
    LookAndFeel()
    {
        setColour (juce::PopupMenu::backgroundColourId, col::panel);
        setColour (juce::PopupMenu::textColourId, col::print);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, juce::Colour (0xff2a2622));
        setColour (juce::TooltipWindow::backgroundColourId, col::panel);
        setColour (juce::TooltipWindow::textColourId, col::print);
        setColour (juce::TooltipWindow::outlineColourId, col::amber.withAlpha (0.6f));
    }

    juce::Rectangle<int> getTooltipBounds (const juce::String& text, juce::Point<int> pos, juce::Rectangle<int> parent) override
    {
        juce::TextLayout tl;
        layoutTip (tl, text);
        const int w = (int) std::ceil (tl.getWidth()) + 20, h = (int) std::ceil (tl.getHeight()) + 14;
        return juce::Rectangle<int> (pos.x > parent.getCentreX() ? pos.x - (w + 12) : pos.x + 18,
                                     pos.y > parent.getCentreY() ? pos.y - (h + 8) : pos.y + 18, w, h)
                   .constrainedWithin (parent);
    }

    void drawTooltip (juce::Graphics& g, const juce::String& text, int w, int h) override
    {
        auto r = juce::Rectangle<float> ((float) w, (float) h);
        g.setColour (juce::Colour (0xff0d0904));
        g.fillRoundedRectangle (r, 4.0f);
        g.setColour (col::amber.withAlpha (0.55f));
        g.drawRoundedRectangle (r.reduced (0.5f), 4.0f, 1.0f);
        juce::TextLayout tl;
        layoutTip (tl, text);
        tl.draw (g, r.reduced (10.0f, 7.0f));
    }

private:
    static void layoutTip (juce::TextLayout& tl, const juce::String& text)
    {
        juce::AttributedString a;
        a.setJustification (juce::Justification::topLeft);
        // primeira linha em âmbar (título), resto em creme
        const int nl = text.indexOfChar ('\n');
        if (nl > 0)
        {
            a.append (text.substring (0, nl + 1), mono (14.0f), col::amber);
            a.append (text.substring (nl + 1), juce::Font (juce::FontOptions (13.0f)), col::print);
        }
        else
            a.append (text, mono (14.0f), col::amber);
        tl.createLayout (a, 320.0f);
    }

public:

    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider& s) override
    {
        const bool enabled = s.isEnabled();
        auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h);
        const float size = juce::jmin (b.getWidth(), b.getHeight());
        const auto c = b.getCentre();
        const float rOuter = size * 0.5f;
        const float rTicks = rOuter - 2.0f;
        const float rBody  = rOuter - juce::jmax (5.5f, size * 0.14f);

        // arco de modulação
        const auto& props = s.getProperties();
        if (props.contains ("modLo") && enabled)
        {
            const float lo = (float) props["modLo"], hi = (float) props["modHi"];
            if (std::abs (hi - lo) > 0.002f)
            {
                juce::Path arc;
                arc.addCentredArc (c.x, c.y, rOuter - 1.2f, rOuter - 1.2f, 0.0f,
                                   startAngle + juce::jmin (lo, hi) * (endAngle - startAngle),
                                   startAngle + juce::jmax (lo, hi) * (endAngle - startAngle), true);
                g.setColour (col::amber.withAlpha (0.35f));
                g.strokePath (arc, juce::PathStrokeType (4.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                g.setColour (col::amber);
                g.strokePath (arc, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            }
        }

        if ((bool) props.getWithDefault ("big", false))
        {
            drawBigKnob (g, c, rOuter, pos, startAngle, endAngle, enabled, props);
            return;
        }

        // escala impressa (11 traços)
        g.setColour (enabled ? col::print : col::printDim.withAlpha (0.5f));
        for (int i = 0; i <= 10; ++i)
        {
            const float a = startAngle + (float) i / 10.0f * (endAngle - startAngle);
            const float len = (i == 0 || i == 5 || i == 10) ? juce::jmax (2.5f, size * 0.07f) : juce::jmax (1.8f, size * 0.045f);
            const juce::Point<float> p1 (c.x + std::sin (a) * rTicks, c.y - std::cos (a) * rTicks);
            const juce::Point<float> p2 (c.x + std::sin (a) * (rTicks - len), c.y - std::cos (a) * (rTicks - len));
            g.drawLine ({ p1, p2 }, i % 5 == 0 ? 1.6f : 1.1f);
        }

        // sombra e corpo serrilhado
        auto body = juce::Rectangle<float> (rBody * 2.0f, rBody * 2.0f).withCentre (c);
        g.setColour (juce::Colours::black.withAlpha (0.7f));
        g.fillEllipse (body.translated (0.0f, 3.5f).expanded (1.0f));
        g.setColour (juce::Colour (0xff0f0e0d));
        g.fillEllipse (body);
        {
            const int teeth = 36;
            g.setColour (juce::Colour (0xff2c2926));
            for (int i = 0; i < teeth; ++i)
            {
                const float a = (float) i / (float) teeth * juce::MathConstants<float>::twoPi;
                juce::Path tooth;
                tooth.addTriangle (c.x + std::sin (a - 0.05f) * rBody, c.y - std::cos (a - 0.05f) * rBody,
                                   c.x + std::sin (a + 0.05f) * rBody, c.y - std::cos (a + 0.05f) * rBody,
                                   c.x + std::sin (a) * (rBody - juce::jmax (2.5f, size * 0.06f)), c.y - std::cos (a) * (rBody - juce::jmax (2.5f, size * 0.06f)));
                g.fillPath (tooth);
            }
        }
        g.setColour (juce::Colours::black);
        g.drawEllipse (body, 1.0f);

        // capa
        const float rCap = rBody - juce::jmax (2.5f, size * 0.07f);
        auto cap = juce::Rectangle<float> (rCap * 2.0f, rCap * 2.0f).withCentre (c);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff4a4541), cap.getX() + cap.getWidth() * 0.38f, cap.getY() + cap.getHeight() * 0.3f,
                                                 juce::Colour (0xff0c0b0a), cap.getRight(), cap.getBottom(), true));
        g.fillEllipse (cap);
        g.setColour (juce::Colours::white.withAlpha (0.1f));
        g.drawEllipse (cap.reduced (0.6f), 1.0f);

        // ponteiro
        const float angle = startAngle + pos * (endAngle - startAngle);
        juce::Path ptr;
        const float pw = juce::jmax (2.2f, size * 0.035f);
        ptr.addRoundedRectangle (-pw * 0.5f, -rCap + 2.0f, pw, rCap * 0.62f, pw * 0.3f);
        g.setColour (enabled ? col::print : col::printDim);
        g.fillPath (ptr, juce::AffineTransform::rotation (angle).translated (c.x, c.y));
    }

    // Knob grande de instrumento analógico: saia de alumínio escovado com escala,
    // corpo preto serrilhado e linha branca de ponteiro que atravessa a saia.
    static void drawBigKnob (juce::Graphics& g, juce::Point<float> c, float rOuter, float pos,
                             float startAngle, float endAngle, bool enabled, const juce::NamedValueSet& props)
    {
        const float rSkirt = rOuter - 3.0f;
        const float rBody  = rSkirt * 0.66f;
        const float angle  = startAngle + pos * (endAngle - startAngle);
        auto pt = [c] (float a, float r) { return juce::Point<float> (c.x + std::sin (a) * r, c.y - std::cos (a) * r); };

        // traços da escala sobre o painel (marcas principais vêm em "ticks", 0..1)
        g.setColour (enabled ? col::print : col::printDim.withAlpha (0.5f));
        for (int i = 0; i <= 40; ++i)
        {
            const float a = startAngle + (float) i / 40.0f * (endAngle - startAngle);
            g.drawLine ({ pt (a, rOuter + 1.0f), pt (a, rOuter - 2.0f) }, 0.8f);
        }
        if (props.contains ("ticks"))
            if (auto* arr = props["ticks"].getArray())
                for (auto& v : *arr)
                {
                    const float a = startAngle + (float) v * (endAngle - startAngle);
                    g.drawLine ({ pt (a, rOuter + 2.0f), pt (a, rOuter - 4.0f) }, 1.6f);
                }

        // sombra
        auto skirt = juce::Rectangle<float> (rSkirt * 2.0f, rSkirt * 2.0f).withCentre (c);
        g.setColour (juce::Colours::black.withAlpha (0.75f));
        g.fillEllipse (skirt.translated (0.0f, 5.0f).expanded (1.5f));

        // saia de alumínio escovado (gradiente cônico simulado em fatias)
        {
            const int n = 72;
            for (int i = 0; i < n; ++i)
            {
                const float a0 = (float) i / (float) n * juce::MathConstants<float>::twoPi;
                const float a1 = (float) (i + 1) / (float) n * juce::MathConstants<float>::twoPi + 0.01f;
                const float l = 0.5f + 0.5f * std::cos (2.0f * (a0 - 0.7f));      // dois brilhos opostos
                const float v = 0.42f + 0.38f * l + 0.04f * std::sin (a0 * 23.0f);
                juce::Path slice;
                slice.startNewSubPath (c);
                slice.lineTo (pt (a0, rSkirt));
                slice.lineTo (pt (a1, rSkirt));
                slice.closeSubPath();
                g.setColour (juce::Colour::fromFloatRGBA (v * 0.98f, v * 0.97f, v * 0.94f, 1.0f).withMultipliedBrightness (enabled ? 1.0f : 0.6f));
                g.fillPath (slice);
            }
            g.setColour (juce::Colours::black.withAlpha (0.55f));
            g.drawEllipse (skirt, 1.2f);
            g.setColour (juce::Colours::white.withAlpha (0.35f));
            g.drawEllipse (skirt.reduced (1.2f), 0.8f);

            // escala gravada na saia
            g.setColour (juce::Colour (0xff1a1714).withAlpha (0.75f));
            for (int i = 0; i <= 20; ++i)
            {
                // a saia gira junto com o knob
                const float a = startAngle + (float) i / 20.0f * (endAngle - startAngle);
                const float rot = a + (angle - startAngle) - (endAngle - startAngle) * 0.5f;
                const float len = i % 5 == 0 ? rSkirt * 0.16f : rSkirt * 0.09f;
                g.drawLine ({ pt (rot, rSkirt - 2.0f), pt (rot, rSkirt - 2.0f - len) }, i % 5 == 0 ? 1.4f : 0.9f);
            }
        }

        // corpo preto serrilhado
        auto body = juce::Rectangle<float> (rBody * 2.0f, rBody * 2.0f).withCentre (c);
        g.setColour (juce::Colours::black.withAlpha (0.6f));
        g.fillEllipse (body.translated (0.0f, 3.0f));
        g.setColour (juce::Colour (0xff0e0d0c));
        g.fillEllipse (body);
        {
            const int teeth = 48;
            for (int i = 0; i < teeth; ++i)
            {
                const float a = (float) i / (float) teeth * juce::MathConstants<float>::twoPi + angle;
                const float lit = 0.5f + 0.5f * std::cos (a - angle + 2.3f);
                g.setColour (juce::Colour (0xff2a2724).interpolatedWith (juce::Colour (0xff4a4641), lit * 0.6f));
                g.drawLine ({ pt (a, rBody - 0.5f), pt (a, rBody - rBody * 0.16f) }, 1.6f);
            }
        }
        g.setColour (juce::Colours::black);
        g.drawEllipse (body, 1.0f);

        // topo côncavo
        const float rCap = rBody * 0.8f;
        auto cap = juce::Rectangle<float> (rCap * 2.0f, rCap * 2.0f).withCentre (c);
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff3d3935), cap.getX() + cap.getWidth() * 0.3f, cap.getY() + cap.getHeight() * 0.25f,
                                                 juce::Colour (0xff090808), cap.getRight(), cap.getBottom(), true));
        g.fillEllipse (cap);
        g.setGradientFill (juce::ColourGradient (juce::Colours::black.withAlpha (0.0f), c.x, c.y,
                                                 juce::Colours::white.withAlpha (0.07f), cap.getX(), cap.getY(), true));
        g.fillEllipse (cap.reduced (rCap * 0.15f));
        g.setColour (juce::Colours::white.withAlpha (0.08f));
        g.drawEllipse (cap.reduced (0.6f), 1.0f);

        // linha de ponteiro: atravessa a capa e a saia
        g.setColour (enabled ? juce::Colour (0xfff4efe4) : col::printDim);
        g.drawLine ({ pt (angle, rCap * 0.25f), pt (angle, rBody - 1.0f) }, 2.4f);
        g.setColour (juce::Colour (0xff141210));
        g.drawLine ({ pt (angle, rBody + 1.0f), pt (angle, rSkirt - 1.5f) }, 3.0f);
    }
};

//==============================================================================
// Knob com rótulo serigrafado e leitura âmbar
class Knob : public juce::Component
{
public:
    enum class Layout { vertical, horizontal };

    Knob (juce::AudioProcessorValueTreeState& state, const juce::String& paramId, const juce::String& labelText,
          Layout l = Layout::vertical)
        : label (labelText), layout (l)
    {
        slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        slider.setRotaryParameters (juce::degreesToRadians (225.0f), juce::degreesToRadians (495.0f), true);
        slider.setMouseDragSensitivity (220);
        slider.onValueChange = [this] { repaint(); };
        addAndMakeVisible (slider);
        attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (state, paramId, slider);
        auto* p = state.getParameter (paramId);
        slider.setDoubleClickReturnValue (true, (double) p->convertFrom0to1 (p->getDefaultValue()));
    }

    void setKnobSize (int s) { knobSize = s; resized(); }

    // knob grande com escala numerada em volta (valores no domínio do parâmetro)
    void setBigScale (juce::Array<float> values, juce::StringArray texts)
    {
        scaleTexts = std::move (texts);
        scalePos.clear();
        juce::Array<juce::var> ticks;
        for (auto v : values)
        {
            const float p = (float) slider.valueToProportionOfLength ((double) v);
            scalePos.add (p);
            ticks.add (p);
        }
        slider.getProperties().set ("big", true);
        slider.getProperties().set ("ticks", ticks);
        resized();
        repaint();
    }
    void setTip (const juce::String& t) { slider.setTooltip (t); }

    void setModRange (float lo, float hi)
    {
        auto& p = slider.getProperties();
        if (std::abs ((float) p.getWithDefault ("modLo", -1.0f) - lo) > 0.001f
            || std::abs ((float) p.getWithDefault ("modHi", -1.0f) - hi) > 0.001f)
        {
            p.set ("modLo", lo);
            p.set ("modHi", hi);
            slider.repaint();
        }
    }

    void paint (juce::Graphics& g) override
    {
        const auto valueText = slider.getTextFromValue (slider.getValue());
        const bool en = isEnabled();
        const auto ink = en ? col::print : col::printDim.withAlpha (0.6f);

        if (layout == Layout::vertical && scaleTexts.size() > 0)
        {
            drawPrint (g, label.toUpperCase(), getLocalBounds().toFloat().removeFromTop (14.0f), 10.0f, ink, juce::Justification::centred, 0.2f);
            const auto c = slider.getBounds().toFloat().getCentre();
            const float r = (float) knobSize * 0.5f + 13.0f;
            const float a0 = juce::degreesToRadians (225.0f), a1 = juce::degreesToRadians (495.0f);
            g.setFont (mono (11.0f));
            g.setColour (en ? col::printDim : col::printDim.withAlpha (0.5f));
            for (int i = 0; i < scaleTexts.size(); ++i)
            {
                const float a = a0 + scalePos[i] * (a1 - a0);
                const juce::Point<float> p (c.x + std::sin (a) * r, c.y - std::cos (a) * r);
                g.drawText (scaleTexts[i], juce::Rectangle<float> (34.0f, 12.0f).withCentre (p), juce::Justification::centred);
            }
            auto readout = juce::Rectangle<float> ((float) getWidth() * 0.5f - 38.0f, (float) slider.getBottom() + 18.0f, 76.0f, 18.0f);
            paintReadout (g, readout, valueText, en);
        }
        else if (layout == Layout::vertical)
        {
            drawPrint (g, label.toUpperCase(), getLocalBounds().toFloat().removeFromTop (14.0f), 9.0f, ink, juce::Justification::centred);
            auto readout = juce::Rectangle<float> ((float) getWidth() * 0.5f - 34.0f, (float) slider.getBottom() + 4.0f, 68.0f, 17.0f);
            paintReadout (g, readout, valueText, en);
        }
        else
        {
            auto r = getLocalBounds().toFloat().withTrimmedLeft ((float) knobSize + 8.0f);
            drawPrint (g, label.toUpperCase(), r.removeFromTop (r.getHeight() * 0.5f), 8.0f, ink, juce::Justification::bottomLeft);
            g.setColour (en ? col::amber : col::printDim);
            g.setFont (mono (13.0f));
            g.drawText (valueText, r.withTrimmedTop (2.0f), juce::Justification::topLeft);
        }
    }

    void resized() override
    {
        if (layout == Layout::vertical && scaleTexts.size() > 0)
            slider.setBounds ((getWidth() - knobSize) / 2, 34, knobSize, knobSize);
        else if (layout == Layout::vertical)
            slider.setBounds ((getWidth() - knobSize) / 2, 17, knobSize, knobSize);
        else
            slider.setBounds (0, (getHeight() - knobSize) / 2, knobSize, knobSize);
    }

    static void paintReadout (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& text, bool lit)
    {
        g.setColour (col::screenLo);
        g.fillRoundedRectangle (r, 2.0f);
        g.setColour (juce::Colour (0xff2c1e0c));
        g.drawRoundedRectangle (r.reduced (0.5f), 2.0f, 1.0f);
        g.setFont (mono (13.0f));
        if (lit)
        {
            g.setColour (col::amberGlow.withAlpha (0.25f));
            g.drawText (text, r.translated (0.0f, 0.5f).expanded (1.0f, 0.0f), juce::Justification::centred);
        }
        g.setColour (lit ? col::amber : col::printDim);
        g.drawText (text, r, juce::Justification::centred);
    }

    juce::Slider slider;

private:
    juce::String label;
    Layout layout;
    int knobSize = 60;
    juce::StringArray scaleTexts;
    juce::Array<float> scalePos;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

//==============================================================================
// Fileira de teclas com lâmpada ligada a um parâmetro de escolha (só uma acesa)
class Segmented : public juce::Component, public juce::TooltipClient
{
public:
    using IconPainter = std::function<void (juce::Graphics&, juce::Rectangle<float>, int index)>;

    Segmented (juce::RangedAudioParameter& p, juce::StringArray labelsIn, juce::Array<int> valuesIn = {})
        : labels (std::move (labelsIn)), values (std::move (valuesIn)),
          attachment (p, [this] (float v) { current = juce::roundToInt (v); repaint(); }, nullptr)
    {
        if (values.isEmpty())
            for (int i = 0; i < labels.size(); ++i)
                values.add (i);
        attachment.sendInitialUpdate();
    }

    void setIconPainter (IconPainter p) { iconPainter = std::move (p); repaint(); }
    int getSelectedValue() const noexcept { return current; }

    // uma dica por tecla (mesma ordem dos rótulos)
    void setTips (juce::StringArray t) { tips = std::move (t); }
    juce::String getTooltip() override { return juce::isPositiveAndBelow (hover, tips.size()) ? tips[hover] : juce::String(); }

    void paint (juce::Graphics& g) override
    {
        for (int i = 0; i < labels.size(); ++i)
        {
            auto r = keyBounds (i);
            const bool on = values[i] == current;
            paintKey (g, r, on, i == hover, isEnabled());
            const auto face = on ? r.translated (0.0f, 1.0f) : r;
            paintLamp (g, { face.getX() + 9.0f, face.getCentreY() }, 6.0f, on && isEnabled());
            auto content = face.withTrimmedLeft (15.0f).reduced (2.0f, 0.0f);
            if (iconPainter != nullptr)
                iconPainter (g, content, i);
            else
                drawPrint (g, labels[i], content, 9.0f, col::keyInk, juce::Justification::centred, 0.08f);
        }
    }

    void mouseMove (const juce::MouseEvent& e) override { setHover (indexAt (e.position)); }
    void mouseExit (const juce::MouseEvent&) override   { setHover (-1); }
    void mouseDown (const juce::MouseEvent& e) override
    {
        const int i = indexAt (e.position);
        if (i >= 0)
            attachment.setValueAsCompleteGesture ((float) values[i]);
    }

private:
    juce::Rectangle<float> keyBounds (int i) const
    {
        const float gap = 4.0f;
        const float w = ((float) getWidth() - gap * (float) (labels.size() - 1)) / (float) labels.size();
        return { (w + gap) * (float) i, 0.0f, w, (float) getHeight() - 4.0f };
    }
    int indexAt (juce::Point<float> pt) const
    {
        for (int i = 0; i < labels.size(); ++i)
            if (keyBounds (i).expanded (2.0f, 2.0f).contains (pt))
                return i;
        return -1;
    }
    void setHover (int i) { if (i != hover) { hover = i; repaint(); } }

    juce::StringArray labels, tips;
    juce::Array<int> values;
    int current = 0, hover = -1;
    IconPainter iconPainter;
    juce::ParameterAttachment attachment;
};

//==============================================================================
// Tecla única liga/desliga (parâmetro bool)
class Toggle : public juce::Component, public juce::SettableTooltipClient
{
public:
    Toggle (juce::RangedAudioParameter& p, juce::String textIn)
        : text (std::move (textIn)),
          attachment (p, [this] (float v) { on = v > 0.5f; repaint(); }, nullptr)
    {
        attachment.sendInitialUpdate();
    }

    void paint (juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().withTrimmedBottom (4.0f);
        paintKey (g, r, on, hover, isEnabled());
        const auto face = on ? r.translated (0.0f, 1.0f) : r;
        paintLamp (g, { face.getX() + 9.0f, face.getCentreY() }, 6.0f, on && isEnabled());
        drawPrint (g, text, face.withTrimmedLeft (15.0f).reduced (2.0f, 0.0f), 9.0f, col::keyInk, juce::Justification::centred, 0.08f);
    }

    void mouseEnter (const juce::MouseEvent&) override { hover = true; repaint(); }
    void mouseExit (const juce::MouseEvent&) override  { hover = false; repaint(); }
    void mouseDown (const juce::MouseEvent&) override  { attachment.setValueAsCompleteGesture (on ? 0.0f : 1.0f); }

    bool isOn() const noexcept { return on; }

private:
    juce::String text;
    bool on = false, hover = false;
    juce::ParameterAttachment attachment;
};

//==============================================================================
// Teclas de escolha local (não é parâmetro): abas da modulação
class Tabs : public juce::Component, public juce::TooltipClient
{
public:
    explicit Tabs (juce::StringArray l) : labels (std::move (l)) {}
    void setTips (juce::StringArray t) { tips = std::move (t); }
    juce::String getTooltip() override { return juce::isPositiveAndBelow (hover, tips.size()) ? tips[hover] : juce::String(); }
    void mouseMove (const juce::MouseEvent& e) override { hover = juce::jlimit (0, labels.size() - 1, (int) (e.position.x / ((float) getWidth() / (float) labels.size()))); }
    void mouseExit (const juce::MouseEvent&) override { hover = -1; }
    std::function<void (int)> onChange;
    int getIndex() const noexcept { return index; }
    void setIndex (int i) { if (i != index) { index = i; repaint(); if (onChange) onChange (index); } }

    void paint (juce::Graphics& g) override
    {
        const float gap = 4.0f;
        const float w = ((float) getWidth() - gap * (float) (labels.size() - 1)) / (float) labels.size();
        for (int i = 0; i < labels.size(); ++i)
        {
            auto r = juce::Rectangle<float> ((w + gap) * (float) i, 0.0f, w, (float) getHeight() - 4.0f);
            const bool on = i == index;
            paintKey (g, r, on, false);
            const auto face = on ? r.translated (0.0f, 1.0f) : r;
            paintLamp (g, { face.getX() + 9.0f, face.getCentreY() }, 6.0f, on);
            drawPrint (g, labels[i], face.withTrimmedLeft (15.0f), 9.0f, col::keyInk, juce::Justification::centred, 0.08f);
        }
    }

    void mouseDown (const juce::MouseEvent& e) override
    {
        const float w = (float) getWidth() / (float) labels.size();
        setIndex (juce::jlimit (0, labels.size() - 1, (int) (e.position.x / w)));
    }

private:
    juce::StringArray labels, tips;
    int index = 0, hover = -1;
};

//==============================================================================
// Ícones das formas de onda (traço escuro sobre a tecla)
inline void paintWaveIcon (juce::Graphics& g, juce::Rectangle<float> cell, int shape)
{
    auto r = juce::Rectangle<float> (20.0f, 10.0f).withCentre (cell.getCentre());
    juce::Path p;
    const float x0 = r.getX(), y0 = r.getY(), w = r.getWidth(), h = r.getHeight(), mid = r.getCentreY();
    switch (shape)
    {
        case 0:
            p.startNewSubPath (x0, mid);
            for (int i = 1; i <= 40; ++i)
            {
                const float t = (float) i / 40.0f;
                p.lineTo (x0 + t * w, mid - std::sin (t * juce::MathConstants<float>::twoPi * 1.5f) * h * 0.5f);
            }
            break;
        case 1:
            p.startNewSubPath (x0, y0 + h); p.lineTo (x0 + w * 0.25f, y0); p.lineTo (x0 + w * 0.5f, y0 + h);
            p.lineTo (x0 + w * 0.75f, y0); p.lineTo (x0 + w, y0 + h);
            break;
        case 2:
            p.startNewSubPath (x0, y0 + h); p.lineTo (x0 + w * 0.5f, y0); p.lineTo (x0 + w * 0.5f, y0 + h); p.lineTo (x0 + w, y0);
            break;
        case 3:
            p.startNewSubPath (x0, y0 + h); p.lineTo (x0, y0); p.lineTo (x0 + w * 0.25f, y0); p.lineTo (x0 + w * 0.25f, y0 + h);
            p.lineTo (x0 + w * 0.5f, y0 + h); p.lineTo (x0 + w * 0.5f, y0); p.lineTo (x0 + w * 0.75f, y0);
            p.lineTo (x0 + w * 0.75f, y0 + h); p.lineTo (x0 + w, y0 + h);
            break;
        default:
            p.startNewSubPath (x0, y0 + h * 0.6f); p.lineTo (x0 + w * 0.2f, y0 + h * 0.6f); p.lineTo (x0 + w * 0.2f, y0 + h * 0.1f);
            p.lineTo (x0 + w * 0.42f, y0 + h * 0.1f); p.lineTo (x0 + w * 0.42f, y0 + h * 0.9f); p.lineTo (x0 + w * 0.62f, y0 + h * 0.9f);
            p.lineTo (x0 + w * 0.62f, y0 + h * 0.35f); p.lineTo (x0 + w * 0.82f, y0 + h * 0.35f); p.lineTo (x0 + w * 0.82f, y0 + h * 0.7f);
            p.lineTo (x0 + w, y0 + h * 0.7f);
            break;
    }
    g.setColour (col::keyInk);
    g.strokePath (p, juce::PathStrokeType (1.8f, juce::PathStrokeType::mitered, juce::PathStrokeType::rounded));
}

//==============================================================================
// Seção: contorno serigrafado com etiqueta preenchida no topo
inline void paintSection (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& tag)
{
    g.setColour (col::line);
    g.drawRoundedRectangle (r.reduced (0.75f), 4.0f, 1.5f);

    auto f = display (11.0f).withExtraKerningFactor (0.14f);
    const float tw = juce::GlyphArrangement::getStringWidth (f, tag) + 20.0f;
    auto tagR = juce::Rectangle<float> (r.getX() + 20.0f, r.getY() - 11.0f, tw, 22.0f);
    g.setColour (col::panel);
    g.fillRect (tagR.expanded (6.0f, 0.0f).withHeight (12.0f).withY (r.getY() - 1.0f));
    g.setColour (col::print);
    g.fillRect (tagR);
    g.setColour (col::panel);
    g.setFont (f);
    g.drawText (tag, tagR, juce::Justification::centred, false);
}

// Tela de fósforo: moldura e fundo (desenhar o conteúdo por cima e depois o acabamento)
inline void paintScreenBase (juce::Graphics& g, juce::Rectangle<float> r, float radius = 10.0f)
{
    g.setColour (juce::Colour (0xff3a3530));
    g.fillRoundedRectangle (r.expanded (6.0f), radius + 5.0f);
    g.setColour (juce::Colour (0xff0a0908));
    g.fillRoundedRectangle (r.expanded (5.0f), radius + 4.0f);
    g.setGradientFill (juce::ColourGradient (col::screenHi, r.getCentreX(), r.getY() + r.getHeight() * 0.45f,
                                             col::screenLo, r.getX(), r.getBottom(), true));
    g.fillRoundedRectangle (r, radius);
}

inline void paintScreenFinish (juce::Graphics& g, juce::Rectangle<float> r, float radius = 10.0f)
{
    juce::Graphics::ScopedSaveState s (g);
    juce::Path clip;
    clip.addRoundedRectangle (r, radius);
    g.reduceClipRegion (clip);
    // linhas de varredura
    g.setColour (juce::Colours::black.withAlpha (0.28f));
    for (float y = r.getY(); y < r.getBottom(); y += 3.0f)
        g.fillRect (r.getX(), y, r.getWidth(), 1.0f);
    // vinheta e reflexo do vidro
    g.setGradientFill (juce::ColourGradient (juce::Colours::transparentBlack, r.getCentreX(), r.getCentreY(),
                                             juce::Colours::black.withAlpha (0.55f), r.getX(), r.getY(), true));
    g.fillRoundedRectangle (r, radius);
    g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.06f), r.getX(), r.getY(),
                                             juce::Colours::transparentWhite, r.getX() + r.getWidth() * 0.3f, r.getY() + r.getHeight() * 0.5f, false));
    g.fillRoundedRectangle (r, radius);
}

// traço de fósforo com brilho
inline void strokePhosphor (juce::Graphics& g, const juce::Path& p, float width = 1.9f)
{
    g.setColour (col::amberGlow.withAlpha (0.28f));
    g.strokePath (p, juce::PathStrokeType (width * 3.5f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (col::amberHot);
    g.strokePath (p, juce::PathStrokeType (width, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
}

inline void drawPhosphorText (juce::Graphics& g, const juce::String& s, juce::Rectangle<float> r, float h, juce::Justification j, float alpha = 1.0f)
{
    g.setFont (mono (h));
    g.setColour (col::amberGlow.withAlpha (0.3f * alpha));
    g.drawText (s, r.translated (0.0f, 0.5f), j, false);
    g.setColour (col::amber.withAlpha (alpha));
    g.drawText (s, r, j, false);
}

} // namespace ui
