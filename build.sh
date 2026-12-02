#!/bin/bash
# Compila o Brasa (VST3 + AU + Standalone) e instala na pasta de plug-ins do usuário.
# Uso: abra o Terminal nesta pasta e rode:  bash build.sh
set -e
cd "$(dirname "$0")"

echo "== Brasa · Penta Filter =="

# 1) Ferramentas de linha de comando da Apple (compilador)
if ! xcode-select -p >/dev/null 2>&1; then
    echo "Instalando as ferramentas de linha de comando da Apple..."
    echo "Uma janela vai abrir: clique em Instalar e, quando terminar, rode 'bash build.sh' de novo."
    xcode-select --install
    exit 1
fi

# 2) CMake
if ! command -v cmake >/dev/null 2>&1; then
    if command -v brew >/dev/null 2>&1; then
        echo "Instalando o CMake pelo Homebrew..."
        brew install cmake
    else
        echo "Falta o CMake. Instale o Homebrew (https://brew.sh) e rode 'bash build.sh' de novo,"
        echo "ou baixe o CMake em https://cmake.org/download e ative 'Install command line tools'."
        exit 1
    fi
fi

# 3) Compila (na primeira vez baixa o JUCE do GitHub)
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release -j "$(sysctl -n hw.ncpu)"

echo ""
echo "Pronto! Instalado em:"
echo "  VST3: ~/Library/Audio/Plug-Ins/VST3/Brasa.vst3"
echo "  AU:   ~/Library/Audio/Plug-Ins/Components/Brasa.component"
echo "No Cubase: Studio > VST Plug-in Manager > recarregar (ou reabra o Cubase)."
