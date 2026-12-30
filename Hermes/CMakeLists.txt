cmake_minimum_required(VERSION 3.22)
project(Hermes VERSION 1.4.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Un solo archivo, sin depender de instalar nada mas
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)
include(${CMAKE_CURRENT_LIST_DIR}/../Comun/idioma/idioma.cmake)
include(${CMAKE_CURRENT_LIST_DIR}/ia/ia.cmake)

juce_add_plugin(Hermes
    COMPANY_NAME "SGOP"
    COMPANY_COPYRIGHT "SGOP. GNU AGPLv3"
    # Estos codigos identifican al plugin en los proyectos guardados: no cambiarlos
    PLUGIN_MANUFACTURER_CODE Rvsv
    PLUGIN_CODE Her6
    FORMATS VST3 Standalone
    VST3_CATEGORIES Fx Vocals "Pitch Shift"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    MICROPHONE_PERMISSION_ENABLED TRUE
    MICROPHONE_PERMISSION_TEXT "Para grabar tu voz"
    ICON_BIG icono.png
    PRODUCT_NAME "Hermes")

target_sources(Hermes PRIVATE Source/Plugin.cpp Source/Exportar.cpp)
target_compile_definitions(Hermes PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_USE_CUSTOM_PLUGIN_STANDALONE_APP=1)
target_link_libraries(Hermes
    PRIVATE hermes_ia juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

option(PRUEBAS "Compilar las pruebas" OFF)
if(PRUEBAS)
    juce_add_console_app(Prueba PRODUCT_NAME "Prueba")
    target_sources(Prueba PRIVATE pruebas/prueba.cpp Source/Exportar.cpp)
    target_compile_definitions(Prueba PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(Prueba PRIVATE hermes_ia juce::juce_audio_utils juce::juce_recommended_config_flags)
endif()
# Vigila cada acceso a la memoria
option(MEMORIA "Pruebas con AddressSanitizer" OFF)
if(MEMORIA AND MSVC AND TARGET Prueba)
    target_compile_options(Prueba PRIVATE /fsanitize=address /Zi)
    target_link_options(Prueba PRIVATE /DEBUG /INCREMENTAL:NO)
endif()
if(MSVC)
    foreach(t Hermes Prueba)
        if(TARGET ${t})
            target_compile_options(${t} PRIVATE /utf-8 /bigobj)
        endif()
    endforeach()
endif()
