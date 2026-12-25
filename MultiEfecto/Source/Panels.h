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

// Escucha la cancion, cuenta lo que oyo y propone tres masterizaciones
class SongPanel : public Overlay
{
public:
    std::function<void()> onApply;
    juce::TextButton options[3], again;
    juce::ComboBox genre;

    explicit SongPanel (ReverbProcessor& p) : Overlay (780, 430), processor (p)
    {
        title = utf8 ("Analizar canción");
        for (int i = 0; i < 3; ++i)
        {
            options[i].onClick = [this, i] { apply (i); };
            addChildComponent (options[i]);
        }
        again.setButtonText ("Escuchar otra vez");
        again.onClick = [this] { listen(); };
        addChildComponent (again);
        genre.addItem (utf8 ("Calcular el género"), 1);
        for (size_t i = 0; i < getGenres().size(); ++i) genre.addItem (utf8 (getGenres()[i].name), (int) i + 2);
        genre.setSelectedId (1, juce::dontSendNotification);
        genre.onChange = [this] { advise(); };
        addAndMakeVisible (genre);
    }
    void open() { setVisible (true); toFront (false); if (! done) listen(); }
    void listen()
    {
        done = false;
        processor.listener().start();
        show();
    }
    void dismiss() override
    {
        if (! done) processor.listener().stop();
        setVisible (false);
    }
    void refresh()
    {
        if (! isVisible() || done) return;
        if (processor.listener().ready())
        {
            traits = analyseSong (processor.listener().data());
            done = true;
            advise();
        }
        repaint();
    }
    bool finished() const { return done; }
    const SongTraits& result() const { return traits; }
    Advice advice (int i) const { return advices[(size_t) i]; }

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
            const float at = processor.listener().progress();
            g.drawFittedText (utf8 ("Dale a reproducir en tu programa, en la parte más fuerte de la canción (por ejemplo, el coro). Escucho 16 segundos y te propongo tres masterizaciones."),
                              r.removeFromTop (44), juce::Justification::topLeft, 2);
            r.removeFromTop (22);
            const auto bar = r.removeFromTop (16).toFloat();
            g.setColour (col::ink);
            g.fillRoundedRectangle (bar, 5.f);
            g.setColour (juce::Colour (0xff3f9c86));
            if (at > 0.f) g.fillRoundedRectangle (bar.withWidth (juce::jmax (10.f, bar.getWidth() * at)), 5.f);
            g.setColour (col::faint);
            g.setFont (juce::FontOptions (13.f));
            g.drawText (utf8 (at > 0.f ? "Escuchando..." : "Esperando a que suene la canción..."), r.removeFromTop (28), juce::Justification::centredLeft);
            return;
        }
        auto left = r.removeFromLeft (300);
        const auto lines = describe();
        for (int i = 0; i < lines.size(); ++i)
        {
            auto row = left.removeFromTop (31);
            g.setFont (juce::FontOptions (14.f));
            g.setColour (col::faint);
            g.drawText (lines.getName (i), row.removeFromLeft (120), juce::Justification::centredLeft);
            g.setColour (col::cream);
            g.setFont (juce::FontOptions (15.f, juce::Font::bold));
            g.drawFittedText (lines.getValue (i), row, juce::Justification::centredLeft, 1, 0.7f);
        }
        g.setFont (juce::FontOptions (13.f));
        for (int i = 0; i < 3; ++i)
        {
            const auto b = options[i].getBounds();
            g.setColour (col::faint);
            g.drawFittedText (utf8 (kCharacterInfo[advices[(size_t) i].character].help), b.withY (b.getBottom() + 2).withHeight (18).reduced (4, 0), juce::Justification::centredLeft, 1, 0.8f);
        }
        g.drawFittedText (utf8 ("Es una orientación: si el género no acierta, elígelo arriba. El empuje se ajusta al volumen de tu canción."),
                          box().reduced (24, 0).withTrimmedTop (376).withHeight (36).withTrimmedRight (190), juce::Justification::centredLeft, 2);
    }
    void resized() override
    {
        Overlay::resized();
        auto r = box().reduced (24, 0);
        genre.setBounds (r.withTrimmedTop (62).withHeight (28).withTrimmedLeft (120).withWidth (240));
        again.setBounds (r.withTrimmedTop (378).withHeight (32).removeFromRight (170));
        auto right = r.withTrimmedTop (106).withTrimmedLeft (320);
        for (auto& o : options) { o.setBounds (right.removeFromTop (44)); right.removeFromTop (40); }
    }

private:
    struct Lines
    {
        juce::StringArray names, values;
        void add (const juce::String& n, const juce::String& v) { names.add (n); values.add (v); }
        int size() const { return names.size(); }
        juce::String getName (int i) const { return names[i]; }
        juce::String getValue (int i) const { return values[i]; }
    };
    Lines describe() const
    {
        const auto& g = getGenres()[(size_t) advices[0].genre];
        const auto c = characterOf (traits, g);
        Lines l;
        l.add (utf8 ("Se parece a"), utf8 (g.name));
        l.add ("Tempo", traits.bpm > 0.f ? "unos " + juce::String (juce::roundToInt (traits.bpm)) + " BPM" : juce::String ("sin pulso claro"));
        l.add (utf8 ("Energía"), utf8 (traits.onsets >= 5.5f ? "movida" : traits.onsets <= 2.2f ? "tranquila" : "media"));
        l.add ("Bajo", utf8 (c[chBass] > 1.f ? "destaca" : c[chBass] < -1.f ? "poco para el género" : "normal para el género"));
        l.add ("Agudos", utf8 (c[chBright] > 1.f ? "muchos para el género" : c[chDull] > 1.f ? "pocos para el género" : "normales para el género"));
        l.add (utf8 ("Voz o melodía"), utf8 (c[chVoice] > 1.f ? "al frente" : "integrada en la mezcla"));
        l.add ("Volumen", juce::String (traits.loudness, 1) + " LUFS");
        return l;
    }
    void advise()
    {
        if (! done) return;
        advices = adviseMaster (traits, genre.getSelectedId() - 2);
        show();
    }
    void show()
    {
        for (int i = 0; i < 3; ++i)
        {
            options[i].setVisible (done);
            options[i].setButtonText ((i == 0 ? utf8 ("Recomendada: ") : juce::String()) + ReverbProcessor::genreName (advices[(size_t) i].genre, advices[(size_t) i].character));
            options[i].setToggleState (i == 0, juce::dontSendNotification);
        }
        options[0].setColour (juce::TextButton::buttonOnColourId, juce::Colour (0xff3f9c86));
        again.setVisible (done);
        repaint();
    }
    void apply (int i)
    {
        processor.applyGenre (advices[(size_t) i].genre, advices[(size_t) i].character, traits.loudness);
        dismiss();
        if (onApply) onApply();
    }
    ReverbProcessor& processor;
    SongTraits traits;
    std::array<Advice, 3> advices { Advice { 0, 0 }, Advice { 0, 0 }, Advice { 0, 0 } };
    bool done = false;
};
