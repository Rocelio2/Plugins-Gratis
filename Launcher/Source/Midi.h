#pragma once
#include "Modelo.h"

// Archivos .mid: abrir los de cualquier programa y guardar los nuestros
namespace olimpo
{
struct ParteMidi { String nombre; bool bateria = false; std::vector<Nota> notas; };
inline std::vector<ParteMidi> leerMidi (const juce::File& f, double& tempo)
{
    std::vector<ParteMidi> r; juce::FileInputStream e (f); juce::MidiFile m; if (! e.openedOk() || ! m.readFrom (e, true) || m.getTimeFormat() == 0) return r;
    const int formato = m.getTimeFormat(); tempo = 0; juce::MidiMessageSequence t; m.findAllTempoEvents (t); if (t.getNumEvents() > 0) tempo = 60.0 / juce::jmax (0.01, t.getEventPointer (0)->message.getTempoSecondsPerQuarterNote());
    // Los que van por cuadros de video se cuentan en segundos
    const double porBeat = formato > 0 ? formato : -(formato >> 8) * (formato & 0xff) * 60.0 / (tempo > 0 ? tempo : 120.0);
    for (int i = 0; i < m.getNumTracks(); ++i)
    {
        const auto* s = m.getTrack (i); String nombre; for (auto* x : *s) if (x->message.isTrackNameEvent()) { nombre = x->message.getTextFromTextMetaEvent().trim(); break; }
        for (int c = 1; c <= 16; ++c)
        {
            ParteMidi p; p.bateria = c == 10; p.nombre = nombre.isNotEmpty() ? nombre.substring (0, 40) : p.bateria ? tx ("Batería") : "MIDI " + String (r.size() + 1);
            for (auto* x : *s) if (x->message.isNoteOn() && x->message.getChannel() == c) { const double a = x->message.getTimeStamp() / porBeat, z = x->noteOffObject != nullptr ? x->noteOffObject->message.getTimeStamp() / porBeat : a + 0.25; if (a >= 0 && a < 100000) p.notas.push_back ({ a, juce::jmax (0.03, z - a), x->message.getNoteNumber(), juce::jmax (0.02f, x->message.getFloatVelocity()) }); }
            if (! p.notas.empty()) r.push_back (std::move (p));
        }
    }
    return r;
}
// Los golpes de una bateria MIDI normal, llevados a los ocho sonidos de Hefesto
inline int golpeHefesto (int n)
{
    static const std::map<int, int> m { { 35, 0 }, { 36, 0 }, { 37, 1 }, { 38, 1 }, { 40, 1 }, { 39, 2 }, { 42, 3 }, { 44, 3 }, { 51, 3 }, { 53, 3 }, { 59, 3 }, { 46, 4 }, { 49, 4 }, { 52, 4 }, { 55, 4 }, { 57, 4 } }; const auto i = m.find (n); return 36 + (i != m.end() ? i->second : 5);
}
inline bool escribirMidi (const juce::File& f, const Cancion& c, const PistaPtr& una)
{
    juce::MidiFile m; m.setTicksPerQuarterNote (960); juce::MidiMessageSequence t; t.addEvent (juce::MidiMessage::tempoMetaEvent ((int) (60000000.0 / c.tempo)), 0); t.addEvent (juce::MidiMessage::timeSignatureMetaEvent (c.compas.num, c.compas.den), 0); m.addTrack (t); int canal = 0, hay = 0;
    for (auto& p : c.pistas)
    {
        if (p->audio || p->automatica || (una != nullptr && p != una)) continue; juce::MidiMessageSequence s; s.addEvent (juce::MidiMessage::textMetaEvent (3, p->nombre), 0); int n = 0; if (++canal == 10) ++canal; const int ch = (canal - 1) % 16 + 1;
        for (auto& k : p->clips) for (auto& o : k.notas) if (o.inicio >= 0 && o.inicio < k.largo) { const double a = (k.inicio + o.inicio) * 960, z = (k.inicio + juce::jmin (k.largo, o.inicio + o.largo)) * 960; s.addEvent (juce::MidiMessage::noteOn (ch, o.tono, o.vel), a); s.addEvent (juce::MidiMessage::noteOff (ch, o.tono), juce::jmax (a + 1, z)); ++n; }
        if (n == 0) continue; hay += n; s.sort(); s.updateMatchedPairs(); m.addTrack (s);
    }
    if (hay == 0) return false; f.getParentDirectory().createDirectory(); juce::TemporaryFile tmp (f); { juce::FileOutputStream o (tmp.getFile()); if (! o.openedOk() || ! m.writeTo (o)) return false; } return tmp.overwriteTargetFileWithTemporary();
}
}
