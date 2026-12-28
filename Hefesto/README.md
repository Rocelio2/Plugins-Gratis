# Hefesto

*English? [Jump to the English guide](#in-english).*

Crea tus propios kicks, cajas, claps, hats y subidas, y móntalos en un secuenciador de pasos. Todo el sonido se genera al momento: no lleva grabaciones. También viene dentro de [Olimpo](../Launcher).

![Hefesto](captura.png)

## Instalación

1. Descarga [Hefesto 1.3.0](../../../releases/download/hefesto-v1.3.0/Hefesto-1.3.0-Windows.zip) y extrae el ZIP.
2. Copia la carpeta `VST3/Hefesto.vst3` completa a `C:\Program Files\Common Files\VST3`.
3. Vuelve a escanear los plugins en tu DAW.

## Cómo se usa

1. Elige un kit arriba a la derecha: pone ocho sonidos, un ritmo y un tempo.
2. Pulsa **Play**. Si tu DAW está reproduciendo, Hefesto sigue la canción.
3. Haz clic en las casillas para poner o quitar golpes. Arrastra una casilla hacia arriba o hacia abajo para cambiar su fuerza, y hacia los lados para pintar varias.
4. Haz clic en un sonido de la izquierda para escucharlo y cambiarlo con las perillas.

Hay ocho patrones, de la **A** a la **H**, de 16 o 32 pasos.

## Sonidos

Hay 71 sonidos hechos: kicks de EDM, house, techno, reguetón, hardcore, trap, funk, rock y más; cajas, claps, hats, platos, toms y subidas normales e invertidas.

| Perilla | Qué hace |
| --- | --- |
| Tono, Caída | Altura y duración |
| Cuerpo, Aguante, Golpe seco | Más pegada, cuánto se mantiene antes de caer y un toque seco al empezar |
| Tono del clic, Quitar grave | Lo agudo que es el ataque y cuánto grave se recorta |
| Golpe, Tiempo golpe | Cuánto baja el tono al empezar, y en cuánto tiempo |
| Clic, Ruido, Brillo | El ataque, el aire y lo abierto que suena |
| Saturación | Calienta o destroza el sonido |
| Comp. paralela | Suma una copia muy comprimida: más cuerpo sin perder el golpe |
| Reverb 80s | Reverb grande que se corta de golpe. **Corte reverb** decide cuándo; al máximo se apaga sola |
| Largo | Duración de las subidas, en compases |

Cada sonido tiene su propio volumen en la lista de la izquierda. Al abrir la lista de sonidos puedes escuchar cada uno antes de elegirlo.

Para usar un sample propio, arrástralo a la fila del sonido que quieras cambiar, en la lista o en las casillas, o pulsa **Cargar sample**. Se guarda dentro del proyecto.

## Poner el ritmo en tu canción

- **En tu DAW:** arrastra la ficha del ritmo a una pista. Puede ir como notas o como audio.
- **En el programa de escritorio de Olimpo:** pulsa **Poner en la playlist** y el ritmo aparece en la pista, a continuación del anterior.

## Desde el teclado

Las notas de **C1** a **G1** tocan los ocho sonidos. Con el secuenciador en **Con notas**, las notas de **C3** a **G3** hacen sonar los patrones A a H mientras duran: así se cambia de ritmo a lo largo de la canción.

## Piano roll

Abajo está la barra del piano roll, dentro del propio plugin:

1. Pulsa **Piano roll** y pon los golpes de cada sonido, o elige un ritmo de la lista y cámbialo. También puedes tocar con las teclas **A S D F G H J K L** y grabar lo que toques.
2. El tempo y el compás los pone tu DAW. Si no, escríbelos tú.
3. Pulsa **Congelar** y arrastra **Audio** a una pista de tu DAW. **Notas** arrastra el MIDI.

Si no escribes notas, se congela el patrón del secuenciador. Tiene arpegiador con 26 formas, cambios de fuerza al azar, escalas, y divisiones con tresillos. Un arpegio ya hecho se puede cambiar por otro o volver a sus acordes cuando quieras.

## Idioma

El plugin se abre en inglés. Para verlo en español, pulsa **ES** abajo, en la barra del piano roll. El cambio vale para todos los plugins de Olimpo de tu ordenador.

## In English

Hefesto creates kicks, snares, claps, hats and risers, and arranges them in a step sequencer. All sound is generated on the spot, with no recordings: 71 sounds and 12 kits.

**Install:** download the ZIP from the link above, extract it and copy the whole `VST3/Hefesto.vst3` folder to `C:\Program Files\Common Files\VST3`. Then rescan plugins in your DAW.

**Use:**

1. Choose a kit at the top right. It loads eight sounds, a rhythm and a tempo.
2. Press **Play**. If your DAW is playing, Hefesto follows the song.
3. Click the steps to add or remove hits. Drag a step up or down to change its strength.
4. Click a sound on the left to hear it and change it with the knobs.

To use your own sample, drag it onto the row of the sound you want to replace.

To put the rhythm in your song, drag the rhythm chip to a track in your DAW. In the Olimpo desktop app, press **Add to playlist**.

**Piano roll:** open it from the bar at the bottom of the plugin, write or record notes, or pick a rhythm. Press **Freeze** and drag **Audio** or **Notes** to a track in your DAW.

**Language:** the plugin opens in English. The **ES / EN** button switches it to Spanish and back.

## Licencia

[GNU AGPLv3](../LICENSE). Usa [JUCE](https://juce.com), que tiene su propia licencia.
