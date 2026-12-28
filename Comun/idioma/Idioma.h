#pragma once
// Ingles o español. Dentro todo se llama en español, para que los proyectos guardados no dependan del idioma: se traduce al dibujar.
// idioma.cmake lo mete dentro de JUCE, y las frases estan en en.txt
namespace juce
{
struct Idioma
{
    static bool ingles();                                    // el elegido por el usuario; si no eligio, ingles
    static void poner (bool espanol);                        // lo guarda para todos los plugins
    static void deFabrica (bool espanol);                    // si el usuario no eligio. Vale para los plugins que se abran en este programa
    static String traducir (const String&);                  // segun el idioma puesto
    static String enIngles (const String&);                  // siempre: sirve para buscar en los dos idiomas
    static String nombre (const String&);                    // de parametros y sonidos, para el DAW
    static void nombresFijos (bool);                         // mientras Olimpo abre un instrumento, sus nombres llegan sin traducir
    static File archivo (const File&);                       // el nombre propuesto al guardar
    static File ajuste();
};
}
