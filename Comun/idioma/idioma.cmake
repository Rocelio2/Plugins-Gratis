# Mete la traduccion en el sitio de JUCE donde se dibuja el texto. Se incluye justo despues de FetchContent_MakeAvailable(JUCE)
if(juce_SOURCE_DIR)
    set(_m "${juce_SOURCE_DIR}/modules")
else()
    set(_m "${JUCE_SOURCE_DIR}/modules")
endif()
set(_g "${_m}/juce_graphics")
file(READ "${CMAKE_CURRENT_LIST_DIR}/en.txt" _t HEX)
string(REGEX REPLACE "(................................................................)" "\\1\n" _t "${_t}")
string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," _t "${_t}")
file(WRITE "${_g}/fonts/juce_IdiomaTextos.inc" "${_t}\n")
configure_file("${CMAKE_CURRENT_LIST_DIR}/Idioma.h" "${_g}/fonts/juce_Idioma.h" COPYONLY)
configure_file("${CMAKE_CURRENT_LIST_DIR}/Idioma.cpp" "${_g}/fonts/juce_Idioma.cpp" COPYONLY)

function(idioma_cambia archivo)
    file(READ "${archivo}" t)
    if(t MATCHES "Idioma::|juce_Idioma")
        return()
    endif()
    string(REPLACE "\r\n" "\n" t "${t}")
    math(EXPR n "${ARGC} - 1")
    foreach(i RANGE 1 ${n} 2)
        math(EXPR j "${i} + 1")
        string(FIND "${t}" "${ARGV${i}}" en)
        if(en EQUAL -1)
            message(FATAL_ERROR "Idioma: no se encuentra en ${archivo}: ${ARGV${i}}")
        endif()
        string(REPLACE "${ARGV${i}}" "${ARGV${j}}" t "${t}")
    endforeach()
    file(WRITE "${archivo}" "${t}")
endfunction()

idioma_cambia("${_g}/juce_graphics.cpp" "#include \"colour/juce_Colour.cpp\"" "#include \"fonts/juce_Idioma.cpp\"\n#include \"colour/juce_Colour.cpp\"")
idioma_cambia("${_g}/fonts/juce_GlyphArrangement.h"
    "namespace juce\n{" "#include \"juce_Idioma.h\"\nnamespace juce\n{"
    "    static float getStringWidth (const Font& font, StringRef text)\n    {\n        return getStringBounds (font, text).getWidth();\n    }"
    "    static float getStringWidth (const Font& font, StringRef text)\n    {\n        return getStringBounds (font, Idioma::traducir (String (text))).getWidth();\n    }\n    static float anchoTal (const Font& font, StringRef text) { return getStringBounds (font, text).getWidth(); }")
set(_y "    const String text (Idioma::traducir (original));\n")
idioma_cambia("${_g}/contexts/juce_GraphicsContext.cpp"
    "drawSingleLineText (const String& text, const int startX, const int baselineY,\n                                   Justification justification) const\n{\n" "drawSingleLineText (const String& original, const int startX, const int baselineY,\n                                   Justification justification) const\n{\n${_y}"
    "drawMultiLineText (const String& text, const int startX,\n                                  const int baselineY, const int maximumLineWidth,\n                                  Justification justification, const float leading) const\n{\n" "drawMultiLineText (const String& original, const int startX,\n                                  const int baselineY, const int maximumLineWidth,\n                                  Justification justification, const float leading) const\n{\n${_y}"
    "drawText (const String& text, Rectangle<float> area,\n                         Justification justificationType, bool useEllipsesIfTooBig) const\n{\n" "drawText (const String& original, Rectangle<float> area,\n                         Justification justificationType, bool useEllipsesIfTooBig) const\n{\n${_y}"
    "drawFittedText (const String& text, Rectangle<int> area,\n                               Justification justification,\n                               const int maximumNumberOfLines,\n                               const float minimumHorizontalScale) const\n{\n" "drawFittedText (const String& original, Rectangle<int> area,\n                               Justification justification,\n                               const int maximumNumberOfLines,\n                               const float minimumHorizontalScale) const\n{\n${_y}")
set(_y "    const String textToAppend (Idioma::traducir (original));\n")
idioma_cambia("${_g}/fonts/juce_AttributedString.cpp"
    "setText (const String& newText)\n{\n" "setText (const String& original)\n{\n    const String newText (Idioma::traducir (original));\n"
    "append (const String& textToAppend)\n{\n" "append (const String& original)\n{\n${_y}"
    "append (const String& textToAppend, const Font& font)\n{\n" "append (const String& original, const Font& font)\n{\n${_y}"
    "append (const String& textToAppend, Colour colour)\n{\n" "append (const String& original, Colour colour)\n{\n${_y}"
    "append (const String& textToAppend, const Font& font, Colour colour)\n{\n" "append (const String& original, const Font& font, Colour colour)\n{\n${_y}")
# Lo que escribe el usuario no se traduce
idioma_cambia("${_m}/juce_gui_basics/widgets/juce_TextEditor.cpp" "GlyphArrangement::getStringWidth (" "/* Idioma:: no */ GlyphArrangement::anchoTal (")
idioma_cambia("${_m}/juce_gui_basics/filebrowser/juce_FileChooser.cpp" "title (chooserBoxTitle)," "title (Idioma::traducir (chooserBoxTitle))," "startingFile (currentFileOrDirectory)," "startingFile (Idioma::archivo (currentFileOrDirectory)),")
# Los nombres que ve el DAW
idioma_cambia("${_m}/juce_audio_plugin_client/juce_audio_plugin_client_VST3.cpp"
    "(info.title, param.getName (128))" "(info.title, juce::Idioma::nombre (param.getName (128)))"
    "(info.shortTitle, param.getName (8))" "(info.shortTitle, juce::Idioma::nombre (param.getName (128)).substring (0, 8))"
    "toString128 (result, param.getCurrentValueAsText())" "toString128 (result, juce::Idioma::nombre (param.getCurrentValueAsText()))"
    "toString128 (result, param.getText ((float) value, 128))" "toString128 (result, juce::Idioma::nombre (param.getText ((float) value, 128)))"
    "audioProcessor->getProgramName ((int) programIndex)" "juce::Idioma::nombre (audioProcessor->getProgramName ((int) programIndex))"
    "toString128 (result, owner.getProgramName (roundToInt (value * info.stepCount)))" "toString128 (result, juce::Idioma::nombre (owner.getProgramName (roundToInt (value * info.stepCount))))"
    "paramValueString == owner.getProgramName (i)" "paramValueString == juce::Idioma::nombre (owner.getProgramName (i))")
