// Programa pequeno que copia o borra plugins en la carpeta VST3. Lo abre Olimpo cuando funciona como plugin dentro de un DAW.
#include "Instalador.h"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <shellapi.h>

int WINAPI WinMain (HINSTANCE, HINSTANCE, LPSTR, int)
{
    int n = 0; auto** a = CommandLineToArgvW (GetCommandLineW(), &n); if (a == nullptr) return instalador::ordenMala;
    juce::StringArray orden; for (int i = 1; i < n; ++i) orden.add (juce::String (a[i])); LocalFree (a);
    return instalador::ejecutar (orden, instalador::carpetaVst3());
}
