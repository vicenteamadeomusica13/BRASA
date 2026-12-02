// Gera uma imagem PNG da interface do Brasa (para conferir o layout sem abrir um DAW).
// Uso: brasa_snapshot saida.png
#include "PluginProcessor.h"
#include "PluginEditor.h"

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;

    BrasaProcessor proc;
    proc.setPlayConfigDetails (2, 2, 48000.0, 512);
    proc.prepareToPlay (48000.0, 512);

    // alguns ajustes para a imagem mostrar modulação, sequência e saturação
    auto set = [&proc] (const juce::String& id, float v)
    {
        auto* p = proc.apvts.getParameter (id);
        p->setValueNotifyingHost (p->convertTo0to1 (v));
    };
    set (IDs::reso, 0.72f);
    set (IDs::drive, 6.0f);
    set (IDs::grave, 0.6f);
    set (IDs::satType, 2.0f);
    set (IDs::satDrive, 9.0f);
    set (IDs::seqOn, 1.0f);
    set (IDs::cutoff, 1200.0f);
    set (IDs::dual, 1.0f);
    set (IDs::cutoffR, 400.0f);
    set (IDs::resoR, 0.4f);
    set (IDs::tube, 4.0f);
    set (IDs::lfoDepth, 1.5f);
    set (IDs::lfoDiv, 3.0f);
    set (IDs::lfoShapeR, 3.0f);
    set (IDs::lfoDivR, 6.0f);
    set (IDs::lfoDepthR, 0.8f);
    set (IDs::modAmount (2, 0), 0.5f);
    const float lanes[2][8] = { { 0.9f, -0.3f, 0.6f, 0.1f, -0.8f, 0.4f, 1.0f, -0.5f },
                                { -0.4f, 0.7f, 0.2f, -0.9f, 0.5f, 0.0f, -0.2f, 0.8f } };
    for (int l = 0; l < 2; ++l)
        for (int s = 0; s < 8; ++s)
            set (IDs::seqStep (l, s), lanes[l][s]);

    // passa ruído rosado-ish para o analisador ter conteúdo
    juce::AudioBuffer<float> buf (2, 512);
    juce::MidiBuffer midi;
    juce::Random rng (3);
    float lp = 0.0f;
    for (int b = 0; b < 120; ++b)
    {
        for (int i = 0; i < 512; ++i)
        {
            lp = 0.97f * lp + 0.03f * (rng.nextFloat() * 2.0f - 1.0f);
            const float x = 0.25f * (rng.nextFloat() * 2.0f - 1.0f) + 2.0f * lp;
            buf.setSample (0, i, x);
            buf.setSample (1, i, x);
        }
        proc.processBlock (buf, midi);
    }

    std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
    ed->setSize (BrasaEditor::baseW, BrasaEditor::baseH);

    // deixa os timers da interface rodarem um pouco
    juce::MessageManager::getInstance()->runDispatchLoopUntil (2500);

    auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f);
    juce::File outFile (juce::File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? argv[1] : "brasa.png"));
    outFile.deleteFile();
    juce::FileOutputStream out (outFile);
    juce::PNGImageFormat png;
    png.writeImageToStream (img, out);
    std::printf ("ok: %s\n", outFile.getFullPathName().toRawUTF8());
    return 0;
}
