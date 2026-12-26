# Olimpo

Un estudio para hacer canciones completas con los plugins de esta página. Funciona como programa de Windows y como plugin dentro de tu DAW. No hay que registrarse, y solo usa internet para descargar plugins.

![Olimpo](captura.png)

## Descarga

- **Programa de escritorio:** descarga [Olimpo 1.1.0 para PC](../../../releases/download/olimpo-v1.1.0/Olimpo-1.1.0-PC.zip), extrae la carpeta y abre `Olimpo.exe`. No se instala nada. Va firmado como SGOP con una firma propia, que Windows no reconoce, así que la primera vez puede mostrar un aviso: **Más información → Ejecutar de todas formas**.
- **Plugin para tu DAW:** descarga [Olimpo 1.1.0 VST3](../../../releases/download/olimpo-v1.1.0/Olimpo-1.1.0-VST3.zip), extráelo y copia la carpeta `VST3/Olimpo.vst3` completa a `C:\Program Files\Common Files\VST3`. Después vuelve a escanear los plugins.

## Cómo se usa

1. En **Plugins**, descarga los instrumentos que quieras. Olimpo los copia a la carpeta VST3, así que también sirven en cualquier DAW. Windows pedirá permiso.
2. En **Canción**, pulsa **+ Pista** y elige un instrumento, un ritmo o un sample. [Hefesto](../Hefesto), el de los ritmos, ya viene dentro.
3. Haz doble clic en una pista para crear un clip y escribir sus notas.
4. Pulsa la barra espaciadora para escuchar.
5. Pulsa **Exportar**, elige el formato y dónde guardarlo.

Dentro de un DAW, Olimpo sigue su tempo y su botón de reproducir.

### La canción

- Arrastra los clips para moverlos y su borde derecho para alargarlos. **Ctrl+D** duplica, **Supr** borra y el clic derecho muestra más opciones.
- Arrastra sobre los números de arriba para marcar un bucle.
- La rueda mueve la vista. **Ctrl** + rueda acerca o aleja; **Mayús** + rueda va hacia los lados.
- Suelta archivos de audio sobre la canción para usarlos como samples.

### Grabar

Pulsa **Grabar** y elige qué vas a grabar:

- **General:** empieza a grabar al momento, sin efectos.
- **Voz, guitarra, bajo, bajo synth, sintetizador, teclado o piano:** elige un género y Olimpo pone los efectos por ti. Hay 16 géneros, y en la voz eliges masculina o femenina.

Graba con un micrófono, con un cable o con un teclado MIDI. El sonido se guarda limpio, así que puedes cambiar de género después: botón **...** de la pista → **Sonido por género**.

- **Escucharme** te deja oírte con los efectos puestos. Usa audífonos para que no se acople.
- En la voz, elige el tono de tu canción para que el afinador corrija mejor. Si no lo sabes, déjalo en **No lo sé**.
- Si tus tomas suenan tarde o adelantadas, corrígelo con **Ajustar toma**.

### Archivos MIDI

Suelta un `.mid` sobre la canción y elige con qué instrumento suena. Para guardar tus notas, usa **Exportar → Notas en MIDI**.

### Tus plugins y tu carpeta (solo en el programa de escritorio)

Olimpo lee solo los VST3 que ya tienes instalados, en las dos carpetas que usan todos los programas:

- `C:\Program Files\Common Files\VST3`
- `%LOCALAPPDATA%\Programs\Common\VST3`

Solo los lee: no los mueve ni los borra. La primera vez puede tardar unos minutos si tienes muchos.

Además, junto a `Olimpo.exe` hay cuatro carpetas. Lo que pongas en las tres primeras aparece solo en Olimpo, sin reiniciarlo:

| Carpeta | Para qué |
| --- | --- |
| `Plugins` | Tus plugins VST3 de 64 bits |
| `SoundFonts` | Tus archivos `.sf2` |
| `Audios` | Tus sonidos: WAV, MP3, FLAC, OGG o AIFF |
| `Exportaciones` | Una carpeta por canción, con lo exportado, el proyecto, tus grabaciones y los sonidos que usa |

Olimpo prueba cada plugin aparte antes de usarlo, para que uno estropeado no lo cierre. Algunos plugins de otras marcas necesitan su propio instalador para funcionar.

### Las notas

- Clic para poner una nota, arrastrar para moverla, su borde para alargarla y clic derecho para borrarla.
- **Ctrl** + arrastrar elige varias. **Ctrl+C** y **Ctrl+V** las copian.
- Las notas de la escala se ven más claras. **Solo la escala** impide salirse y **Corregir a escala** arregla lo escrito.
- Elige un acorde en la lista y cada clic lo pone completo.

### Instrumentos y efectos

- Una pista puede tener varios instrumentos, incluso repetidos. **Todos juntos** los combina; **Repartir teclado** da a cada uno su parte, y con la barra de cada uno decides qué notas toca.
- Cada pista y cada instrumento tienen su volumen y su paneo. Doble clic en el paneo lo devuelve al centro.
- [Polytheist](../Polytheist) y [Hermes](../Hermes), el modulador de voz, ya vienen dentro y se pueden poner en una pista o en toda la canción. En una pista con notas, el vocoder de Hermes las toca.
- **Congelar** guarda el sonido de la pista y saca sus plugins de la memoria. Pulsa otra vez para volver a editarla.

### Escalas y acordes

22 escalas y 33 acordes explicados: cómo suenan, cuándo usarlos y con qué tener cuidado. Cada escala trae secuencias de acordes que puedes escuchar y poner en tu pista. En **Guía** hay consejos para melodías, bajos, baterías y para ordenar una canción.

### Exportar

Puedes exportar toda la canción, el bucle, una pista o cada pista por separado, en MP3, WAV, FLAC u OGG. El archivo aparece debajo de la canción: arrástralo desde ahí a una pista de tu DAW.

En el programa de escritorio todo se guarda en la carpeta `Exportaciones`. En el plugin, los samples y las grabaciones van a `Documentos\Olimpo`.

## Licencia

[GNU AGPLv3](../LICENSE). Usa [JUCE](https://juce.com), que tiene su propia licencia, y [TinySoundFont](https://github.com/schellingb/TinySoundFont) (MIT).
