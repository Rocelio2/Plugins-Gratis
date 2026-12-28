#include "Coleccion.h"

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new olimpo::Estudio(); }

// La version de Windows. Tambien es la que instala los plugins cuando Windows le da permiso
#if JucePlugin_Build_Standalone && JUCE_USE_CUSTOM_PLUGIN_STANDALONE_APP
#include <juce_audio_plugin_client/Standalone/juce_StandaloneFilterWindow.h>

class Programa : public juce::JUCEApplication
{
public:
    Programa()
    {
        juce::PropertiesFile::Options o; o.applicationName = "Olimpo"; o.filenameSuffix = ".settings"; o.folderName = "Olimpo"; ajustes.setStorageParameters (o);
    }
    static bool esMirar() { const auto a = getCommandLineParameterArray(); return a.size() > 0 && a[0] == "--mirar"; }
    static bool esOrden() { const auto a = getCommandLineParameterArray(); return a.size() > 0 && (a[0] == "--instalar" || a[0] == "--quitar"); }
    const juce::String getApplicationName() override { return "Olimpo"; }
    const juce::String getApplicationVersion() override { return JucePlugin_VersionString; }
    bool moreThanOneInstanceAllowed() override { return true; }
    void initialise (const juce::String&) override
    {
        if (esOrden()) { setApplicationReturnValue (instalador::ejecutar (getCommandLineParameterArray(), instalador::carpetaVst3())); quit(); return; }
        if (esMirar()) { setApplicationReturnValue (olimpo::propios::mirar (getCommandLineParameterArray())); quit(); return; }
        juce::Idioma::deFabrica (juce::SystemStats::getUserLanguage().startsWithIgnoreCase ("es")); // sin elegir otro, el de Windows
        olimpo::propios::raiz() = olimpo::propios::carpeta(); // antes de abrir la cancion anterior, que puede usar plugins de ahi
        auto* t = new juce::LocalisedStrings (juce::String::fromUTF8 ("language: Spanish\n\n\"Output:\" = \"Salida:\"\n\"Input:\" = \"Entrada:\"\n\"Device:\" = \"Aparato:\"\n\"Audio device type:\" = \"Tipo de sonido:\"\n\"Sample rate:\" = \"Frecuencia:\"\n\"Audio buffer size:\" = \"Memoria de audio:\"\n\"Active MIDI inputs:\" = \"Teclados MIDI:\"\n\"MIDI inputs\" = \"Teclados MIDI\"\n\"Test\" = \"Probar\"\n\"Audio/MIDI Settings\" = \"Salida y MIDI\"\n\"Show advanced settings...\" = \"Más opciones...\"\n\"(No MIDI inputs available)\" = \"(Ningún teclado conectado)\"\n\"Active output channels:\" = \"Canales de salida:\"\n\"Options\" = \"Opciones\"\n"), false); juce::LocalisedStrings::setCurrentMappings (t);
        ventana = std::make_unique<juce::StandaloneFilterWindow> ("Olimpo", juce::Colour (0xff1b1816), std::make_unique<juce::StandalonePluginHolder> (ajustes.getUserSettings(), false, juce::String(), nullptr, juce::Array<juce::StandalonePluginHolder::PluginInOuts>(), true));
        ventana->setTitleBarButtonsRequired (juce::DocumentWindow::allButtons, false); ventana->setVisible (true); auto& h = *ventana->pluginHolder; olimpo::sistema.ajustes = [&h] { h.showAudioSettingsDialog(); };
        olimpo::sistema.pantalla = [this]
        {
            auto& d = juce::Desktop::getInstance(); const bool entra = d.getKioskModeComponent() == nullptr; d.setKioskModeComponent (entra ? ventana.get() : nullptr, false);
            for (auto* x : ventana->getChildren()) if (auto* b = dynamic_cast<juce::TextButton*> (x)) b->setVisible (! entra); // el boton de Opciones taparia el nombre
        };
        olimpo::sistema.latenciaSalida = [&h] { auto* d = h.deviceManager.getCurrentAudioDevice(); return d != nullptr && d->getCurrentSampleRate() > 0 ? d->getOutputLatencyInSamples() / d->getCurrentSampleRate() : 0.0; };
    }
    void shutdown() override { olimpo::sistema = {}; if (juce::Desktop::getInstance().getKioskModeComponent() != nullptr) juce::Desktop::getInstance().setKioskModeComponent (nullptr); ventana = nullptr; ajustes.saveIfNeeded(); }
    void systemRequestedQuit() override
    {
        if (ventana != nullptr) { if (auto* e = dynamic_cast<olimpo::Estudio*> (ventana->getAudioProcessor())) e->guardarAlCerrar(); ventana->pluginHolder->savePluginState(); } // la proxima vez se puede seguir donde se dejo
        if (juce::ModalComponentManager::getInstance()->cancelAllModalComponents()) juce::Timer::callAfterDelay (100, [] { if (auto* a = juce::JUCEApplicationBase::getInstance()) a->systemRequestedQuit(); });
        else quit();
    }
private:
    juce::ApplicationProperties ajustes; std::unique_ptr<juce::StandaloneFilterWindow> ventana;
};
juce::JUCEApplicationBase* juce_CreateApplication();
juce::JUCEApplicationBase* juce_CreateApplication() { return new Programa(); }
#endif
