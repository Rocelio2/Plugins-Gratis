cmake_minimum_required(VERSION 3.22)
project(Dioniso VERSION 1.1.1 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)
include(${CMAKE_CURRENT_LIST_DIR}/../Comun/idioma/idioma.cmake)

juce_add_plugin(Dioniso
    COMPANY_NAME "Dioniso"
    # Estos codigos identifican al plugin en los proyectos guardados: no cambiarlos
    PLUGIN_MANUFACTURER_CODE Rvsv
    PLUGIN_CODE Dio3
    FORMATS VST3 Standalone
    VST3_CATEGORIES Instrument Sampler
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PRODUCT_NAME "Dioniso")

target_sources(Dioniso PRIVATE Source/Plugin.cpp)
target_compile_definitions(Dioniso PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(Dioniso
    PRIVATE juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

option(CAPTURAS "Compilar la herramienta de capturas" OFF)
if(CAPTURAS)
    juce_add_console_app(Captura PRODUCT_NAME "Captura")
    target_sources(Captura PRIVATE pruebas/captura.cpp)
    target_compile_definitions(Captura PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(Captura PRIVATE juce::juce_audio_utils juce::juce_recommended_config_flags)
endif()
if(MSVC)
    target_compile_options(Dioniso PRIVATE /utf-8 /bigobj)
    if(CAPTURAS)
        target_compile_options(Captura PRIVATE /utf-8 /bigobj)
    endif()
endif()
