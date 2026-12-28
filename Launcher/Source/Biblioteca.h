#pragma once
#include "../../Comun/Base.h"

namespace olimpo
{
// Todos los sonidos de los instrumentos, ordenados por lo que son y para que musica sirven.
// La lista se compila dentro: se puede mirar entera sin abrir ningun instrumento
enum Clase { cBajo, cTeclas, cPad, cCuerdas, cMetales, cVientos, cSolo, cPulsado, cCampana, cArpegio, cBateria, cEfecto, cVoz, cMio, kClases };
inline const char* clase (int i) { static const char* n[] { "Bajos", "Teclas", "Pads", "Cuerdas", "Metales", "Vientos", "Solos", "Guitarra y arpa", "Campanas", "Arpegios", "Baterías", "Efectos", "Voz", "Tus audios" }; return n[juce::jlimit (0, (int) kClases - 1, i)]; }
enum Estilo { eFunk, eOchentas, eElectronica, eUrbano, eBalada, eRock, eJazz, eCine, eJuego, eLofi, ePop, eTrap, eHouse, eProgresivo, eSynthwave, kEstilos };
inline const char* estilo (int i) { static const char* n[] { "Funk y disco", "Pop de los 80", "Electrónica", "Urbano", "Balada y R&B", "Rock", "Jazz", "Cine y ambiente", "Videojuego", "Lo-fi", "Pop", "Trap", "House", "Progressive house", "Synthwave" }; return n[juce::jlimit (0, (int) kEstilos - 1, i)]; }

struct Timbre
{
    String inst, nombre, familia; int indice = 0, clase = cSolo; unsigned estilos = 0;
    String clave() const { return inst + "/" + nombre; }
};
const std::vector<Timbre>& timbres();
const Timbre* buscarTimbre (const String& inst, const String& nombre);

// Varios instrumentos a la vez, en capas o repartidos por el teclado
struct Combo { struct Parte { const char* inst; const char* nombre; int bajo, alto, sube; float vol, pan; }; const char* nombre; const char* ayuda; int clase; unsigned estilos; std::vector<Parte> partes; float toques[6]; };
const std::vector<Combo>& combos();
}
