# Bajo Hades

*English? [Jump to the English guide](#in-english).*

Bajo eléctrico y contrabajo para Windows (VST3). No usa grabaciones: calcula cómo vibra cada cuerda, cómo choca con los trastes y qué recogen las pastillas. Está pensado sobre todo para funk.

![Ventana de Bajo Hades](captura.png)

## Tres formas de tocar

| Forma | Qué hace |
|---|---|
| **Dedos** | Yema o uña, desde pegado al puente hasta encima del mástil |
| **Mute** | La palma apoyada en el puente: notas cortas, secas y redondas |
| **Slap** | El pulgar golpea la cuerda contra los trastes. En las cuerdas agudas, o al tocar muy fuerte, tira de ella y la suelta |

Las teclas graves cambian la forma mientras tocas: **C0** dedos, **D0** mute y **E0** slap. Si mantienes pisada **F0** sale un tirón, con **G0** una nota fantasma y con **A0** un armónico. Tocar muy suave también da notas fantasma; el límite lo pone la perilla *Fantasmas*. (Aquí el do central es C4.)

## Ocho bajos

| Bajo | Carácter |
|---|---|
| **Partido 57** | Una pastilla partida: gordo y con pegada |
| **Dos bobinas 62** | Dos pastillas que se mezclan, con gruñido hacia el puente |
| **Activo 76** | Pastilla doble y circuito activo, ideal para slap |
| **Filo 64** | Metálico y con mucho ataque |
| **Violín 63** | Corto, hueco y con cuerdas lisas |
| **Moderno 5** | Cinco cuerdas, claro y parejo |
| **Sin trastes** | Canta y se desliza sin escalones |
| **Contrabajo** | Grande, de madera y pellizcado |

- 34 sonidos listos, con prioridad para el funk: dedos, slap, mute y uau.
- Si ligas dos notas cercanas, la segunda suena sin volver a pulsar la cuerda, como un ligado de verdad.
- Trae preamplificador, compresor, uau que responde a la fuerza, suciedad y amplificador.
- Con todo suelto, la salida es silencio absoluto.

Los nombres de los bajos describen su tipo. El plugin no tiene relación con ningún fabricante.

## Instalación

1. Descarga [Bajo Hades 1.4.0](../../../releases/download/bajo-hades-v1.4.0/BajoHades-1.4.0-Windows.zip) y extrae el ZIP.
2. Copia la carpeta `VST3/Bajo Hades.vst3` completa a `C:\Program Files\Common Files\VST3`.
3. Vuelve a escanear los plugins en tu DAW.

## Cómo se usa

1. Ponlo como instrumento en una pista MIDI. La nota más grave de un bajo de cuatro cuerdas es E1 (nota MIDI 28).
2. Pulsa el nombre del sonido para elegir un preset, o escoge un bajo y una forma de tocar: **Dedos**, **Mute** o **Slap**.
3. Arrastra la mano sobre las cuerdas del dibujo: cerca del puente suena más nasal; cerca del mástil, más redondo.
4. Ajusta *Viejas / nuevas* para el brillo, *Trasteo* para el roce con los trastes y *Compresor* para emparejar el volumen.
5. Guarda el tuyo en **Mis sonidos**.

Para que suene a funk:

- Pon notas muy suaves entre las fuertes: salen como notas fantasma.
- En **Slap**, usa las cuerdas graves para el pulgar y la octava de arriba para el tirón.
- Haz notas cortas. Si encimas dos notas cercanas, sale un ligado.
- Con *Uau*, cuanto más fuerte tocas, más se abre.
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
cmake -S BajoHades -B build -A x64
cmake --build build --config Release
```

Las mediciones de sonido (afinación, duración, formas de tocar, aliasing y volumen de los presets) están en `pruebas/medir.cpp`.

## Fuentes

- La posición de las pastillas sale de la [base de medidas de agschaid](https://agschaid.github.io/pickup-position-db).
- La división por formas de tocar sigue el [trabajo de síntesis de bajo de Fraunhofer IDMT](https://www.idmt.fraunhofer.de/en/publications/datasets/bass_synthesis.html).
- La idea del slap como una cuerda que choca con los trastes viene de [Rank y Kubin (1997)](https://www2.spsc.tugraz.at/people/franklyn/ICASSP97/pdf/author/ic970443.pdf).
- La rigidez y el desgaste de las cuerdas son valores propios, ajustados con las pruebas y no medidos en bajos reales.

## In English

Bajo Hades is an electric and double bass for Windows (VST3). It uses no recordings: it calculates how each string vibrates, how it hits the frets and what the pickups capture. It is designed mainly for funk, with eight basses, 34 sounds and three playing styles: fingers, mute and slap.

**Install:** download the ZIP from the link above, extract it and copy the whole `VST3/Bajo Hades.vst3` folder to `C:\Program Files\Common Files\VST3`. Then rescan plugins in your DAW.

**Use:** put it on a MIDI track and choose a preset, or a bass and a playing style. The low keys change the style while you play: **C0** fingers, **D0** mute, **E0** slap, **F0** pop, **G0** ghost note and **A0** harmonic (middle C is C4). Drag the hand over the strings to change where they are plucked.

For funk, place very soft notes between the loud ones: they come out as ghost notes. Two overlapping notes that are close together become a hammer-on.

**Piano roll:** open it from the bar at the bottom of the plugin, write or record notes, or pick a rhythm. Press **Freeze** and drag **Audio** or **Notes** to a track in your DAW.

**Language:** the plugin opens in English. The **ES / EN** button switches it to Spanish and back.

## Licencia

[GNU AGPLv3](../LICENSE). Usa [JUCE](https://juce.com), que tiene su propia licencia.
