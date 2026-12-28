cmake_minimum_required(VERSION 3.22)
project(ReverbSuave VERSION 3.2.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Usa una copia local con -DJUCE_DIR_LOCAL=ruta; si no, descarga JUCE de GitHub.
set(JUCE_DIR_LOCAL "" CACHE PATH "Carpeta local de JUCE")
if(JUCE_DIR_LOCAL)
    add_subdirectory(${JUCE_DIR_LOCAL} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.4
        GIT_SHALLOW ON)
    FetchContent_MakeAvailable(JUCE)
endif()
include(${CMAKE_CURRENT_LIST_DIR}/../Comun/idioma/idioma.cmake)

juce_add_plugin(ReverbSuave
    COMPANY_NAME "Polytheist"
    # Estos codigos identifican al plugin en los proyectos guardados: no cambiarlos
    PLUGIN_MANUFACTURER_CODE Rvsv
    PLUGIN_CODE Rsv1
    FORMATS VST3 Standalone
    VST3_CATEGORIES Fx Reverb
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PRODUCT_NAME "Polytheist")

target_sources(ReverbSuave PRIVATE Source/Plugin.cpp)
target_compile_definitions(ReverbSuave PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(ReverbSuave
    PRIVATE juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)
if(MSVC)
    target_compile_options(ReverbSuave PRIVATE /utf-8)
endif()

# Capturas de la interfaz y pruebas de la fila (solo para desarrollo)
option(CAPTURAS "Compilar la herramienta de capturas" OFF)
if(CAPTURAS)
    juce_add_console_app(Captura PRODUCT_NAME "Captura")
    target_sources(Captura PRIVATE pruebas/captura.cpp)
    target_compile_definitions(Captura PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(Captura PRIVATE juce::juce_audio_utils juce::juce_recommended_config_flags)
    if(MSVC)
        target_compile_options(Captura PRIVATE /utf-8)
    endif()
endif()
