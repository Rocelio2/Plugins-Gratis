# Retro Loki

*English? [Jump to the English guide](#in-english).*

Instrumentos de videojuego por épocas, de los 8 bits a las portátiles de 2004. Es un sintetizador VST3 para Windows especializado en eso: imita cómo generaba el sonido cada tipo de consola.

![Ventana de Retro Loki](captura.png)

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

- 87 sonidos. Cada uno muestra en la pantalla una pista del tipo de juego al que recuerda: criaturas, plataformas, rol, carreras, terror y más.
- Trucos de la época: acordes en un solo canal, barridos, vibrato que espera, eco hecho con otro canal y volumen de 16 pasos.
- Batería en el teclado desde C2 (el do central es C4).
- **Rejilla** decide cuánto se ensucia el sonido. En cero queda limpio; al subirla aparecen los escalones y los pocos bits del aparato.
- El mando **Época** del panel *Consola* pasa el mismo sonido por otra consola.

## Sobre los derechos de autor

No incluye grabaciones, muestras, melodías ni datos de ningún juego o consola. Todas las ondas se calculan al abrir el plugin y los ajustes son propios. Los nombres y las pistas describen tipos de juego, y el proyecto no tiene relación con ningún fabricante ni estudio.

Eso cubre al plugin. Si con él tocas la melodía de un juego y la publicas, esa melodía sigue teniendo dueño.

## Instalación

1. Descarga [Retro Loki 1.4.0](../../../releases/download/retro-loki-v1.4.0/RetroLoki-1.4.0-Windows.zip) y extrae el ZIP.
2. Copia la carpeta `VST3/Retro Loki.vst3` completa a `C:\Program Files\Common Files\VST3`.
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

## Piano roll

Abajo está la barra del piano roll, dentro del propio plugin:

1. Pulsa **Piano roll** y escribe tus notas, o elige un ritmo de la lista y cámbialo. También puedes tocar con las teclas **A S D F G H J K L** y grabar lo que toques.
2. El tempo y el compás los pone tu DAW. Si no, escríbelos tú.
3. Pulsa **Congelar** y arrastra **Audio** a una pista de tu DAW. **Notas** arrastra el MIDI.

Tiene arpegiador con 26 formas, cambios de fuerza al azar, escalas, y divisiones con tresillos. Un arpegio ya hecho se puede cambiar por otro o volver a sus acordes cuando quieras.

## Idioma

El plugin se abre en inglés. Para verlo en español, pulsa **ES** abajo, en la barra del piano roll. El cambio vale para todos los plugins de Olimpo de tu ordenador.

## Compilar

Necesitas CMake 3.22 o posterior, Git y Visual Studio con C++. JUCE se descarga solo.

```
cmake -S RetroLoki -B build -A x64
cmake --build build --config Release
```

Las mediciones de sonido están en `pruebas/medir.cpp`.

## Fuentes

El funcionamiento de los chips de sonido sale de documentación técnica pública hecha por aficionados.

Los timbres de los instrumentos y los filtros de salida son aproximaciones propias, no medidas en consolas reales.

## In English

Retro Loki plays video game sounds by era, from 8-bit computers and consoles to the handhelds of 2004. It has 87 sounds, plus drums on the keyboard from C2.

It contains no recordings, samples, melodies or data from any game or console, and it is not affiliated with any manufacturer or studio.

**Install:** download the ZIP from the link above, extract it and copy the whole `VST3/Retro Loki.vst3` folder to `C:\Program Files\Common Files\VST3`. Then rescan plugins in your DAW.

**Use:** put it on a MIDI track, choose an era at the top and click the sound name to see the rest. The grit control sets how much the sound is broken up: at zero it is clean. For an 8-bit song, use few tracks and one note at a time, and let the arpeggio play the chords.

**Piano roll:** open it from the bar at the bottom of the plugin, write or record notes, or pick a rhythm. Press **Freeze** and drag **Audio** or **Notes** to a track in your DAW.

**Language:** the plugin opens in English. The **ES / EN** button switches it to Spanish and back.

## Licencia

[GNU AGPLv3](../LICENSE). Usa [JUCE](https://juce.com), que tiene su propia licencia.
