# Apolo

*English? [Jump to the English guide](#in-english).*

Guitarras eléctricas y acústicas para Windows (VST3). No usa grabaciones: calcula cómo vibra cada cuerda, qué recogen las pastillas y cómo responde la caja de madera. La duración de cada nota, su brillo y la rigidez de las cuerdas están ajustados con medidas de guitarras reales.

![Ventana de Apolo](captura.png)

## Cinco modos

| Modo | Qué hace |
|---|---|
| **Notas** | Cada tecla es una nota, para melodías, solos y acordes escritos a mano |
| **Rasgueo** | Mantienes un acorde y la mano lo rasguea: folk, pop, balada, reggae, vals, rumba, country... |
| **Arpegio** | Toca las cuerdas del acorde una a una: balada, vals, pulgar alterno, trémolo clásico, cascada... |
| **Funk** | Golpes cortos y cuerdas apagadas en las cuatro finas |
| **Quintas** | Acordes de dos notas para rock y metal. Basta una tecla |

Hay 30 ritmos, y siguen el tempo de tu programa. Los acordes se colocan como en un mástil de verdad: Do, Sol o Mi salen con sus posturas de siempre.

Y cinco formas de tocar: **púa**, **dedos**, **palm mute**, **armónicos** y **slide**.

## Catorce guitarras

| Eléctricas | Acústicas |
|---|---|
| **Filo country 52**: seca y brillante | **Folk grande 41**: la de rasguear canciones |
| **Tres bobinas 54**: campanas, blues y funk | **Dedos de los 30**: caja pequeña y clara |
| **Doble bobina 59**: gorda y con notas largas | **Doce cuerdas folk**: un coro de brillo |
| **Semicaja 58**: suave y con aire | **Española clásica**: nailon dulce |
| **Caja de jazz 48**: redonda y oscura | **Flamenca**: seca y rápida |
| **Surf 62**: clara y corta | **Resonadora 28**: cono de metal, para slide |
| **Doce cuerdas 64**: tintineo de los 60 | |
| **Metal moderna**: apretada y agresiva | |

- 57 sonidos listos: acústicas, nailon, limpias, funk, blues, rock, metal, jazz, surf y slide.
- Trae compresor, uau, cinco pedales, tres amplificadores, chorus, phaser, eco, reverb y ecualizador.
- Seis afinaciones de cuerdas, entre ellas Re grave y Sol abierto.
- Con todo suelto, la salida es silencio absoluto.

Los nombres describen el tipo de guitarra y su época. El plugin no tiene relación con ningún fabricante.

## Instalación

1. Descarga [Apolo 1.1.0](../../../releases/download/apolo-v1.1.0/Apolo-1.1.0-Windows.zip) y extrae el ZIP.
2. Copia la carpeta `VST3/Apolo.vst3` completa a `C:\Program Files\Common Files\VST3`.
3. Vuelve a escanear los plugins en tu DAW.

## Cómo se usa

1. Ponlo como instrumento en una pista MIDI. La cuerda más grave es E2 (nota MIDI 40).
2. Pulsa el nombre del sonido para elegir un preset, o escoge una guitarra y una forma de tocar.
3. Para acompañar, elige **Rasgueo**, **Arpegio**, **Funk** o **Quintas**, y un ritmo en la lista de la derecha. Mantén pulsado un acorde: la nota más grave es el bajo.
4. Si solo pulsas una tecla, Apolo completa el acorde. En **Manos → Con una sola tecla** eliges si es mayor, menor, séptima...
5. Arrastra la mano sobre las cuerdas del dibujo: cerca del puente suena más nasal; cerca del mástil, más redondo.
6. En **Sonido** están las cuerdas, las pastillas y el ecualizador; en **Pedales y ampli**, los efectos.
7. Guarda el tuyo en **Mis sonidos**.

Las teclas más graves cambian la forma de tocar sin soltar el teclado: **C0** púa, **D0** dedos, **E0** palm mute, **F0** armónicos y **G0** slide. Y las de la octava siguiente, el modo: **C1** notas, **D1** rasgueo, **E1** arpegio, **F1** funk y **G1** quintas. (Aquí el do central es C4.)

Para que parezca una guitarra de verdad:

- En **Notas**, no pases de seis notas a la vez y separa un poco las de un acorde.
- Activa **Ligar notas** para los solos: si encimas dos notas cercanas, la segunda suena sin volver a tocar la cuerda.
- Usa la rueda de tono para estirar cuerdas y la de modulación para el vibrato.
- Sube *Humano* para que ningún golpe salga igual.

## Piano roll

Abajo está la barra del piano roll, dentro del propio plugin:

1. Pulsa **Piano roll** y escribe tus notas o acordes. También puedes tocar con las teclas **A S D F G H J K L** y grabar lo que toques.
2. El tempo y el compás los pone tu DAW. Si no, escríbelos tú.
3. Pulsa **Congelar** y arrastra **Audio** a una pista de tu DAW. **Notas** arrastra el MIDI.

## Idioma

El plugin se abre en inglés. Para verlo en español, pulsa **ES** abajo, en la barra del piano roll. El cambio vale para todos los plugins de Olimpo de tu ordenador.

## Compilar

Necesitas CMake 3.22 o posterior, Git y Visual Studio con C++. JUCE se descarga solo.

```
cmake -S Apolo -B build -A x64
cmake --build build --config Release
```

Las pruebas de sonido (afinación, parecido con guitarras reales, posturas, ritmos y volumen de los presets) están en `pruebas/medir.cpp`.

## Fuentes

- Las medidas de referencia salen de las guitarras libres de [FreePats](https://freepats.zenvoid.org): [clásica y acústica](https://freepats.zenvoid.org/Guitar/acoustic-guitar.html) y [eléctrica](https://freepats.zenvoid.org/ElectricGuitar/clean-electric-guitar.html). Solo se midieron; el plugin no las incluye.
- Física de las cuerdas: [Julius O. Smith, *Physical Audio Signal Processing*](https://ccrma.stanford.edu/~jos/pasp05/Commuted_Synthesis_Strings.html) y [acoplamiento de cuerdas](https://www.dsprelated.com/freebooks/pasp/String_Coupling_Effects.html).
- Caja de la acústica: [Universidad de Nueva Gales del Sur](https://www.phys.unsw.edu.au/~jw/guitarintro.html) y [KTH](https://www.speech.kth.se/music/acviguit4/part2.pdf).

## In English

Apolo is a set of electric and acoustic guitars for Windows (VST3). It uses no recordings: it calculates how each string vibrates, what the pickups capture and how the wooden body responds, adjusted with measurements of real guitars.

**Install:** download the ZIP from the link above, extract it and copy the whole `VST3/Apolo.vst3` folder to `C:\Program Files\Common Files\VST3`. Then rescan plugins in your DAW.

**Use:**

1. Put it on a MIDI track and choose a preset, or one of the fourteen guitars and a playing style: pick, fingers, palm mute, harmonics or slide.
2. In **Notes**, each key is a note. In **Strum**, **Arpeggio**, **Funk** and **Power**, hold a chord and the hand plays it at your DAW's tempo. There are 30 rhythms.
3. With a single key, Apolo completes the chord. Choose its type in **Hands → With a single key**.
4. Drag the hand over the strings to change where they are played.

The lowest keys change the style while you play: **C0** pick, **D0** fingers, **E0** palm mute, **F0** harmonics, **G0** slide. The next octave changes the mode: **C1** notes, **D1** strum, **E1** arpeggio, **F1** funk, **G1** power chords (middle C is C4).

**Piano roll:** open it from the bar at the bottom of the plugin, write or record notes, press **Freeze** and drag **Audio** or **Notes** to a track in your DAW.

**Language:** the plugin opens in English. The **ES / EN** button switches it to Spanish and back.

## Licencia

[GNU AGPLv3](../LICENSE). Usa [JUCE](https://juce.com), que tiene su propia licencia.
