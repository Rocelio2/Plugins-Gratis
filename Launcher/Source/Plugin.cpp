#include "Editor.h"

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
    static bool esOrden() { const auto a = getCommandLineParameterArray(); return a.size() > 0 && (a[0] == "--instalar" || a[0] == "--quitar"); }
    const juce::String getApplicationName() override { return "Olimpo"; }
    const juce::String getApplicationVersion() override { return JucePlugin_VersionString; }
    bool moreThanOneInstanceAllowed() override { return true; }
    void initialise (const juce::String&) override
    {
        if (esOrden()) { setApplicationReturnValue (instalador::ejecutar (getCommandLineParameterArray(), instalador::carpetaVst3())); quit(); return; }
        ventana = std::make_unique<juce::StandaloneFilterWindow> ("Olimpo", juce::Colour (0xff1b1816), std::make_unique<juce::StandalonePluginHolder> (ajustes.getUserSettings(), false, juce::String(), nullptr, juce::Array<juce::StandalonePluginHolder::PluginInOuts>(), true));
        ventana->setVisible (true);
    }
    void shutdown() override { ventana = nullptr; ajustes.saveIfNeeded(); }
    void systemRequestedQuit() override
    {
        if (ventana != nullptr) ventana->pluginHolder->savePluginState(); // la cancion abierta vuelve la proxima vez
        if (juce::ModalComponentManager::getInstance()->cancelAllModalComponents()) juce::Timer::callAfterDelay (100, [] { if (auto* a = juce::JUCEApplicationBase::getInstance()) a->systemRequestedQuit(); });
        else quit();
    }
private:
    juce::ApplicationProperties ajustes; std::unique_ptr<juce::StandaloneFilterWindow> ventana;
};
juce::JUCEApplicationBase* juce_CreateApplication();
juce::JUCEApplicationBase* juce_CreateApplication() { return new Programa(); }
#endif
