#pragma once
// Cuadros que se abren encima de la ventana: ponerle nombre a un preset y analizar la cancion.
#include "Look.h"

// Fondo oscuro que cubre todo, con un cuadro en el centro
class Overlay : public juce::Component
{
public:
    Overlay (int w, int h) : width (w), height (h) { addAndMakeVisible (close); close.setButtonText ("X"); close.onClick = [this] { dismiss(); }; }
    virtual void dismiss() { setVisible (false); }
    juce::Rectangle<int> box() const { return getLocalBounds().withSizeKeepingCentre (width, height); }
    void paint (juce::Graphics& g) override
    {
        g.fillAll (juce::Colours::black.withAlpha (0.6f));
        const auto r = box().toFloat();
        g.setColour (col::panel);
        g.fillRoundedRectangle (r, 10.f);
        g.setColour (col::cream.withAlpha (0.35f));
        g.drawRoundedRectangle (r, 10.f, 1.5f);
        g.setColour (col::cream);
        g.setFont (juce::FontOptions (20.f, juce::Font::bold));
        g.drawText (title, box().reduced (24, 0).withTrimmedTop (18).withHeight (26), juce::Justification::centredLeft);
    }
    void resized() override { close.setBounds (box().getRight() - 46, box().getY() + 16, 30, 28); }
    void mouseDown (const juce::MouseEvent& e) override { if (! box().contains (e.getPosition())) dismiss(); }

protected:
    juce::String title;
    juce::TextButton close;

private:
    const int width, height;
};

class NamePrompt : public Overlay
{
public:
    std::function<bool (const juce::String&)> onSave;
    std::function<bool (const juce::String&)> exists;
    juce::TextEditor name;
    juce::TextButton save;

    NamePrompt() : Overlay (500, 190)
    {
        name.setFont (juce::FontOptions (17.f));
        name.setIndents (10, 8);
        name.setInputRestrictions (60);
        name.setTextToShowWhenEmpty ("Nombre del preset", col::faint);
        name.onTextChange = [this] { failed = false; update(); };
        name.onReturnKey = [this] { accept(); };
        name.onEscapeKey = [this] { dismiss(); };
        save.onClick = [this] { accept(); };
        addAndMakeVisible (name);
        addAndMakeVisible (save);
    }
    void ask (const juce::String& heading, const juce::String& suggestion, std::function<bool (const juce::String&)> check, std::function<bool (const juce::String&)> action)
    {
        title = heading;
        exists = std::move (check);
        onSave = std::move (action);
        failed = false;
        name.setText (suggestion, false);
        name.selectAll();
        update();
        setVisible (true);
        toFront (false);
        name.grabKeyboardFocus();
    }
    void accept()
    {
        if (UserPresets::cleanName (name.getText()).isEmpty()) return;
        if (onSave != nullptr && onSave (name.getText())) { dismiss(); return; }
        failed = true;
        repaint();
    }
    void paint (juce::Graphics& g) override
    {
        Overlay::paint (g);
        g.setFont (juce::FontOptions (13.f));
        g.setColour (failed ? juce::Colour (0xffff9a7a) : col::faint);
        g.drawText (utf8 (failed ? "No se pudo guardar. Revisa que haya espacio y permiso en Documentos." : replacing ? "Ya tienes uno con ese nombre: se reemplazará." : "Se guarda en Documentos, en la carpeta Multi Efecto."),
                    box().reduced (24, 0).withTrimmedTop (104).withHeight (20), juce::Justification::centredLeft);
    }
    void resized() override
    {
        Overlay::resized();
        auto r = box().reduced (24, 0);
        name.setBounds (r.withTrimmedTop (60).withHeight (38));
        save.setBounds (r.withTrimmedTop (136).withHeight (34).removeFromRight (150));
    }

private:
    void update()
    {
        replacing = exists != nullptr && UserPresets::cleanName (name.getText()).isNotEmpty() && exists (name.getText());
        save.setButtonText (replacing ? "Reemplazar" : "Guardar");
        repaint();
    }
    bool failed = false, replacing = false;
};

// Revisa un archivo de audio completo sin parar la ventana
class SongFileReader : public juce::Thread
{
public:
    explicit SongFileReader (const juce::File& f) : Thread ("Analizar cancion"), file (f) { startThread(); }
    ~SongFileReader() override { stopThread (4000); }
    std::atomic<int> state { 0 }; // 1 listo, 2 no se pudo
    std::atomic<float> done { 0.f };
    SongTraits traits;

    void run() override
    {
        juce::AudioFormatManager formats;
        formats.registerBasicFormats();
        const std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (file));
        if (reader == nullptr || reader->sampleRate < 8000.0 || reader->numChannels < 1) { state = 2; return; }
        SongListener ear;
        ear.prepare ((float) reader->sampleRate);
        ear.start();
        juce::AudioBuffer<float> block (2, 32768);
        for (juce::int64 at = 0; at < reader->lengthInSamples && ear.active(); at += block.getNumSamples())
        {
            if (threadShouldExit()) return;
            const int n = (int) juce::jmin ((juce::int64) block.getNumSamples(), reader->lengthInSamples - at);
            if (! reader->read (&block, 0, n, at, true, true)) { state = 2; return; }
            if (reader->numChannels == 1) block.copyFrom (1, 0, block, 0, 0, n);
            for (int i = 0; i < n; ++i) ear.push (block.getSample (0, i), block.getSample (1, i));
            done = (float) ((double) at / (double) reader->lengthInSamples);
        }
        if (ear.heard() < 500) { state = 2; return; }
        traits = analyseSong (ear.data(), ear.heard());
        state = 1;
    }

private:
    const juce::File file;
};

// Revisa la cancion completa, cuenta lo que encontro y recomienda una masterizacion
class SongPanel : public Overlay
{
public:
    std::function<void()> onApply;
    juce::TextButton use, again, finish, choose;
    juce::ComboBox genre;

    explicit SongPanel (ReverbProcessor& p) : Overlay (760, 400), processor (p)
    {
        title = utf8 ("Analizar canción");
        use.onClick = [this] { apply(); };
        use.setColour (juce::TextButton::buttonColourId, juce::Colour (0xff3f9c86));
        use.setColour (juce::TextButton::textColourOffId, col::cream);
        again.setButtonText ("Analizar otra vez");
        again.onClick = [this] { listen(); };
        finish.setButtonText ("Terminar y recomendar");
        finish.onClick = [this] { conclude(); };
        choose.setButtonText ("Elegir archivo...");
        choose.onClick = [this] { chooseFile(); };
        genre.addItem (utf8 ("Calcular el género"), 1);
        for (size_t i = 0; i < getGenres().size(); ++i) genre.addItem (utf8 (getGenres()[i].name), (int) i + 2);
        genre.setSelectedId (1, juce::dontSendNotification);
        genre.onChange = [this] { if (done) { advised = adviseMaster (traits, genre.getSelectedId() - 2); show(); } };
        for (auto* c : std::initializer_list<juce::Component*> { &use, &again, &finish, &choose, &genre }) addAndMakeVisible (c);
        show();
    }
    void open()
    {
        setVisible (true);
        toFront (false);
        if (! done && reader == nullptr && ! processor.listener().active()) listen();
        show();
    }
    void listen()
    {
        reader.reset();
        done = wrong = false;
        lastHeard = stalled = 0;
        processor.listener().start();
        show();
    }
    void readFile (const juce::File& file)
    {
        processor.listener().stop();
        done = wrong = false;
        reader = std::make_unique<SongFileReader> (file);
        show();
    }
    // Corre siempre, tambien con el cuadro cerrado
    void refresh()
    {
        if (reader != nullptr)
        {
            const int s = reader->state.load();
            if (s == 1) { const auto found = reader->traits; reader.reset(); finishWith (found); }
            else if (s == 2) { reader.reset(); wrong = true; show(); }
        }
        else if (! done && processor.listener().active())
        {
            // Cuando deja de sonar unos 3 segundos, la cancion termino
            const int n = processor.listener().heard();
            stalled = n == lastHeard ? stalled + 1 : 0;
            lastHeard = n;
            finish.setEnabled (n >= kEnough);
            if (n >= kEnough && stalled > 60) conclude();
        }
        else if (! done && processor.listener().heard() >= SongListener::kFrames) conclude();
        if (isVisible() && ! done) repaint();
    }
    juce::String status() const
    {
        if (done || wrong) return utf8 (done ? "Ver análisis" : "Analizar canción");
        if (reader != nullptr) return "Revisando...";
        return processor.listener().active() ? "Escuchando " + clock() : utf8 ("Analizar canción");
    }
    bool finished() const { return done; }
    bool failed() const { return wrong; }
    const SongTraits& result() const { return traits; }
    Advice advice() const { return advised; }

    void paint (juce::Graphics& g) override
    {
        Overlay::paint (g);
        auto r = box().reduced (24, 0).withTrimmedTop (62);
        g.setFont (juce::FontOptions (15.f));
        g.setColour (col::cream);
        g.drawText (utf8 ("Género"), r.withHeight (28), juce::Justification::centredLeft);
        r.removeFromTop (44);
        if (! done)
        {
            if (wrong)
            {
                g.setColour (juce::Colour (0xffff9a7a));
                g.drawFittedText (utf8 ("No pude leer ese archivo, o es demasiado corto. Prueba con otro en WAV, FLAC, OGG o MP3."), r.removeFromTop (44), juce::Justification::topLeft, 2);
                return;
            }
            const bool fromFile = reader != nullptr;
            g.drawFittedText (utf8 (fromFile ? "Revisando la canción completa..." : "Reproduce la canción completa en tu programa, de principio a fin. Cuando termine, o cuando la pares, te recomiendo un preset. Puedes cerrar este cuadro mientras suena."),
                              r.removeFromTop (44), juce::Justification::topLeft, 2);
            r.removeFromTop (16);
            const auto line = r.removeFromTop (34);
            if (fromFile)
            {
                const auto bar = line.withSizeKeepingCentre (line.getWidth(), 16).toFloat();
                g.setColour (col::ink);
                g.fillRoundedRectangle (bar, 5.f);
                g.setColour (juce::Colour (0xff3f9c86));
                g.fillRoundedRectangle (bar.withWidth (juce::jmax (10.f, bar.getWidth() * reader->done.load())), 5.f);
            }
            else
            {
                const bool sounding = lastHeard > 0;
                g.setColour (sounding ? juce::Colour (0xffffe08a) : col::faint);
                g.setFont (juce::FontOptions (sounding ? 26.f : 15.f, juce::Font::bold));
                g.drawText (sounding ? "Escuchando " + clock() : utf8 ("Esperando a que suene la canción..."), line, juce::Justification::centredLeft);
            }
            r.removeFromTop (18);
            g.setColour (col::faint);
            g.setFont (juce::FontOptions (13.f));
            g.drawFittedText (utf8 ("¿Tienes la canción exportada? Elige el archivo y la reviso en segundos. Mejor si está sin masterizar."), r.removeFromTop (20), juce::Justification::centredLeft, 1, 0.8f);
            return;
        }
        auto left = r.removeFromLeft (330);
        for (const auto& line : describe())
        {
            auto row = left.removeFromTop (28);
            g.setFont (juce::FontOptions (14.f));
            g.setColour (col::faint);
            g.drawText (line.first, row.removeFromLeft (120), juce::Justification::centredLeft);
            g.setColour (col::cream);
            g.setFont (juce::FontOptions (15.f, juce::Font::bold));
            g.drawFittedText (line.second, row, juce::Justification::centredLeft, 1, 0.7f);
        }
        auto right = r.withTrimmedLeft (20);
        g.setColour (col::faint);
        g.setFont (juce::FontOptions (14.f));
        g.drawText (utf8 ("Te recomiendo"), right.removeFromTop (24), juce::Justification::centredLeft);
        g.setColour (col::cream);
        g.setFont (juce::FontOptions (22.f, juce::Font::bold));
        g.drawFittedText (utf8 (getGenres()[(size_t) advised.genre].name), right.removeFromTop (30), juce::Justification::centredLeft, 1, 0.7f);
        g.setColour (juce::Colour (0xffffe08a));
        g.drawFittedText (utf8 (kCharacterInfo[advised.character].name), right.removeFromTop (30), juce::Justification::centredLeft, 1, 0.7f);
        g.setColour (col::cream);
        g.setFont (juce::FontOptions (14.f));
        g.drawFittedText (utf8 (kCharacterInfo[advised.character].help), right.removeFromTop (40), juce::Justification::topLeft, 2);
        g.setColour (col::faint);
        g.setFont (juce::FontOptions (13.f));
        g.drawFittedText (utf8 ("El género es una estimación: si no acierta, elígelo arriba y la recomendación cambia."), box().reduced (24, 0).withTrimmedTop (344).withHeight (34).withTrimmedRight (330), juce::Justification::centredLeft, 2);
    }
    void resized() override
    {
        Overlay::resized();
        const auto r = box().reduced (24, 0);
        genre.setBounds (r.withTrimmedTop (62).withHeight (28).withTrimmedLeft (120).withWidth (240));
        use.setBounds (r.withTrimmedTop (262).withHeight (44).withTrimmedLeft (350));
        auto low = r.withTrimmedTop (344).withHeight (34);
        choose.setBounds (low.removeFromRight (150));
        low.removeFromRight (10);
        again.setBounds (low.removeFromRight (150));
        finish.setBounds (r.withTrimmedTop (344).withHeight (34).withWidth (210));
    }

private:
    static constexpr int kEnough = 2000; // 20 segundos
    juce::String clock() const { const int s = processor.listener().heard() / 100; return juce::String (s / 60) + ":" + juce::String (s % 60).paddedLeft ('0', 2); }
    std::vector<std::pair<juce::String, juce::String>> describe() const
    {
        const auto c = characterOf (traits, getGenres()[(size_t) advised.genre]);
        return { { "Tempo", traits.bpm > 0.f ? "unos " + juce::String (juce::roundToInt (traits.bpm)) + " BPM" : juce::String ("sin pulso claro") },
                 { utf8 ("Energía"), utf8 (traits.onsets >= 5.5f ? "movida" : traits.onsets <= 2.2f ? "tranquila" : "media") },
                 { "Bajo", utf8 (c[chBass] > 1.f ? "destaca" : c[chBass] < -1.f ? "poco para el género" : "normal para el género") },
                 { "Agudos", utf8 (c[chBright] > 1.f ? "muchos para el género" : c[chDull] > 1.f ? "pocos para el género" : "normales para el género") },
                 { utf8 ("Voz o melodía"), utf8 (c[chVoice] > 1.f ? "al frente" : "integrada en la mezcla") },
                 { "Volumen", juce::String (traits.loudness, 1) + " LUFS" },
                 { "Entre partes", utf8 (traits.range > 9.f ? "cambia mucho" : traits.range > 4.f ? "cambia un poco" : "pareja") } };
    }
    void conclude() { finishWith (analyseSong (processor.listener().data(), processor.listener().heard())); }
    void finishWith (const SongTraits& found)
    {
        processor.listener().stop();
        traits = found;
        done = true;
        advised = adviseMaster (traits, genre.getSelectedId() - 2);
        show();
    }
    void show()
    {
        use.setButtonText ("Usar este preset");
        use.setVisible (done);
        again.setVisible (done || wrong);
        finish.setVisible (! done && ! wrong && reader == nullptr);
        finish.setEnabled (lastHeard >= kEnough);
        choose.setVisible (reader == nullptr);
        repaint();
    }
    void apply()
    {
        processor.applyGenre (advised.genre, advised.character, drivingLoudness (traits));
        dismiss();
        if (onApply) onApply();
    }
    void chooseFile()
    {
        chooser = std::make_unique<juce::FileChooser> (utf8 ("Elige la canción"), juce::File(), "*.wav;*.aif;*.aiff;*.flac;*.ogg;*.mp3");
        const juce::Component::SafePointer<SongPanel> safe (this);
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [safe] (const juce::FileChooser& c) { if (safe != nullptr && c.getResult().existsAsFile()) safe->readFile (c.getResult()); });
    }
    ReverbProcessor& processor;
    std::unique_ptr<SongFileReader> reader;
    std::unique_ptr<juce::FileChooser> chooser;
    SongTraits traits;
    Advice advised { 0, 0 };
    int lastHeard = 0, stalled = 0;
    bool done = false, wrong = false;
};
