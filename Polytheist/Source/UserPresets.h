#pragma once
// Presets propios del usuario: un archivo pequeño por preset, en Documentos/Polytheist. Se pueden copiar y compartir.
#include <juce_audio_utils/juce_audio_utils.h>
#include "Mastering.h"

struct UserPresets
{
    enum Kind { chain, master, effect, board };
    static constexpr const char* kExtension = ".mepreset";

    static juce::File& root()
    {
        static juce::File folder = bringOld (juce::File::getSpecialLocation (juce::File::userDocumentsDirectory));
        return folder;
    }
    // Los presets guardados con el nombre anterior del plugin se copian una vez; los originales no se tocan
    static juce::File bringOld (const juce::File& documents)
    {
        const auto now = documents.getChildFile ("Polytheist"), before = documents.getChildFile ("Multi Efecto");
        if (now.exists() || ! before.isDirectory()) return now;
        for (const auto& file : before.findChildFiles (juce::File::findFiles, true, juce::String ("*") + kExtension))
        {
            // Algunos efectos cambiaron de nombre: la carpeta sale de la letra guardada en cada preset
            auto target = now.getChildFile (file.getRelativePathFrom (before));
            if (const auto xml = juce::parseXML (file); xml != nullptr && xml->getStringAttribute ("efecto").isNotEmpty())
                if (const int m = moduleFromLetter ((char) xml->getStringAttribute ("efecto")[0]); m >= 0)
                    target = now.getChildFile ("Efectos").getChildFile (juce::String::fromUTF8 (kModules[m].name)).getChildFile (file.getFileName());
            target.getParentDirectory().createDirectory();
            file.copyFileTo (target);
        }
        return now;
    }
    static juce::File folder (Kind kind, int module)
    {
        if (kind == chain) return root().getChildFile ("Generales");
        if (kind == master) return root().getChildFile (juce::String::fromUTF8 ("Máster"));
        if (kind == board) return root().getChildFile ("Pedalera");
        return root().getChildFile ("Efectos").getChildFile (juce::String::fromUTF8 (kModules[module].name));
    }
    static juce::String cleanName (const juce::String& name)
    { return juce::File::createLegalFileName (name.trim()).trimCharactersAtEnd (". ").substring (0, 60); }
    static juce::File fileFor (Kind kind, int module, const juce::String& name) { return folder (kind, module).getChildFile (cleanName (name) + kExtension); }
    static juce::Array<juce::File> list (Kind kind, int module)
    {
        auto files = folder (kind, module).findChildFiles (juce::File::findFiles, false, juce::String ("*") + kExtension);
        files.sort();
        return files;
    }

    // Que parametros guarda cada clase. El audio del Sampler y sus puntos no viajan en un preset.
    static bool holds (Kind kind, int module, int p)
    {
        const int m = kParams[p].module;
        const bool isMaster = (m >= mMRes && m <= mMLim) || (p >= pOnMRes && p <= pOnMLim);
        if (kind == board) return m == mBoard;
        if (m == mBoard || p == pBoardOn || p == pBoardAfter) return false; // la pedalera tiene sus presets
        if (kind == master) return isMaster;
        if (kind == chain) return ! isMaster && p != pOut && m != mSampler && p != pOnSampler && p != pZGo;
        return m == module && p < pOnReverb && p != pZGo && p != pYRoot && p != pYStart && p != pYEnd && p != pYLStart;
    }
    static const char* tag (Kind kind) { return kind == chain ? "general" : kind == master ? "master" : kind == board ? "pedalera" : "efecto"; }

    static bool write (const juce::File& file, Kind kind, int module, const EffectChain::Values& v, const juce::String& order, std::uint64_t present)
    {
        juce::XmlElement xml ("MultiEfectoPreset");
        xml.setAttribute ("clase", tag (kind));
        if (kind == effect) xml.setAttribute ("efecto", juce::String::charToString ((juce::juce_wchar) kModules[module].letter));
        if (kind == chain) { xml.setAttribute ("orden", order); xml.setAttribute ("puestos", juce::String ((juce::int64) present)); }
        for (int p = 0; p < kNumParams; ++p)
            if (holds (kind, module, p))
            {
                auto* e = xml.createNewChildElement ("valor");
                e->setAttribute ("id", kParams[p].id);
                e->setAttribute ("v", (double) v[(size_t) p]);
            }
        return file.getParentDirectory().createDirectory().wasOk() && xml.writeTo (file);
    }
    // Lo que el archivo no traiga queda en su valor inicial; lo que no se entienda se ignora
    static bool read (const juce::File& file, Kind kind, int module, EffectChain::Values& v, juce::String& order, std::uint64_t& present)
    {
        if (file.getSize() > 1024 * 1024) return false;
        const auto xml = juce::parseXML (file);
        if (xml == nullptr || ! xml->hasTagName ("MultiEfectoPreset") || xml->getStringAttribute ("clase") != tag (kind)) return false;
        if (kind == effect && xml->getStringAttribute ("efecto") != juce::String::charToString ((juce::juce_wchar) kModules[module].letter)) return false;
        v = EffectChain::defaults();
        bool given[kNumParams] {};
        for (auto* e : xml->getChildWithTagNameIterator ("valor"))
        {
            const auto id = e->getStringAttribute ("id");
            const int p = findParam (id.toRawUTF8(), id.getNumBytesAsUTF8());
            const double x = e->getDoubleAttribute ("v", 1.0e30);
            if (p < 0 || ! holds (kind, module, p) || ! std::isfinite (x) || std::abs (x) > 1.0e9) continue;
            v[(size_t) p] = juce::jlimit (kParams[p].min, kParams[p].max, (float) x);
            given[p] = true;
        }
        for (const auto& pair : EffectChain::kMixPairs)
            if (! given[pair.dry]) EffectChain::fillDry (v, pair);
        order = xml->getStringAttribute ("orden");
        present = (std::uint64_t) xml->getStringAttribute ("puestos").getLargeIntValue();
        return true;
    }
};
