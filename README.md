# Reverb Suave

Reverb en formato VST3 para Windows, pensada para no sonar metálica. Incluye delay, saturación, chorus, shimmer, lo-fi, un modo de batería de los 80 y presets para voz.

## Instalación

Todavía no hay una versión publicada para descargar. Con sesión iniciada en GitHub puedes bajar la última compilación desde la pestaña **Actions** (sección *Artifacts*).

1. Extrae el ZIP.
2. Copia `Reverb Suave.vst3` completo a `C:\Program Files\Common Files\VST3`.
3. Vuelve a escanear los plugins en tu DAW.

## Controles

| Sección | Qué hace |
|---|---|
| **Reverb** | Mezcla, duración, tamaño, retraso, estéreo, calidez (apaga agudos), movimiento (evita el sonido metálico) y corte de graves. **Congelar** mantiene la cola sonando. |
| **Batería 80s** | Corta la cola de golpe. **Corte** decide cuándo y **Umbral** qué golpes la abren. En este modo no actúa **Duración**. |
| **Delay** | Tiempo libre o al tempo, repeticiones, tono y nivel. |
| **Compresión** | Solo en la reverb. **Bajar con voz** la reduce mientras cantas. |
| **EQ** | Graves, medios y agudos, solo en la reverb. |
| **Saturación** | Fuerza, brillo y mezcla. |
| **Shimmer** | Añade octavas o quintas a la cola. |
| **Chorus** | Velocidad, profundidad y mezcla. |
| **Lo-fi** | Bits, vaivén de cinta y mezcla. |

El delay, la saturación, el chorus y el lo-fi pueden ir **antes o después** de la reverb.

En un canal de envío, pon **Mezcla** al 100 %.

## Compilar

Necesitas CMake 3.22 o posterior, Git y Visual Studio con C++. JUCE se descarga solo.

```
cmake -B build -A x64
cmake --build build --config Release
```

Cada cambio subido al repositorio se compila también en GitHub Actions y se prueba con pluginval.

## Licencia

[GNU AGPLv3](LICENSE). Usa [JUCE](https://juce.com), que tiene su propia licencia.
