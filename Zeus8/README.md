# Zeus 8

Sintetizador en formato VST3 para Windows, inspirado en los polifónicos analógicos de principios de los 80. El motor es propio, hecho a partir de información pública y sin relación con ninguna marca.

![Ventana de Zeus 8](captura.png)

- Dos osciladores con sincronía y modulación cruzada, filtros VCF y HPF, y dos envolventes.
- 8 o 16 voces, con modos Solo, Unison y dos polifónicos.
- Dos capas: entero, dual o teclado dividido.
- Arpegiador, portamento, palanca y rueda.
- Presets incluidos y tus propios sonidos en **Mis sonidos**.

## Instalación

Todavía no hay una versión publicada para descargar. Con sesión iniciada en GitHub puedes bajar la última compilación desde la pestaña **Actions** (*Artifacts*, `Zeus8-Windows`).

1. Extrae el ZIP.
2. Copia `Zeus 8.vst3` completo a `C:\Program Files\Common Files\VST3`.
3. Vuelve a escanear los plugins en tu DAW.

## Compilar

Necesitas CMake 3.22 o posterior, Git y Visual Studio con C++. JUCE se descarga solo.

```
cmake -S Zeus8 -B build -A x64
cmake --build build --config Release
```

## Licencia

[GNU AGPLv3](../LICENSE). Usa [JUCE](https://juce.com), que tiene su propia licencia.
