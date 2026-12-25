# Super Synth

Cuatro sintetizadores en un solo plugin VST3 para Windows. Eliges uno arriba y cambian la ventana, las perillas y los sonidos.

![Ventana de Super Synth](captura.png)

| Pestaña | Inspirado en | Qué trae |
|---|---|---|
| **Mini 70** | Los monofónicos americanos de los 70, como el Minimoog | Tres osciladores, filtro de escalera, dos contornos y glide |
| **JU-60** | Los polifónicos japoneses de 1982 a 1984, como el Juno-60 y el 106 | Seis o doce voces, sub, PWM, modelos 60 y 106, y su chorus I, II e I + II |
| **Pro-5** | Los polifónicos americanos de 1978, como el Prophet-5 | Cinco o diez voces, sync, poly-mod, unison y dos versiones del filtro |
| **FM-7** | Los FM digitales de 1983, como el DX7 | Seis operadores, 32 algoritmos, envolventes de cuatro tramos y 16 voces |

- 97 sonidos propios, pensados a partir de los usos más conocidos de cada sinte: bajos de funk, cuerdas ochenteras, metales, pianos eléctricos, campanas y solos.
- Cada sinte conserva su sonido al cambiar de pestaña. En **Mis sonidos** guardas los tuyos.
- **Variación** separa un poco las voces, como en los aparatos reales. En cero, todas suenan idénticas.
- Sin ruido añadido: con todo suelto, la salida es silencio absoluto.

El motor es propio, hecho a partir de información pública. No contiene muestras, bancos ni código de los fabricantes, y no tiene relación con ellos; sus nombres solo sirven para explicar en qué se inspira.

## Instalación

1. Descarga [Super Synth 1.0.0](https://github.com/Rocelio2/Plugins-Gratis/releases/download/super-synth-v1.0.0/SuperSynth-1.0.0-Windows.zip) y extrae el ZIP.
2. Copia la carpeta `VST3/Super Synth.vst3` completa a `C:\Program Files\Common Files\VST3`.
3. Vuelve a escanear los plugins en tu DAW.

## Cómo se usa

1. Ponlo como instrumento en una pista MIDI.
2. Elige un sintetizador arriba: **Mini 70**, **JU-60**, **Pro-5** o **FM-7**.
3. Pulsa el nombre del sonido para ver sus presets, o usa las flechas **<** y **>**.
4. Toca y mueve los controles. En los tres primeros, el *corte* del filtro es lo que más cambia el sonido.
5. Guarda el tuyo en **Mis sonidos**.

- **Mini 70:** toca una nota a la vez. Ideal para bajos y solos.
- **JU-60:** para acordes y ambientes. Prueba los chorus I y II.
- **Pro-5:** para metales, cuerdas y sonidos con *poly-mod*.
- **FM-7:** haz clic en un operador del dibujo para editarlo. Los de abajo se oyen; los de encima cambian su brillo.
- Gira una perilla arrastrando arriba o abajo. Con doble clic vuelve a su valor inicial.

## Compilar

Necesitas CMake 3.22 o posterior, Git y Visual Studio con C++. JUCE se descarga solo.

```
cmake -S SuperSynth -B build -A x64
cmake --build build --config Release
```

Las mediciones de sonido (afinación, aliasing, filtros, envolventes, chorus y FM) están en `pruebas/medir.cpp`.

## Fuentes

- Los tiempos de las envolventes y del chorus del JU-60 siguen las [mediciones de un Juno-60 publicadas por pendragon-andyh](https://github.com/pendragon-andyh/Juno60).
- Los algoritmos y las curvas del FM-7 siguen la documentación de [music-synthesizer-for-android](https://github.com/google/music-synthesizer-for-android) (Google, licencia Apache 2.0).

## Licencia

[GNU AGPLv3](../LICENSE). Usa [JUCE](https://juce.com), que tiene su propia licencia.
