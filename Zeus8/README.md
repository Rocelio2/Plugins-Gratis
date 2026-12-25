# Zeus 8

Sintetizador en formato VST3 para Windows, inspirado en los polifónicos analógicos de principios de los 80. El motor es propio, hecho a partir de información pública y sin relación con ninguna marca.

![Ventana de Zeus 8](captura.png)

- Dos osciladores con sincronía y modulación cruzada, filtros VCF y HPF, y dos envolventes.
- 8 o 16 voces, con modos Solo, Unison y dos polifónicos.
- Dos capas: entero, dual o teclado dividido.
- Arpegiador, portamento, palanca y rueda.
- Presets incluidos y tus propios sonidos en **Mis sonidos**.

## Instalación

1. Descarga [Zeus 8 1.0.0](https://github.com/Rocelio2/Plugins-Gratis/releases/download/zeus8-v1.0.0/Zeus8-1.0.0-Windows.zip) y extrae el ZIP.
2. Copia la carpeta `VST3/Zeus 8.vst3` completa a `C:\Program Files\Common Files\VST3`.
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

## Compilar

Necesitas CMake 3.22 o posterior, Git y Visual Studio con C++. JUCE se descarga solo.

```
cmake -S Zeus8 -B build -A x64
cmake --build build --config Release
```

## Licencia

[GNU AGPLv3](../LICENSE). Usa [JUCE](https://juce.com), que tiene su propia licencia.
