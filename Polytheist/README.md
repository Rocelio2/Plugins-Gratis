# Polytheist

*English? [Jump to the English guide](#in-english).*

Multiefectos en formato VST3 para Windows: 34 efectos que ordenas como quieras en una sola fila, una pedalera de guitarra, una sección de máster y 127 presets por clase de instrumento.

![Ventana de Polytheist](captura.png)

![La pedalera de Polytheist](captura-pedalera.png)

## Instalación

1. Descarga [Polytheist 3.2.0](../../../releases/download/polytheist-v3.2.0/Polytheist-3.2.0-Windows.zip) y extrae el ZIP.
2. Copia la carpeta `VST3/Polytheist.vst3` completa a `C:\Program Files\Common Files\VST3`.
3. Vuelve a escanear los plugins en tu DAW.

## Páginas

- **Principal:** busca un efecto en la lista de 3 por 3, que se recorre con su barra, llévalo con el mouse y suéltalo en una casilla. Arrastra las tiras para cambiar el orden.
- **Editar:** todos los parámetros del efecto elegido.
- **Pedalera:** ocho sitios para pedales y amplis de guitarra. Va antes o después de la fila de efectos.
- **Máster:** supresor de resonancias, ecualizador, compresor y limitador, con masterización por género y un analizador que recomienda. El ecualizador y el compresor son limpios; la perilla **Analógico** les añade color.

## Efectos

Sampler, Afinador (natural o con efecto), Pitch, Distorsión (11 modos, cinco de ellos pedales clásicos), Saturación, Ruido, Vaivén, Digital, Magnético, Trémolo, Filtro, Altavoz, Sidechain, Phaser, Freno de cinta, Chorus, Delay, Reverb con shimmer, Puerta 80s, EQ, Compresor, Multibanda, Exprimidor, Ensanchador, Aire, De-esser, Aplastador, Cristales, Garganta, Espectro, Frecuencias, Resonador, Nube y Glitch.

Los seis últimos son los más raros:

| Efecto | Qué hace |
|---|---|
| **Garganta** | Cambia el tamaño de la garganta sin tocar la nota: el mismo sonido lo canta un gigante o un duende. También pone vocales |
| **Espectro** | Congela, emborrona, afila o deja solo una parte del sonido |
| **Frecuencias** | Sube o baja todas las frecuencias por igual: suena metálico, a campana, o gira en espiral |
| **Resonador** | El sonido hace vibrar cuerdas, campanas o chapas afinadas con el acorde que elijas |
| **Nube** | Lo rompe en granos que flotan, y puede dejarlos congelados |
| **Glitch** | Repite, corta, frena y da la vuelta a trozos, al tempo |


- **Sampler:** carga un audio (hasta 60 s) y tócalo con notas MIDI o con el teclado en pantalla. Tiene ADSR, bucle, cortes por tecla, filtro, deslizamiento y vibrato. El audio se guarda dentro del proyecto.
- **Versiones clásicas dentro de cada efecto:** se eligen en su lista de tipo.
  - *Chorus:* los botones I, II y I + II de un sintetizador japonés de los 80, un pedal de 1976, un conjunto de cuerdas y *Cálido* I, II y I + II, más ancho y suave.
  - *Phaser:* tres pedales de los 60 y 70, un flanger eléctrico y uno de cinta.
  - *Trémolo:* válvula, armónico y óptico. *Vaivén:* tocadiscos, VHS y altavoz giratorio.
  - *Digital:* sampler de 12 bits, consolas de 8 y 16 bits y llamada digital. *Magnético:* carrete, casete y microcasete.
  - *Distorsión:* cinco pedales. *Altavoz:* ampli de guitarra, walkie-talkie, tele de los 70 y detrás de la pared.
- **Filtro:** once modos, desde los clásicos hasta un peine, tres filtros de sintetizador y vocales que imitan palabras. Se mueve solo, al tempo o según el volumen.
- **Reverb:** nueve tipos. *Vintage 70s-80s* añade 22 modos y tres épocas, inspirados en las reverbs digitales clásicas. *abismo* hace espacios enormes.
- **Ducking:** Reverb y Delay bajan solos mientras suena la voz o el instrumento, con medidor.
- **Sidechain:** el efecto sigue el tempo con seis formas. El Compresor también puede dispararse con otra pista por la entrada *Sidechain* del plugin.
- La afinación funciona con una sola voz o instrumento a la vez, no con acordes.
- **Seco y Efecto:** trece efectos tienen una perilla para el sonido original y otra para el procesado, y no se afectan entre sí.
- **Masterización por género:** 18 géneros y, en cada uno, siete versiones: equilibrada, movida, tranquila, con muchos o pocos agudos, destaca el bajo o destaca la voz.
- **Analizar canción:** revisa la canción completa, por reproducción o desde un archivo de hasta 12 minutos. Mide tempo, golpes, graves, agudos, voz, volumen y cambios entre partes, y recomienda una masterización ajustada a ese volumen. El género es una estimación y se puede elegir a mano.
- **Presets propios:** de un solo efecto, de toda la fila o del máster. Se guardan como archivos en `Documentos/Polytheist` y se pueden compartir.
- **Presets:** además de los generales, hay 333 para efectos sueltos (los de EQ y Compresor, ordenados por uso: voces, batería, bajo...) y 71 para Máster (masterización, glue, mezcla por instrumento y mezcla general). Los de efectos y los de Máster no se tocan entre sí.
- **EQ por equipo:** limpia, válvula pasiva, consola inglesa, americana y consola de mezcla. Cada una enseña solo los controles de su equipo y se mueve por sus mismas posiciones.
- **Diez compresores:** limpio, FET, óptico, consola, válvulas, VCA de golpe, puente de diodos, óptico de válvulas, multicarácter y bus americano, cada uno con sus tiempos y relaciones.
- Todas las imitaciones son aproximaciones propias a partir de información pública, sin relación con ninguna marca.
- **Pitch** puede cuidar la garganta de la voz o convertirla en robot. **Delay** tiene siete estilos, de cinta a lata de aceite.
- **Por bandas:** Satura y Distorsión pueden trabajar en graves, medios y agudos por separado.
- **Paso alto y paso bajo en las cuatro EQ** (fila, reverb, delay y máster), en todos los modelos, con pendiente de 6, 12, 24 o 48 dB por octava. En el dibujo son el primer y el último punto: se arrastran, y la rueda del mouse cambia la pendiente.
- **EQ visual:** muestra el sonido en vivo, antes y después de la EQ, y la frecuencia donde está el mouse. Arrastra los puntos de la curva; la rueda del mouse cambia el ancho y doble clic la devuelve a cero.
- **Pedalera:** compresor, overdrives, distorsiones, fuzz, wah, phaser, chorus, octavas, ecos, reverb de muelle, amplis y más, cada uno con cuatro perillas y su explicación. Trae 30 pedaleras hechas, por estilo, y puedes guardar las tuyas.
- Reverb y Delay tienen su propia EQ y su propio compresor. Los de la fila afectan a todo el sonido.
- El supresor de resonancias añade unos 43 ms de retraso a 48 kHz, que el DAW compensa. Conviene apagarlo al grabar.

## Cómo se usa

1. Ponlo como efecto en la pista que quieras cambiar: voz, batería, guitarra o un sinte.
2. En **Principal**, escribe en *Buscar efecto* o recorre la lista, y arrastra un efecto hasta una casilla.
3. Añade más efectos. El sonido pasa por ellos de izquierda a derecha; arrastra las tiras para cambiar el orden.
4. Haz doble clic en una tira para ver todos sus controles en **Editar**. El botón redondo la apaga y la **X** la quita.
5. Para guitarra, abre **Pedalera** y pulsa **Añadir pedal**. Se pisan con el botón redondo, y se arrastran para cambiar el orden.
6. ¿Prefieres empezar con algo hecho? Pulsa **Elegir preset** arriba, o **Presets** en cada efecto.
7. En los efectos con **Seco** y **Efecto**, deja *Seco* arriba para no perder el instrumento y sube *Efecto* hasta donde te guste.
8. Usa **Máster** al final, para el acabado de toda la canción o de un grupo de pistas.

Para guardar tus presets:

- **Toda la fila de efectos:** botón **Guardar** de arriba.
- **Un solo efecto:** botón **Presets** de ese efecto, y *Guardar como preset*.
- **El máster:** botón **Guardar** de abajo, en la página Máster.
- Los encuentras en cada menú, dentro de *Mis presets*. El audio del Sampler no va en el preset.

Para masterizar una canción:

1. Pon el plugin al final de la pista máster y abre **Máster**.
2. Pulsa **Analizar canción** y reprodúcela completa, o pulsa **Elegir archivo** y abre la canción exportada sin masterizar.
3. Al terminar te recomienda un preset: pulsa **Usar**. Si el género no acierta, cámbialo en la lista.

Otros consejos:

- **Sampler:** en ese caso el plugin necesita recibir notas MIDI, o puedes tocar su teclado en pantalla.
- **Sidechain con otra pista:** elige esa pista en la entrada *Sidechain* que te ofrece tu DAW.
- **Afinador:** en *Natural* corrige la voz sin que se note; en *Con efecto* clava cada nota de golpe y suena a voz procesada. Úsalo con una sola voz o instrumento, no con acordes.

## Idioma

El plugin se abre en inglés. Para verlo en español, pulsa **Español** arriba, junto al nombre. El cambio vale para todos los plugins de Olimpo de tu ordenador.

## Compilar

Necesitas CMake 3.22 o posterior, Git y Visual Studio con C++. JUCE se descarga solo.

```
cmake -S Polytheist -B build -A x64
cmake --build build --config Release
```

Cada cambio subido al repositorio se compila también en GitHub Actions y se prueba con pluginval. Las mediciones de sonido están en `pruebas/medir.cpp`.

## In English

Polytheist is a multi-effect VST3 plugin for Windows: 34 effects you arrange in any order in a single row, plus a guitar pedalboard, a mastering section and hundreds of presets.

**Install:** download the ZIP from the link above, extract it and copy the whole `VST3/Polytheist.vst3` folder to `C:\Program Files\Common Files\VST3`. Then rescan plugins in your DAW.

**Use:**

1. Put it as an effect on the track you want to change.
2. In **Main**, search for an effect and drag it into a slot. Sound goes from left to right; drag the strips to change the order.
3. Double-click a strip to see all its controls in **Edit**.
4. For guitar, open **Pedalboard** and add pedals and amps. There are 30 ready-made boards.
5. To start from something ready-made, choose a preset at the top or in each effect.

**Mastering:** put it last on your master track, open **Master** and analyze the song. It recommends a preset for its genre and loudness.

**Your own presets** are saved as files in `Documents/Polytheist`, for one effect, the whole row or the master.

All the classic-gear models are our own approximations, built from public information and not affiliated with any brand.

**Language:** the plugin opens in English. The **Español** button at the top switches it to Spanish.

## Licencia

[GNU AGPLv3](../LICENSE). Usa [JUCE](https://juce.com), que tiene su propia licencia.
