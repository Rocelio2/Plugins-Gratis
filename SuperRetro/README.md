# Super Retro

Instrumentos de videojuego por épocas, de los 8 bits a las portátiles de 2004. Es un sintetizador VST3 para Windows especializado en eso: imita cómo generaba el sonido cada tipo de consola.

![Ventana de Super Retro](captura.png)

| Época | Qué imita |
|---|---|
| **Ordenador 82** | Ordenadores domésticos: pulso en movimiento y filtro analógico |
| **Consola 83** | Cartuchos de 8 bits: dos pulsos, bajo en escalera y ruido |
| **Portátil 89** | La portátil gris: pulsos y una onda de 32 puntos de 4 bits |
| **FM 88** | Consolas de 16 bits con FM de cuatro operadores |
| **16 bits 90** | Consolas de 16 bits con muestras y eco |
| **CD 95** | Consolas de CD y 3D, con sala |
| **Portátil 01** | La portátil de 32 bits: metales y cuerdas de 8 bits, con grano |
| **Doble 04** | La portátil de dos pantallas |

- 87 sonidos. Cada uno muestra en la pantalla una pista del tipo de juego al que recuerda: criaturas de bolsillo, plataformas, rol, carreras, terror y más.
- Trucos de la época: acordes en un solo canal, barridos, vibrato que espera, eco hecho con otro canal y volumen de 16 pasos.
- Batería en el teclado desde C2 (el do central es C4).
- **Rejilla** decide cuánto se ensucia el sonido. En cero queda limpio; al subirla aparecen los escalones y los pocos bits del aparato.
- El mando **Época** del panel *Consola* pasa el mismo sonido por otra consola.

## Sobre los derechos de autor

No incluye grabaciones, muestras, melodías ni datos de ningún juego o consola. Todas las ondas se calculan al abrir el plugin y los ajustes son propios. Los nombres y las pistas describen tipos de juego, y el proyecto no tiene relación con ningún fabricante ni estudio.

Eso cubre al plugin. Si con él tocas la melodía de un juego y la publicas, esa melodía sigue teniendo dueño.

## Instalación

1. Descarga [Super Retro 1.0.0](https://github.com/Rocelio2/Plugins-Gratis/releases/download/super-retro-v1.0.0/SuperRetro-1.0.0-Windows.zip) y extrae el ZIP.
2. Copia la carpeta `VST3/Super Retro.vst3` completa a `C:\Program Files\Common Files\VST3`.
3. Vuelve a escanear los plugins en tu DAW.

## Cómo se usa

1. Ponlo como instrumento en una pista MIDI.
2. Elige una **época** arriba. Se carga su primer sonido.
3. Pulsa el nombre del sonido para ver los demás, ordenados por época. La pantalla te dice a qué recuerda cada uno.
4. Cambia la **Fuente** si quieres otro tipo de sonido: pulso, onda, ruido, FM, muestra o batería.
5. Ajusta la **Rejilla**: en cero queda limpio y al subirla suena más a consola.
6. Guarda el tuyo en **Mis sonidos**.

Para que una canción suene a consola de 8 bits:

- Usa pocas pistas: dos melodías con *Pulso*, un bajo con *Onda* y una batería.
- En cada pista toca una sola nota a la vez y pon *Arpegio* en Mayor o Menor en lugar de acordes.
- Pon *Volumen* en 16 pasos y *Segundo canal* en Eco.
- Gira una perilla arrastrando arriba o abajo. Con doble clic vuelve a su valor inicial.

## Compilar

Necesitas CMake 3.22 o posterior, Git y Visual Studio con C++. JUCE se descarga solo.

```
cmake -S SuperRetro -B build -A x64
cmake --build build --config Release
```

Las mediciones de sonido están en `pruebas/medir.cpp`.

## Fuentes

- Portátil de 8 bits: [Pan Docs](https://gbdev.io/pandocs/Audio_details.html).
- Consola de 8 bits: [wiki de NESdev](https://www.nesdev.org/wiki/APU).
- Consola de 16 bits con muestras: [fullsnes](https://problemkaputt.de/fullsnes.htm).
- Portátiles de 32 bits y de dos pantallas: [GBATEK](https://problemkaputt.de/gbatek.htm).
- FM de 16 bits: [YM2612](https://en.wikipedia.org/wiki/Yamaha_YM2612).

Los timbres de los instrumentos y los filtros de salida son aproximaciones propias, no medidas en consolas reales.

## Licencia

[GNU AGPLv3](../LICENSE). Usa [JUCE](https://juce.com), que tiene su propia licencia.
