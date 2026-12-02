cmake_minimum_required(VERSION 3.22)

# Mac: Universal (Apple Silicon + Intel), macOS 11+
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Versão mínima do macOS")
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Arquiteturas")

project(Brasa VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# JUCE: usa uma cópia local se BRASA_JUCE_PATH for passado; senão baixa do GitHub
set(BRASA_JUCE_PATH "" CACHE PATH "Pasta de uma cópia local do JUCE (opcional)")
if(BRASA_JUCE_PATH)
    add_subdirectory(${BRASA_JUCE_PATH} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.9
        GIT_SHALLOW ON)
    FetchContent_MakeAvailable(JUCE)
endif()

if(APPLE)
    set(BRASA_FORMATS VST3 AU Standalone)
else()
    set(BRASA_FORMATS VST3)
endif()

juce_add_plugin(Brasa
    COMPANY_NAME "Vicente Amadeo"
    BUNDLE_ID "com.vicenteamadeo.brasa"
    PLUGIN_MANUFACTURER_CODE Vamd
    PLUGIN_CODE Brs1
    FORMATS ${BRASA_FORMATS}
    PRODUCT_NAME "Brasa"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES Fx Filter
    AU_MAIN_TYPE kAudioUnitType_Effect
    COPY_PLUGIN_AFTER_BUILD TRUE)

target_sources(Brasa PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_include_directories(Brasa PRIVATE Source)

# fontes embutidas (licença SIL Open Font License, ver Resources/fonts)
juce_add_binary_data(BrasaData SOURCES
    Resources/fonts/Michroma-Regular.ttf
    Resources/fonts/ShareTechMono-Regular.ttf)

target_compile_definitions(Brasa PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

# ferramenta opcional que salva uma imagem da interface (não é necessária para o plugin)
option(BRASA_BUILD_SNAPSHOT "Compila a ferramenta de captura da interface" OFF)
if(BRASA_BUILD_SNAPSHOT)
    juce_add_console_app(brasa_snapshot PRODUCT_NAME "brasa_snapshot")
    target_sources(brasa_snapshot PRIVATE tests/snapshot.cpp Source/PluginProcessor.cpp Source/PluginEditor.cpp)
    target_include_directories(brasa_snapshot PRIVATE Source)
    target_compile_definitions(brasa_snapshot PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1
                               JUCE_ALSA=0 JUCE_JACK=0)
    target_link_libraries(brasa_snapshot PRIVATE BrasaData juce::juce_audio_utils juce::juce_dsp
                          juce::juce_recommended_config_flags)
endif()

if(NOT APPLE)
    # build de teste em Linux, sem dispositivos de áudio
    target_compile_definitions(Brasa PUBLIC JUCE_ALSA=0 JUCE_JACK=0)
endif()

target_link_libraries(Brasa
    PRIVATE
        BrasaData
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
