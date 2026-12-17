cmake_minimum_required(VERSION 3.22)

project(ResonanzEGuitar VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Copia automatica do .vst3 para a pasta comum de VST3. Fica desligada por
# padrao: em CI (e em maquina sem permissao de administrador) essa copia falha
# e derruba o build depois de tudo pronto. Ligue com -DRESONANZ_COPY_PLUGIN=ON.
option(RESONANZ_COPY_PLUGIN "Copiar o VST3 para a pasta comum apos o build" OFF)

if (MSVC)
    add_compile_options(/MP /utf-8 /permissive-)
endif()

# JUCE 8 vem por FetchContent: nao precisa de submodulo.
# Exemplos e extras (Projucer, AudioPluginHost) ficam desligados: nada disso e
# necessario para o plugin e so aumenta o tempo e as chances de erro de build.
set(JUCE_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(JUCE_BUILD_EXTRAS   OFF CACHE BOOL "" FORCE)
set(FETCHCONTENT_UPDATES_DISCONNECTED ON)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.4
    GIT_SHALLOW    TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(ResonanzEGuitar
    COMPANY_NAME              "Resonanz Audio"
    IS_SYNTH                  TRUE
    NEEDS_MIDI_INPUT          TRUE
    NEEDS_MIDI_OUTPUT         FALSE
    IS_MIDI_EFFECT            FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD   ${RESONANZ_COPY_PLUGIN}
    PLUGIN_MANUFACTURER_CODE  Rsnz
    # ID novo de proposito: com o codigo antigo (Regt) a DAW reaproveitava a
    # classificacao guardada em cache e continuava listando o plugin como
    # efeito. Com um ID novo ela registra o plugin do zero.
    PLUGIN_CODE               Rg2t
    # Instrumento: a DAW lista o plugin na pasta de instrumentos virtuais.
    VST3_CATEGORIES           "Instrument|Synth"
    # Somente VST3: sem Standalone, sem AU e sem VST2.
    FORMATS                   VST3
    PRODUCT_NAME              "Resonanz e-Guitar")

# Interface customizada Resonanz + teclado MIDI virtual (mouse).
target_sources(ResonanzEGuitar PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/PluginEditor.h)

target_compile_definitions(ResonanzEGuitar PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_STRICT_REFCOUNTEDPOINTER=1
    RESONANZ_VERSION="1.0.0")

target_link_libraries(ResonanzEGuitar
    PRIVATE
        # MIDI device/listener declarations are required by JUCE MIDI utility headers.
        juce::juce_audio_devices
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
