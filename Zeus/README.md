# Zeus

Sintetizador en formato VST3 para Windows, inspirado en los polifónicos analógicos de principios de los 80. El motor es propio, hecho a partir de información pública y sin relación con ninguna marca.

![Ventana de Zeus](captura.png)

- Dos osciladores con sincronía y modulación cruzada, filtros VCF y HPF, y dos envolventes.
- 8 o 16 voces, con modos Solo, Unison y dos polifónicos.
- Dos capas: entero, dual o teclado dividido.
- Arpegiador, portamento, palanca y rueda.
- Presets incluidos y tus propios sonidos en **Mis sonidos**.

## Instalación

1. Descarga [Zeus 1.3.0](../../../releases/download/zeus-v1.3.0/Zeus-1.3.0-Windows.zip) y extrae el ZIP.
2. Copia la carpeta `VST3/Zeus.vst3` completa a `C:\Program Files\Common Files\VST3`.
3. Vuelve a escanear los plugins en tu DAW.

## Cómo se usa

1. Ponlo como instrumento en una pista MIDI y toca con tu teclado o con el de la ventana.
2. Pulsa el nombre del sonido, arriba, para elegir un preset. Las flechas **<** y **>** pasan al anterior y al siguiente.
3. Para cambiarlo, empieza por el **VCF**: *Corte* lo abre o lo oscurece y *Resonancia* lo afila.
4. En **ENV-2** decides el volumen: *Ataque* para que entre despacio y *Soltar* para que tarde en apagarse.
5. En **Capas**, *Dual* suena con dos sonidos a la vez y *Split* reparte el teclado. **Superior** e **Inferior** eligen cuál editas.
6. Guarda el tuyo en **Mis sonidos**.

- **Arpegiador:** enciéndelo y mantén un acorde. *Al tempo* lo ajusta a la canción y *Hold* lo deja sonando.
- **Solo o Unison** van bien para bajos y melodías; **Poly**, para acordes.
- Gira una perilla arrastrando arriba o abajo. Con doble clic vuelve a su valor inicial.

## Piano roll

Abajo está la barra del piano roll, dentro del propio plugin:

1. Pulsa **Piano roll** y escribe tus notas, o elige un ritmo de la lista y cámbialo. También puedes tocar con las teclas **A S D F G H J K L** y grabar lo que toques.
2. El tempo y el compás los pone tu DAW. Si no, escríbelos tú.
3. Pulsa **Congelar** y arrastra **Audio** a una pista de tu DAW. **Notas** arrastra el MIDI.

Tiene arpegiador con 26 formas, cambios de fuerza al azar, escalas, y divisiones con tresillos. Un arpegio ya hecho se puede cambiar por otro o volver a sus acordes cuando quieras.

## Compilar

Necesitas CMake 3.22 o posterior, Git y Visual Studio con C++. JUCE se descarga solo.

```
cmake -S Zeus -B build -A x64
cmake --build build --config Release
```

## Licencia

[GNU AGPLv3](../LICENSE). Usa [JUCE](https://juce.com), que tiene su propia licencia.
