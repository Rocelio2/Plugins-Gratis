#pragma once
#include "Params.h"

// Los presets que crea cada persona: un archivo por preset, para poder guardarlos, pasarlos y añadir los de otros
namespace hermes::mios
{
inline const char* extension() { return ".hermes"; }
inline juce::File& carpeta() { static juce::File f = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Hermes"); return f; }
inline juce::String limpio (const juce::String& n) { return juce::File::createLegalFileName (n.trim()).trimCharactersAtEnd (". ").substring (0, 60); }
inline juce::File archivo (const juce::String& n) { return carpeta().getChildFile (limpio (n) + extension()); }
inline juce::StringArray lista() { juce::StringArray l; for (auto& f : carpeta().findChildFiles (juce::File::findFiles, false, juce::String ("*") + extension())) l.add (f.getFileNameWithoutExtension()); l.sortNatural(); return l; }
// Lo que hay dentro, o vacio si no es un preset de Hermes
inline juce::String leer (const juce::File& f)
{
    if (! f.existsAsFile() || f.getSize() > 65536) return {}; const auto x = juce::parseXML (f); if (x == nullptr || ! x->hasTagName ("HermesPreset")) return {}; const auto v = x->getStringAttribute ("valores");
    for (auto& t : juce::StringArray::fromTokens (v, " ", {})) if (buscarParam (t.upToFirstOccurrenceOf ("=", false, false)) >= 0) return v; return {};
}
inline bool guardar (const juce::String& n, const juce::String& valores) { if (limpio (n).isEmpty() || ! carpeta().createDirectory()) return false; juce::XmlElement x ("HermesPreset"); x.setAttribute ("version", 1); x.setAttribute ("valores", valores); return x.writeTo (archivo (n)); }
// Trae el preset de otra persona. Si ya hay uno con ese nombre, no lo pisa
inline juce::String traer (const juce::File& f)
{
    const auto v = leer (f); if (v.isEmpty()) return {}; const auto n = limpio (f.getFileNameWithoutExtension()); if (f.getParentDirectory() == carpeta()) return n; auto otro = n; for (int i = 2; archivo (otro).existsAsFile() && leer (archivo (otro)) != v; ++i) otro = n + " " + juce::String (i); return guardar (otro, v) ? otro : juce::String();
}
}
