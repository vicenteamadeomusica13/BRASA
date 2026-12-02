#!/bin/bash
# Instala o Brasa baixado do GitHub: coloque este arquivo na mesma pasta dos zips e dê dois cliques.
cd "$(dirname "$0")"
VST3_DIR="$HOME/Library/Audio/Plug-Ins/VST3"
AU_DIR="$HOME/Library/Audio/Plug-Ins/Components"
mkdir -p "$VST3_DIR" "$AU_DIR"

if [ -f Brasa-VST3.zip ]; then
    rm -rf "$VST3_DIR/Brasa.vst3"
    ditto -x -k Brasa-VST3.zip "$VST3_DIR"
    xattr -dr com.apple.quarantine "$VST3_DIR/Brasa.vst3" 2>/dev/null
    echo "VST3 instalado em $VST3_DIR"
fi

if [ -f Brasa-AU.zip ]; then
    rm -rf "$AU_DIR/Brasa.component"
    ditto -x -k Brasa-AU.zip "$AU_DIR"
    xattr -dr com.apple.quarantine "$AU_DIR/Brasa.component" 2>/dev/null
    echo "AU instalado em $AU_DIR"
fi

echo ""
echo "Pronto. No Cubase: Studio > VST Plug-in Manager > recarregar, ou reabra o Cubase."
read -n 1 -s -r -p "Aperte qualquer tecla para fechar."
