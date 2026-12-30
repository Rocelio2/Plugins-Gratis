cmake_minimum_required(VERSION 3.22)
project(Olimpo VERSION 2.7.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Sin depender de instalar nada mas
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)
include(${CMAKE_CURRENT_LIST_DIR}/../Comun/idioma/idioma.cmake)

# La imagen de cada tarjeta es la captura de su plugin
set(IMAGENES)
foreach(p Polytheist Hefesto Hermes Dioniso SynthAtenea BajoHades Apolo RetroLoki Zeus)
    configure_file(../${p}/captura.png ${CMAKE_BINARY_DIR}/imagenes/${p}.png COPYONLY)
    list(APPEND IMAGENES ${CMAKE_BINARY_DIR}/imagenes/${p}.png)
endforeach()
juce_add_binary_data(Imagenes SOURCES ${IMAGENES})

juce_add_plugin(Olimpo
    COMPANY_NAME "SGOP"
    COMPANY_COPYRIGHT "SGOP. GNU AGPLv3"
    # Estos codigos identifican al plugin en los proyectos guardados: no cambiarlos
    PLUGIN_MANUFACTURER_CODE Rvsv
    PLUGIN_CODE Oli9
    FORMATS VST3 Standalone
    VST3_CATEGORIES Instrument Synth
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    ICON_BIG icono.png
    PRODUCT_NAME "Olimpo")

# Copia y borra plugins con permiso de Windows. Va dentro de la carpeta del VST3
juce_add_gui_app(Ayudante PRODUCT_NAME "Instalador de Olimpo" COMPANY_NAME "SGOP" COMPANY_COPYRIGHT "SGOP. GNU AGPLv3" ICON_BIG icono.png)
target_sources(Ayudante PRIVATE Source/Ayudante.cpp)
target_link_libraries(Ayudante PRIVATE juce::juce_cryptography juce::juce_recommended_config_flags)
target_compile_definitions(Ayudante PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
add_dependencies(Olimpo_VST3 Ayudante)
add_custom_command(TARGET Olimpo_VST3 POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:Olimpo_VST3>/../Resources"
    COMMAND ${CMAKE_COMMAND} -E copy "$<TARGET_FILE:Ayudante>" "$<TARGET_FILE_DIR:Olimpo_VST3>/../Resources/Instalador de Olimpo.exe"
    VERBATIM)

include(${CMAKE_CURRENT_LIST_DIR}/../Hermes/ia/ia.cmake)
set(PARTES Source/Biblioteca.cpp Source/Permiso.cpp Source/Polytheist.cpp Source/SoundFont.cpp Source/Hermes.cpp Source/Dioniso.cpp Source/Instrumentos.cpp ../Hermes/Source/Exportar.cpp)
target_sources(Olimpo PRIVATE Source/Plugin.cpp ${PARTES})
target_compile_definitions(Olimpo PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_PLUGINHOST_VST3=1 JUCE_USE_CUSTOM_PLUGIN_STANDALONE_APP=1)
target_link_libraries(Olimpo
    PRIVATE hermes_ia Imagenes juce::juce_audio_utils juce::juce_cryptography
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)

option(PRUEBAS "Compilar las pruebas" OFF)
if(PRUEBAS)
    juce_add_console_app(Prueba PRODUCT_NAME "Prueba")
    target_sources(Prueba PRIVATE pruebas/prueba.cpp pruebas/foto.cpp ${PARTES})
    target_compile_definitions(Prueba PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_PLUGINHOST_VST3=1 JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(Prueba PRIVATE hermes_ia Imagenes juce::juce_audio_utils juce::juce_cryptography juce::juce_recommended_config_flags)
endif()

if(MSVC)
    foreach(t Olimpo Ayudante Prueba)
        if(TARGET ${t})
            target_compile_options(${t} PRIVATE /utf-8 /bigobj)
        endif()
    endforeach()
endif()
