#include "SoundFont.h"
#include "../../Hefesto/Source/Editor.h"
#ifdef _MSC_VER
 #pragma warning (push, 0)
#endif
#define TSF_IMPLEMENTATION
#define TSF_STATIC
#include "../terceros/tsf.h"
#ifdef _MSC_VER
 #pragma warning (pop)
#endif

namespace olimpo
{
static std::vector<SoundFont*>& abiertos() { static std::vector<SoundFont*> v; return v; } // solo en el hilo de la ventana
SoundFont::SoundFont() : AudioProcessor (BusesProperties().withOutput ("Salida", juce::AudioChannelSet::stereo(), true)) { abiertos().push_back (this); }
SoundFont::~SoundFont() { auto& v = abiertos(); v.erase (std::remove (v.begin(), v.end(), this), v.end()); if (f != nullptr) tsf_close (f); }

bool SoundFont::cargar (const juce::File& a, juce::String& error)
{
    tsf* n = nullptr; for (auto* o : abiertos()) if (o != this && o->f != nullptr && o->archivo == a) { n = tsf_copy (o->f); break; } // el mismo archivo no ocupa memoria dos veces
    if (n == nullptr)
    {
        const auto t = a.getSize(); if (t > 1500LL << 20) { error = juce::String::fromUTF8 ("Ese SoundFont pesa más de 1,5 GB: es demasiado grande."); return false; }
        juce::FileInputStream e (a); char cab[12] {}; if (! e.openedOk() || e.read (cab, 12) != 12 || std::memcmp (cab, "RIFF", 4) != 0 || std::memcmp (cab + 8, "sfbk", 4) != 0) { error = a.getFileName() + " no es un SoundFont .sf2."; return false; }
        e.setPosition (0); tsf_stream s; s.data = &e; s.read = [] (void* d, void* p, unsigned int c) -> int { return static_cast<juce::FileInputStream*> (d)->read (p, (int) c); };
        s.skip = [] (void* d, unsigned int c) -> int { auto* x = static_cast<juce::FileInputStream*> (d); return x->setPosition (x->getPosition() + (juce::int64) c) ? 1 : 0; }; n = tsf_load (&s);
    }
    if (n == nullptr || tsf_get_presetcount (n) < 1) { if (n != nullptr) tsf_close (n); error = "No se pudo leer " + a.getFileName() + juce::String::fromUTF8 (". Puede estar dañado."); return false; }
    const juce::ScopedLock l (getCallbackLock()); if (f != nullptr) tsf_close (f); f = n; archivo = a; lista.clear(); puesto = -1;
    for (int i = 0; i < tsf_get_presetcount (f); ++i) { const auto& p = f->presets[i]; lista.push_back ({ juce::String::fromUTF8 (p.presetName, (int) strnlen (p.presetName, sizeof (p.presetName))).trim(), p.bank, p.preset }); }
    elegido = 0; for (int i = 0; i < (int) lista.size(); ++i) if (lista[(size_t) i].banco == 0 && lista[(size_t) i].numero == 0) elegido = i; medir(); return true;
}
void SoundFont::medir() { if (f == nullptr) return; tsf_set_output (f, TSF_STEREO_UNWEAVED, (int) sr, 0.f); tsf_set_max_voices (f, 128); tsf_channel_set_presetindex (f, 0, elegido.load()); puesto = elegido.load(); }
juce::StringArray SoundFont::sonidos() const { juce::StringArray s; for (auto& x : lista) s.add (x.nombre.isEmpty() ? "Sonido " + juce::String (x.numero + 1) : x.nombre); return s; }
void SoundFont::elegir (int i) { if (i < 0 || i >= (int) lista.size()) return; if (i != elegido.load()) for (auto& x : adsr) x = -1.f; elegido = i; }
// De 0 a 1 en segundos: de un milisegundo a diez segundos
static float aSegundos (float v) { return 0.001f * std::pow (10000.f, v); } static float deSegundos (float s) { return juce::jlimit (0.f, 1.f, std::log (juce::jmax (0.001f, s) / 0.001f) / std::log (10000.f)); }
float SoundFont::envolvente (int i) const
{
    if (const float v = adsr[(size_t) i].load(); v >= 0) return v; const int q = elegido.load(); if (f == nullptr || q < 0 || q >= f->presetNum || f->presets[q].regionNum < 1) return 0; const auto& e = f->presets[q].regions[0].ampenv; return i == 2 ? juce::jlimit (0.f, 1.f, e.sustain) : deSegundos (i == 0 ? e.attack : i == 1 ? e.decay : e.release);
}
juce::String SoundFont::textoEnvolvente (int i) const { const float v = envolvente (i); if (i == 2) return juce::String (juce::roundToInt (v * 100)) + " %"; const float s = aSegundos (v); return s < 1 ? juce::String (juce::roundToInt (s * 1000)) + " ms" : juce::String (s, 2) + " s"; }
bool SoundFont::bateria() const { const auto i = (size_t) elegido.load(); return i < lista.size() && lista[i].banco == 128; }

void SoundFont::prepareToPlay (double s, int n) { const juce::ScopedLock l (getCallbackLock()); sr = s; mezcla.setSize (1, juce::jmax (64, n) * 2); medir(); }
void SoundFont::reset() { const juce::ScopedLock l (getCallbackLock()); if (f != nullptr) tsf_channel_sounds_off_all (f, 0); }
void SoundFont::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals sd; b.clear(); const int n = b.getNumSamples(), bloque = mezcla.getNumSamples() / 2; if (f == nullptr || bloque < 1 || b.getNumChannels() < 2) return;
    if (const int q = elegido.load(), o = octava.load(); q != puesto || o != octavaPuesta) { tsf_channel_note_off_all (f, 0); tsf_channel_set_presetindex (f, 0, q); puesto = q; octavaPuesta = o; }
    auto suena = [&] (int a, int z)
    {
        while (a < z) { const int c = juce::jmin (bloque, z - a); auto* m = mezcla.getWritePointer (0); tsf_render_float (f, m, c, 0); b.copyFrom (0, a, m, c); b.copyFrom (1, a, m + c, c); a += c; }
    };
    int hecho = 0; for (const auto e : midi)
    {
        const int t = juce::jlimit (hecho, n, e.samplePosition); suena (hecho, t); hecho = t; const auto m = e.getMessage(); const int nota = m.isNoteOnOrOff() ? juce::jlimit (0, 127, m.getNoteNumber() + 12 * octavaPuesta) : 0;
        if (m.isNoteOn())
        {
            const auto cual = f->voicePlayIndex; tsf_channel_note_on (f, 0, nota, m.getFloatVelocity()); bool propio = false; for (auto& x : adsr) propio = propio || x.load() >= 0;
            if (propio) for (int i = 0; i < f->voiceNum; ++i) if (auto& v = f->voices[i]; v.playingPreset != -1 && v.playIndex == cual && v.region != nullptr) { auto en = v.region->ampenv; if (const float x = adsr[0].load(); x >= 0) en.attack = aSegundos (x); if (const float x = adsr[1].load(); x >= 0) en.decay = aSegundos (x); if (const float x = adsr[2].load(); x >= 0) en.sustain = x; if (const float x = adsr[3].load(); x >= 0) en.release = aSegundos (x); tsf_voice_envelope_setup (&v.ampenv, &en, nota, juce::jlimit (1, 127, (int) m.getVelocity()), TSF_TRUE, f->outSampleRate); }
        }
        else if (m.isNoteOff()) tsf_channel_note_off (f, 0, nota); else if (m.isPitchWheel()) tsf_channel_set_pitchwheel (f, 0, m.getPitchWheelValue());
        else if (m.isAllNotesOff() || m.isAllSoundOff()) tsf_channel_note_off_all (f, 0); else if (m.isController() && m.getControllerNumber() != 0 && m.getControllerNumber() != 32) tsf_channel_midi_control (f, 0, m.getControllerNumber(), m.getControllerValue());
    }
    suena (hecho, n); b.applyGain (juce::Decibels::decibelsToGain (volumen.load(), -59.f)); midi.clear();
}
void SoundFont::getStateInformation (juce::MemoryBlock& d)
{
    juce::ValueTree v ("SoundFont"); const auto i = (size_t) elegido.load(); if (i < lista.size()) { v.setProperty ("banco", lista[i].banco, nullptr); v.setProperty ("numero", lista[i].numero, nullptr); } v.setProperty ("volumen", volumen.load(), nullptr); v.setProperty ("octava", octava.load(), nullptr); for (int k = 0; k < 4; ++k) if (adsr[(size_t) k].load() >= 0) v.setProperty ("adsr" + juce::String (k), adsr[(size_t) k].load(), nullptr); juce::MemoryOutputStream o (d, false); v.writeToStream (o);
}
void SoundFont::setStateInformation (const void* x, int n)
{
    const auto v = juce::ValueTree::readFromData (x, (size_t) n); if (! v.hasType ("SoundFont")) return; for (int i = 0; i < (int) lista.size(); ++i) if (lista[(size_t) i].banco == (int) v["banco"] && lista[(size_t) i].numero == (int) v["numero"]) elegido = i;
    volumen = juce::jlimit (-60.f, 12.f, (float) v["volumen"]); octava = juce::jlimit (-3, 3, (int) v["octava"]); for (int k = 0; k < 4; ++k) adsr[(size_t) k] = juce::jlimit (-1.f, 1.f, (float) v.getProperty ("adsr" + juce::String (k), -1.f));
}

// Ventana: la lista de sonidos del archivo, volumen y octava
class VentanaSf : public juce::AudioProcessorEditor, private juce::ListBoxModel
{
public:
    explicit VentanaSf (SoundFont& x) : AudioProcessorEditor (x), p (x), nombres (x.sonidos())
    {
        setLookAndFeel (&aspecto); lista.setModel (this); lista.setRowHeight (26); lista.setColour (juce::ListBox::backgroundColourId, hefesto::col::panel); addAndMakeVisible (lista);
        buscar.setTextToShowWhenEmpty ("Buscar un sonido", hefesto::col::tenue); buscar.onTextChange = [this] { filtrar(); }; addAndMakeVisible (buscar);
        auto pon = [this] (juce::Slider& s, double a, double z, double paso, double v) { s.setSliderStyle (juce::Slider::LinearBar); s.setRange (a, z, paso); s.setValue (v, juce::dontSendNotification); s.setDoubleClickReturnValue (true, 0); s.setColour (juce::Slider::trackColourId, juce::Colour (0xff3f9c86)); addAndMakeVisible (s); };
        pon (vol, -40, 12, 0.1, p.volumen.load()); vol.textFromValueFunction = [] (double v) { return "Volumen " + juce::String (v, 1) + " dB"; }; vol.updateText(); vol.onValueChange = [this] { p.volumen = (float) vol.getValue(); };
        pon (oct, -3, 3, 1, p.octava.load()); oct.textFromValueFunction = [] (double v) { return "Octava " + juce::String ((int) v); }; oct.updateText(); oct.onValueChange = [this] { p.octava = (int) oct.getValue(); }; filtrar(); setSize (420, 480);
    }
    ~VentanaSf() override { lista.setModel (nullptr); setLookAndFeel (nullptr); }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (hefesto::col::fondo); g.setColour (hefesto::col::crema); g.fillRect (0, 0, getWidth(), 44); g.setColour (hefesto::col::tinta); g.setFont (juce::FontOptions (17.f, juce::Font::bold)); g.drawFittedText (p.archivo.getFileNameWithoutExtension(), 14, 0, getWidth() - 28, 44, juce::Justification::centredLeft, 1);
    }
    void resized() override { auto r = getLocalBounds().withTrimmedTop (44).reduced (10); buscar.setBounds (r.removeFromTop (28)); r.removeFromTop (8); auto b = r.removeFromBottom (28); vol.setBounds (b.removeFromLeft (b.getWidth() / 2 - 4)); b.removeFromLeft (8); oct.setBounds (b); r.removeFromBottom (8); lista.setBounds (r); }
private:
    void filtrar() { filas.clear(); for (int i = 0; i < nombres.size(); ++i) if (buscar.isEmpty() || nombres[i].containsIgnoreCase (buscar.getText())) filas.push_back (i); lista.updateContent(); for (int k = 0; k < (int) filas.size(); ++k) if (filas[(size_t) k] == p.sonido()) lista.selectRow (k); lista.repaint(); }
    int getNumRows() override { return (int) filas.size(); }
    void paintListBoxItem (int i, juce::Graphics& g, int w, int h, bool el) override { if (i < 0 || i >= (int) filas.size()) return; if (el) { g.setColour (hefesto::col::crema); g.fillRoundedRectangle (3.f, 1.f, (float) w - 6.f, (float) h - 2.f, 4.f); } g.setColour (el ? hefesto::col::tinta : hefesto::col::crema); g.setFont (juce::FontOptions (14.f)); g.drawFittedText (nombres[filas[(size_t) i]], 14, 0, w - 28, h, juce::Justification::centredLeft, 1); }
    void selectedRowsChanged (int i) override { if (i >= 0 && i < (int) filas.size()) p.elegir (filas[(size_t) i]); }
    SoundFont& p; juce::StringArray nombres; std::vector<int> filas; hefesto::Aspecto aspecto; juce::ListBox lista; juce::TextEditor buscar; juce::Slider vol, oct;
};
juce::AudioProcessorEditor* SoundFont::createEditor() { return new VentanaSf (*this); }
}
