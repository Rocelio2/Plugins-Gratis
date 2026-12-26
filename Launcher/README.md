# Olimpo

Un estudio para hacer canciones completas con los plugins de esta página. Funciona como programa de Windows y como plugin dentro de tu DAW. No hay que registrarse, y solo usa internet para descargar plugins.

![Olimpo](captura.png)

## Descarga

- **Programa de escritorio:** descarga [Olimpo 2.0.0 para PC](../../../releases/download/olimpo-v2.0.0/Olimpo-2.0.0-PC.zip), extrae la carpeta y abre `Olimpo.exe`. No se instala nada. Va firmado como SGOP con una firma propia, que Windows no reconoce, así que la primera vez puede mostrar un aviso: **Más información → Ejecutar de todas formas**.
- **Plugin para tu DAW:** descarga [Olimpo 2.0.0 VST3](../../../releases/download/olimpo-v2.0.0/Olimpo-2.0.0-VST3.zip), extráelo y copia la carpeta `VST3/Olimpo.vst3` completa a `C:\Program Files\Common Files\VST3`. Después vuelve a escanear los plugins.

## Cómo se usa

1. Elige una **plantilla** (reguetón, pop, videojuego de acción, relajada y más) o empieza en blanco. Las plantillas ponen pistas con nombre y color; el sonido lo eliges tú.
2. Arrastra un instrumento desde **Sonidos**, a la derecha, hasta una pista. [Hefesto](../Hefesto), el de los ritmos, y [Dioniso](../Dioniso), el sampler, ya vienen dentro. Los demás se descargan en **Plugins**.
3. Haz doble clic en una pista para crear un clip y escribir sus notas. Con las teclas **A S D F G H J K L** tocas la pista elegida.
4. Pulsa la barra espaciadora para escuchar.
5. Pulsa **Exportar**.

Arriba están tocar, grabar, el metrónomo, el bucle, el tempo y el compás. Dentro de un DAW, Olimpo sigue su tempo, su compás y su botón de reproducir.

### La ventana

- **Audios**, a la izquierda, busca tus sonidos: un clic los escucha y luego los arrastras a la canción. Pulsa la estrella de una carpeta para tenerla siempre a mano.
- **Sonidos**, a la derecha, tiene los instrumentos y efectos, separados de los audios.
- Abajo están las notas, los instrumentos y efectos de la pista, el mixer y la automatización.
- Arrastra el botón de cualquier panel fuera de Olimpo y se convierte en una ventana. Para devolverlo, arrástralo a su sitio o ciérralo.

### La canción

- Arrastra los clips para moverlos y su borde derecho para alargarlos. **Ctrl+D** duplica, **Supr** borra y el clic derecho muestra más opciones.
- **Ajuste** elige a qué se pegan los clips: compases, 1/2, 1/4, 1/8, 1/16 o tresillos.
- Arrastra sobre los números de arriba para marcar un bucle.
- La rueda mueve la vista. **Ctrl** + rueda acerca o aleja; **Mayús** + rueda va hacia los lados.
- En el menú de un audio, **Trocear con Dioniso** lo corta en trozos que puedes tocar.

### Mixer

- Hay 40 canales y el Master. Cada pista entra sola en uno, y puedes cambiarlo en la propia pista.
- Todos salen al Master. El cable de cada canal muestra adónde va: cámbialo para juntar varios en un grupo.
- Cada canal muestra sus efectos. Añádelos ahí, o con **+ fx** en la pista.

### Automatización

1. Mueve el mando que quieras automatizar y pulsa **+ Pista → Automatización**, o elígelo en la lista.
2. Aparece una pista con una curva. Cambia su forma ahí mismo, o haz doble clic para verla en grande.
3. Una curva puede mover varios mandos a la vez, cada uno con su recorrido.

### Proyectos

Puedes tener varios abiertos, cada uno en su pestaña. En el programa de escritorio se guardan en la carpeta `Proyectos`, y cada pocos minutos se guarda una copia sola. Para volver a uno, usa **Proyecto → Abrir reciente**.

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

Además, junto a `Olimpo.exe` hay cinco carpetas. Lo que pongas en las tres primeras aparece solo en Olimpo, sin reiniciarlo:

| Carpeta | Para qué |
| --- | --- |
| `Plugins` | Tus plugins VST3 de 64 bits |
| `SoundFonts` | Tus archivos `.sf2` |
| `Audios` | Tus sonidos: WAV, MP3, FLAC, OGG o AIFF |
| `Proyectos` | Una carpeta por canción, con tus grabaciones y los sonidos que usa |
| `Exportaciones` | Lo que exportas, en una carpeta por canción |

Olimpo prueba cada plugin aparte antes de usarlo, para que uno estropeado no lo cierre. Algunos plugins de otras marcas necesitan su propio instalador para funcionar.

### Las notas

- Clic para poner una nota, arrastrar para moverla, su borde para alargarla y clic derecho para borrarla.
- **Ctrl** + arrastrar elige varias. **Ctrl+C** y **Ctrl+V** las copian.
- Las notas de la escala se ven más claras. **Solo la escala** impide salirse y **Corregir a escala** arregla lo escrito.
- Elige un acorde en la lista y cada clic lo pone completo.
- La lista de **ritmos** pone bajos, acordes y baterías típicos para que los cambies a tu gusto.
- El **arpegiador** reparte los acordes de varias formas, y **Azar** cambia un poco la fuerza y el tiempo para que suene menos a máquina.
- Las divisiones van de un compás a 1/32, con tresillos.
- Con **Solo la escala**, el teclado del ordenador toca únicamente las notas de la escala.
- Los instrumentos de Olimpo tienen también su propio piano roll: ábrelos, escribe y arrastra las notas a la canción.

### Instrumentos y efectos

- Una pista puede tener varios instrumentos, incluso repetidos. **Todos juntos** los combina; **Repartir teclado** da a cada uno su parte, y con la barra de cada uno decides qué notas toca.
- Cada pista y cada instrumento tienen su volumen y su paneo. Doble clic en el paneo lo devuelve al centro.
- [Polytheist](../Polytheist) y [Hermes](../Hermes), el modulador de voz, ya vienen dentro y se pueden poner en una pista o en toda la canción. En una pista con notas, el vocoder de Hermes las toca.
- **Congelar** guarda el sonido de la pista y saca sus plugins de la memoria. Pulsa otra vez para volver a editarla.

### Escalas y acordes

22 escalas y 33 acordes explicados: cómo suenan, cuándo usarlos y con qué tener cuidado. Cada escala trae secuencias de acordes que puedes escuchar y poner en tu pista. En **Guía** hay consejos para melodías, bajos, baterías y para ordenar una canción.

### Exportar

Pulsa **Exportar** y marca todo lo que quieras sacar de una vez:

- **Qué:** la mezcla, cada pista, cada canal del mixer y las notas en MIDI.
- **Trozo:** toda la canción, el bucle o de un compás a otro.
- **Formato:** WAV, AIFF, FLAC, MP3 u OGG, con su calidad y su frecuencia.
- **Extras:** volumen al tope, con o sin los efectos del Master.

Después puedes arrastrar los archivos desde debajo de la canción hasta tu DAW. En el plugin, los samples y las grabaciones van a `Documentos\Olimpo`.

## Licencia

[GNU AGPLv3](../LICENSE). Usa [JUCE](https://juce.com), que tiene su propia licencia, y [TinySoundFont](https://github.com/schellingb/TinySoundFont) (MIT).
