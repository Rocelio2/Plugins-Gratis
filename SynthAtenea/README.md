# Synth Atenea

*English? [Jump to the English guide](#in-english).*

Cuatro sintetizadores en un solo plugin VST3 para Windows. Eliges uno arriba y cambian la ventana, las perillas y los sonidos.

![Ventana de Synth Atenea](captura.png)

| Pestaña | Inspirado en | Qué trae |
|---|---|---|
| **Mono 70** | Los monofónicos americanos de los 70 | Tres osciladores, filtro de escalera, dos contornos y glide |
| **Poly 82** | Los polifónicos japoneses de 1982 a 1984 | Seis o doce voces, sub, PWM, modelos 1982 y 1984, y su chorus I, II e I + II |
| **Cinco 78** | Los polifónicos americanos de 1978 | Cinco o diez voces, sync, poly-mod, unison y dos versiones del filtro |
| **FM 83** | Los FM digitales de 1983 | Seis operadores, 32 algoritmos, envolventes de cuatro tramos y 16 voces |

- 112 sonidos propios, pensados a partir de los usos más conocidos de cada sinte: bajos de funk, cuerdas ochenteras, metales, pianos eléctricos, campanas y solos.
- Cada sinte conserva su sonido al cambiar de pestaña. En **Mis sonidos** guardas los tuyos.
- **Variación** separa un poco las voces, como en los aparatos reales. En cero, todas suenan idénticas.
- Sin ruido añadido: con todo suelto, la salida es silencio absoluto.

El motor es propio, hecho a partir de información pública. No contiene muestras, bancos ni código de los fabricantes, y no tiene relación con ellos.

## Instalación

1. Descarga [Synth Atenea 1.5.0](../../../releases/download/synth-atenea-v1.5.0/SynthAtenea-1.5.0-Windows.zip) y extrae el ZIP.
2. Copia la carpeta `VST3/Synth Atenea.vst3` completa a `C:\Program Files\Common Files\VST3`.
3. Vuelve a escanear los plugins en tu DAW.

## Cómo se usa

1. Ponlo como instrumento en una pista MIDI.
2. Elige un sintetizador arriba: **Mono 70**, **Poly 82**, **Cinco 78** o **FM 83**.
3. Pulsa el nombre del sonido para ver sus presets, o usa las flechas **<** y **>**.
4. Toca y mueve los controles. En los tres primeros, el *corte* del filtro es lo que más cambia el sonido.
5. Guarda el tuyo en **Mis sonidos**.

- **Mono 70:** toca una nota a la vez. Ideal para bajos y solos.
- **Poly 82:** para acordes y ambientes. Prueba los chorus I y II.
- **Cinco 78:** para metales, cuerdas y sonidos con *poly-mod*.
- **FM 83:** haz clic en un operador del dibujo para editarlo. Los de abajo se oyen; los de encima cambian su brillo.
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
cmake -S SynthAtenea -B build -A x64
cmake --build build --config Release
```

Las mediciones de sonido (afinación, aliasing, filtros, envolventes, chorus y FM) están en `pruebas/medir.cpp`.

## Fuentes

- Los tiempos de las envolventes y del chorus del Poly 82 siguen las [mediciones de un polifónico de 1982 publicadas por pendragon-andyh](https://github.com/pendragon-andyh).
- Los algoritmos y las curvas del FM 83 siguen la documentación de [music-synthesizer-for-android](https://github.com/google/music-synthesizer-for-android) (Google, licencia Apache 2.0).

## In English

Synth Atenea is four synthesizers in one VST3 plugin for Windows. Choose one at the top and the window, the knobs and the sounds change.

- **Mono 70:** inspired by American monosynths of the 70s. Best for basses and leads.
- **Poly 82:** inspired by Japanese polysynths of 1982 to 1984, with its own chorus I, II and I + II.
- **Five 78:** inspired by American polysynths of 1978. Brass, strings and poly-mod sounds.
- **FM 83:** inspired by digital FM synths of 1983, with six operators and 32 algorithms.

The engine is original, built from public information. It contains no samples, banks or code from the manufacturers, and it is not affiliated with them.

**Install:** download the ZIP from the link above, extract it and copy the whole `VST3/Synth Atenea.vst3` folder to `C:\Program Files\Common Files\VST3`. Then rescan plugins in your DAW.

**Use:** put it on a MIDI track, choose a synthesizer and click the sound name to see its presets. There are 112. Save your own in **My sounds**.

**Piano roll:** open it from the bar at the bottom of the plugin, write or record notes, or pick a rhythm. Press **Freeze** and drag **Audio** or **Notes** to a track in your DAW.

**Language:** the plugin opens in English. The **ES / EN** button switches it to Spanish and back.

## Licencia

[GNU AGPLv3](../LICENSE). Usa [JUCE](https://juce.com), que tiene su propia licencia.
