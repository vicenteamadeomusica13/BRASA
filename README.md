# BRASA · Penta Filter   

Plugin de filtro com 5 modelos, saturação (fita, válvula, transformador), matriz de modulação (LFO, envelope e sequenciador de 8 passos), modulação estéreo L/R, Mid/Side, proteção de grave e analisador de espectro. Formatos: **VST3, AU e Standalone** (macOS 11 ou mais novo, Apple Silicon e Intel).

## Como compilar e instalar no Mac

O jeito fácil: abra o **Terminal**, arraste a pasta `Brasa` para dentro dele depois de digitar `cd ` (com espaço) e aperte Enter. Depois rode:

```bash
bash build.sh
```

O script confere se você tem o compilador da Apple e o CMake (e instala o que faltar), baixa o JUCE na primeira vez e compila. Leva alguns minutos. No fim, o plugin já fica instalado em:

- VST3: `~/Library/Audio/Plug-Ins/VST3/Brasa.vst3`
- AU: `~/Library/Audio/Plug-Ins/Components/Brasa.component`

**Cubase:** usa VST3. Abra o Cubase (ou, se já estiver aberto, vá em *Studio > VST Plug-in Manager* e clique em recarregar). O Brasa aparece em *Vicente Amadeo > Brasa*, na categoria Filter.

Manual, sem o script: `cmake -B build -DCMAKE_BUILD_TYPE=Release` e `cmake --build build --config Release`. Já tem uma cópia do JUCE? Acrescente `-DBRASA_JUCE_PATH=/caminho/do/JUCE` no primeiro comando.

## Os 5 filtros

| Modelo | Inspiração | Caráter |
|---|---|---|
| **Rubber** | ladder de diodos (303) | ressonância elástica, "chiclete", não pesa no grave |
| **Ladder** | ladder de transistores (Moog) | 24 dB/oct encorpado, auto-oscila no máximo |
| **Scream** | Sallen-Key com diodo (MS-20) | 12 dB/oct, ressonância que grita e satura |
| **Cream** | SSM2040 (Kobol, Prophet-5 rev 1/2) | 24 dB/oct, ressonância mais redonda |
| **Clean** | linear | sem ressonância nem cor, 6 ou 12 dB/oct |

- **Grave**: repõe o grave que a ressonância rouba (0% = comportamento original, 100% = grave intacto).
- **Drive** do filtro empurra o próprio filtro (muda a ressonância); o drive da **SAT** é a cor da fita/válvula/transformador, com compensação de volume.
- **Prot. grave**: crossover Linkwitz-Riley de 24 dB; abaixo da frequência escolhida o sinal não passa pelo filtro nem pela saturação.

## Modulação

A matriz de pinos liga **LFO, ENV e SEQ** a **Cutoff, Ressonância, Drive, Saturação e Mix**. Arraste um pino para cima ou para baixo para mudar a quantidade; duplo clique tira o pino. Pino creme = para cima, vermelho = para baixo. O arco âmbar em volta dos botões mostra até onde a modulação leva cada um.

Com **Mod estéreo** ligado: o LFO do canal R pode ser defasado (Fase L/R), o envelope segue cada canal e a sequência pode ter linhas L e R diferentes (desligue "L/R juntos").

## Fase e latência

O processamento roda a 4× com filtros FIR de **fase linear**: a sobreamostragem só atrasa o sinal, sem mexer na fase. A latência é informada ao DAW e o sinal seco do Mix é atrasado igual, então misturar seco e processado não causa cancelamento. Lembre que todo filtro muda a fase em volta do corte (analógico também) e que, com a modulação L/R ligada, os canais ficam diferentes de propósito: vale conferir em mono.

## Estrutura

- `Source/dsp/` — filtros, saturação, crossover e modulação em C++ puro (sem JUCE)
- `Source/PluginProcessor.*` — parâmetros, sobreamostragem, matriz e mix
- `Source/UI.h`, `Source/Views.h`, `Source/PluginEditor.*` — interface
- `tests/dsp_test.cpp` — teste de estabilidade do DSP: `c++ -std=c++17 -O2 -ISource tests/dsp_test.cpp -o dsp_test && ./dsp_test`
- `Resources/fonts/` — Michroma e Share Tech Mono (SIL Open Font License)
