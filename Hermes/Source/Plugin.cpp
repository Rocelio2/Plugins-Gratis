#include "Editor.h"

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new hermes::Procesador(); }

// El programa de Windows: un solo archivo, sin instalar nada
#if JucePlugin_Build_Standalone && JUCE_USE_CUSTOM_PLUGIN_STANDALONE_APP
#include <juce_audio_plugin_client/Standalone/juce_StandaloneFilterWindow.h>

class Programa : public juce::JUCEApplication
{
public:
    Programa() { juce::PropertiesFile::Options o; o.applicationName = "Hermes"; o.filenameSuffix = ".settings"; o.folderName = "Hermes"; ajustes.setStorageParameters (o); }
    const juce::String getApplicationName() override { return "Hermes"; }
    const juce::String getApplicationVersion() override { return JucePlugin_VersionString; }
    bool moreThanOneInstanceAllowed() override { return true; }
    void initialise (const juce::String&) override
    {
        hermes::esPrograma() = true; // el microfono lo abre Hermes solo cuando grabas o te escuchas
        juce::Array<juce::StandalonePluginHolder::PluginInOuts> canales; canales.add ({ 0, 2 });
        ventana = std::make_unique<juce::StandaloneFilterWindow> ("Hermes", juce::Colour (0xff1b1816), std::make_unique<juce::StandalonePluginHolder> (ajustes.getUserSettings(), false, juce::String(), nullptr, canales, true)); ventana->setVisible (true);
    }
    void shutdown() override { ventana = nullptr; ajustes.saveIfNeeded(); }
    void systemRequestedQuit() override
    {
        if (ventana != nullptr) ventana->pluginHolder->savePluginState(); // la voz abierta vuelve la proxima vez
        if (juce::ModalComponentManager::getInstance()->cancelAllModalComponents()) juce::Timer::callAfterDelay (100, [] { if (auto* a = juce::JUCEApplicationBase::getInstance()) a->systemRequestedQuit(); });
        else quit();
    }
private:
    juce::ApplicationProperties ajustes; std::unique_ptr<juce::StandaloneFilterWindow> ventana;
};
juce::JUCEApplicationBase* juce_CreateApplication();
juce::JUCEApplicationBase* juce_CreateApplication() { return new Programa(); }
#endif
