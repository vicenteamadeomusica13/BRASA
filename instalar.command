#!/bin/bash
# Instalador do Brasa — dê dois cliques neste arquivo (ele precisa estar na mesma pasta dos zips).
# Brasa installer — double-click this file (keep it in the same folder as the zips).
cd "$(dirname "$0")"
clear
echo "=============================================="
echo "   BRASA · Penta Filter — instalador"
echo "=============================================="
echo ""

VST3_DIR="$HOME/Library/Audio/Plug-Ins/VST3"
AU_DIR="$HOME/Library/Audio/Plug-Ins/Components"
mkdir -p "$VST3_DIR" "$AU_DIR"
ok=0

if [ -f Brasa-VST3.zip ]; then
    rm -rf "$VST3_DIR/Brasa.vst3"
    ditto -x -k Brasa-VST3.zip "$VST3_DIR"
    xattr -cr "$VST3_DIR/Brasa.vst3" 2>/dev/null
    echo "✓ VST3 instalado (Cubase, Ableton, Bitwig, Reaper...)"
    ok=1
fi

if [ -f Brasa-AU.zip ]; then
    rm -rf "$AU_DIR/Brasa.component"
    ditto -x -k Brasa-AU.zip "$AU_DIR"
    xattr -cr "$AU_DIR/Brasa.component" 2>/dev/null
    killall -9 AudioComponentRegistrar 2>/dev/null   # o Logic enxerga o AU novo sem reiniciar o Mac
    echo "✓ AU instalado (Logic, GarageBand, Ableton)"
    ok=1
fi

if [ $ok -eq 0 ]; then
    echo "✗ Não achei Brasa-VST3.zip nem Brasa-AU.zip nesta pasta."
    echo "  Coloque este instalador na mesma pasta dos zips e tente de novo."
fi

# cópias antigas na pasta do sistema confundem o DAW
for old in "/Library/Audio/Plug-Ins/VST3/Brasa.vst3" "/Library/Audio/Plug-Ins/Components/Brasa.component"; do
    if [ -e "$old" ]; then
        echo ""
        echo "Achei uma versão antiga em: $old"
        echo "Digite a senha do Mac para removê-la (ela não aparece enquanto você digita):"
        sudo rm -rf "$old" && echo "✓ versão antiga removida"
    fi
done

echo ""
echo "Pronto! Abra (ou reabra) o seu DAW."
echo "Cubase: se o Brasa não aparecer, vá em Studio > VST Plug-in Manager,"
echo "procure o Brasa na Blocklist e clique em Reactivate."
echo ""
read -n 1 -s -r -p "Aperte qualquer tecla para fechar."
