# Dioniso

*English? [Jump to the English guide](#in-english).*

Un sampler que corta una canción, una voz o un ritmo en trozos y te deja tocarlos con el teclado. Sirve para samplear al estilo hip-hop y para las voces cortadas del EDM. También viene dentro de [Olimpo](../Launcher).

![Dioniso](captura.png)

## Instalación

1. Descarga [Dioniso 1.2.0](../../../releases/download/dioniso-v1.2.0/Dioniso-1.2.0-Windows.zip) y extrae el ZIP.
2. Copia la carpeta `VST3/Dioniso.vst3` completa a `C:\Program Files\Common Files\VST3`.
3. Vuelve a escanear los plugins en tu DAW.

## Cómo se usa

1. Arrastra un audio a la ventana, o pulsa **Voz de ejemplo** para probar. Dioniso busca los golpes y el tempo, y lo corta solo.
2. Toca los trozos con las teclas **A S D F G H J K L**, y después **Q W E R T Y U I O P** y **Z X C V B N M**. Con un teclado MIDI empiezan en C1.
3. Pulsa **Escribir notas** para pasar los trozos al piano roll en su orden, al azar o con tartamudeo, y cámbialos ahí.
4. Pulsa **Congelar** y arrastra el audio a una pista de tu DAW.

En **Estilos** hay ajustes ya hechos: hip-hop, voz cortada, voz sostenida, trap, drum & bass y más.

## Cómo cortar

| Modo | Qué hace |
| --- | --- |
| Por golpes | Corta donde empieza cada golpe o cada sílaba. La sensibilidad decide cuántos |
| Por tempo | Corta cada cierto tiempo: compases, 1/2, 1/4, 1/8, 1/16 o tresillos |
| Partes iguales | Reparte el audio en las partes que quieras |
| A mano | Tú pones los cortes |

En la onda, haz doble clic para cortar y arrastra una línea para moverla. El clic derecho muestra más opciones y la rueda acerca. Si el tempo no es el correcto, cámbialo arriba o pulsa **1/2** o **x2**.

## Cambiar los trozos

A la izquierda están los mandos del trozo elegido, y a la derecha los de todos.

- **Tono** sube o baja la nota sin cambiar la duración ni volver la voz de ardilla.
- **Formante** hace la voz más pequeña o más grande sin cambiar la nota.
- **Duración** alarga o acorta sin cambiar el tono.
- **Al revés**, volumen, paneo, ataque, final y filtro.
- **Vinilo** une tono y velocidad, como un disco.

Para darle a un trozo otra tecla o nota, pulsa **Tecla** y luego la que quieras, en el teclado del ordenador o en el MIDI.

## Al tocar

- **Entero:** el trozo suena completo.
- **Mientras pulsas:** se corta al soltar.
- **Alargar mientras pulsas:** la voz se sostiene todo lo que dure la nota.
- **Seguir hasta soltar:** empieza en ese trozo y sigue con los siguientes.

**Seguir el tempo** ajusta los trozos a tu canción. **Melodía** toca el trozo elegido con todas las notas del teclado.

El audio se guarda dentro del proyecto. Usa audios que tengas permiso para usar.

## Idioma

El plugin se abre en inglés. Para verlo en español, pulsa **ES** abajo, en la barra del piano roll. El cambio vale para todos los plugins de Olimpo de tu ordenador.

## In English

Dioniso is a sampler that chops a song, a voice or a rhythm into slices you can play. It works for hip-hop sampling and for EDM vocal chops.

**Install:** download the ZIP from the link above, extract it and copy the whole `VST3/Dioniso.vst3` folder to `C:\Program Files\Common Files\VST3`. Then rescan plugins in your DAW.

**Use:**

1. Drag audio onto the window. Dioniso finds the hits and the tempo, and slices it by itself.
2. Play the slices with **A S D F G H J K L**, or with a MIDI keyboard from C1.
3. Write the slices to the piano roll in order, at random or as a stutter, and edit them there.
4. Press **Freeze** and drag the audio to a track in your DAW.

Double-click the wave to add a cut and drag a line to move it. Each slice has its own pitch, formant, length, reverse, volume, pan and filter. Only use audio you have permission to use.

**Language:** the plugin opens in English. The **ES / EN** button switches it to Spanish and back.

## Licencia

[GNU AGPLv3](../LICENSE). Usa [JUCE](https://juce.com), que tiene su propia licencia.
