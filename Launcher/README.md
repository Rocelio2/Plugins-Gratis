# Olimpo

*English? [Jump to the English guide](#in-english).*

Son dos cosas con el mismo nombre:

- **Programa de Windows:** un estudio para hacer canciones completas con los plugins de esta página.
- **Plugin para tu DAW:** una biblioteca con todos los sonidos, para buscarlos, escucharlos y tocarlos en capas.

No hay que registrarse, y solo usa internet para descargar plugins.

![Olimpo](captura.png)

## Descarga

- **Programa de escritorio:** descarga [Olimpo 2.5.0 para PC](../../../releases/download/olimpo-v2.5.0/Olimpo-2.5.0-PC.zip), extrae la carpeta y abre `Olimpo.exe`. No se instala nada. Va firmado como SGOP con una firma propia, que Windows no reconoce, así que la primera vez puede mostrar un aviso: **Más información → Ejecutar de todas formas**.
- **Plugin para tu DAW:** descarga [Olimpo 2.5.0 VST3](../../../releases/download/olimpo-v2.5.0/Olimpo-2.5.0-VST3.zip), extráelo y copia la carpeta `VST3/Olimpo.vst3` completa a `C:\Program Files\Common Files\VST3`. Después vuelve a escanear los plugins.

## Cómo se usa

- [El plugin para tu DAW](#el-plugin-para-tu-daw)
- [El programa de escritorio](#el-programa-de-escritorio)

## Idioma

El programa de escritorio usa el idioma de Windows: español si tu PC está en español, e inglés en los demás casos. Se cambia en **Proyecto → Idioma**.

El plugin se abre en inglés, y se cambia a español en **Más**. El cambio vale para todos los plugins de esta página.

## El plugin para tu DAW

![Olimpo como plugin](captura-plugin.png)

1. Ponlo en una pista de instrumento.
2. Haz clic en un sonido de la lista: suena una frase corta y sus instrumentos se abren como pestañas. Al elegir otro, las pestañas cambian.
3. Tócalo con tu teclado MIDI, con las teclas de abajo o con las letras del ordenador.

Todos sus instrumentos ya vienen dentro: no hay que instalar nada más.

### Biblioteca

- Hay 529 sonidos y 12 combinaciones ya hechas. Escribe para buscar, o filtra por instrumento, tipo y estilo. Hay también pianos, pads, plucks, campanas y bajos de pop, trap, house, progressive house y synthwave.
- La estrella guarda un sonido en **Favoritos**. **Guardar** crea uno tuyo, con todas sus capas y efectos.
- Las flechas de arriba pasan al sonido anterior o al siguiente.
- En **SoundFonts** eliges la carpeta donde tienes tus `.sf2`.

### Capas y efectos

- Con **+ Capa** suenan hasta ocho instrumentos a la vez. Cada uno tiene volumen, lado, octava, canal MIDI y su zona del teclado.
- **Repartir el teclado** da un trozo de teclas a cada capa.
- **Efectos**, arriba, abre [Polytheist](../Polytheist) completo dentro de Olimpo.
- **Abrir** muestra el instrumento completo, con todas sus perillas.

### Pestañas

Al elegir un instrumento en la lista de la izquierda, o al pulsar **Abrir**, se abre en una pestaña dentro de la misma ventana de Olimpo. Puedes tener varias a la vez, también de efectos como Hermes.

Arrastra una pestaña fuera de Olimpo para que tenga su propia ventana.

### Hermes, para tu voz

[Hermes](../Hermes) está en la lista como un instrumento más. Para cambiar una voz de tu proyecto, envía esa pista a la entrada **Voz** de Olimpo desde tu DAW.

### ADSR

**Ataque, Caída, Sostener y Soltar** mueven la envolvente real del instrumento elegido. Si un instrumento no tiene alguna de las cuatro, esa perilla sale apagada.

### Las seis perillas

**Brillo, Cuerpo, Calor, Movimiento, Eco y Espacio** sirven para cualquier sonido, y puedes automatizarlas desde tu DAW.

### Proyectos de versiones anteriores

Si usaste el plugin con pistas, tu proyecto se abre con la vista de antes. El botón **Pasarlo al Olimpo nuevo** lo convierte.

## El programa de escritorio

1. Elige una **plantilla** (reguetón, pop, videojuego de acción, relajada y más) o empieza en blanco.
2. Arrastra un instrumento desde **VST**, a la derecha, hasta la canción: se crea su pista. Los que te falten están en **Descargar**.
   La primera de la lista es la **Biblioteca de sonidos**: todos los sonidos de Olimpo, con sus capas y sus efectos, dentro de una pista. Viene de fábrica, como los demás instrumentos de Olimpo.
3. Haz doble clic en la pista para escribir sus notas, o abre el **Piano roll**. Con las teclas **A S D F G H J K L** tocas la pista elegida.
4. Pulsa la barra espaciadora o Enter para escuchar.
5. Pulsa **Exportar**.

En la barra de abajo están play, grabar, los botones **<<** y **>>** para moverte por compases, el tempo, el compás, la escala del proyecto, el metrónomo y el bucle. En el tempo, pon el ratón sobre los enteros o sobre los decimales y gira la rueda: cambia solo esa parte.

### La ventana

- A la derecha, **VST** tiene los instrumentos y efectos, y **Audios** busca tus sonidos: un clic los escucha y luego los arrastras a la canción.
- En **Audios**, cada carpeta se abre debajo de su nombre, y puedes tener varias abiertas a la vez.
- El mixer y el piano roll comparten el sitio de abajo: al abrir uno se aparta el otro. **Piano roll**, **Mixer**, **Audios** y **VST** muestran u ocultan cada panel.
- Arrastra el mixer o el piano roll por su título y se convierte en una ventana. Con **Audios** y **VST**, arrastra su botón. Para devolverlo, ciérralo.
- **F11** pone la pantalla completa.

### La canción

- Arrastra los clips para moverlos y su borde derecho para alargarlos. **Ctrl+C**, **Ctrl+X** y **Ctrl+V** copian, cortan y pegan; **Ctrl+D** duplica y **Supr** borra.
- El clic derecho sobre un clip, una pista o un hueco muestra todo lo que puedes hacer ahí. También copia y pega pistas enteras.
- Arrastra un cuadro desde un hueco para elegir varios clips, aunque estén en pistas distintas. **Ctrl** + clic suma o quita uno y **Ctrl+A** los elige todos. Se mueven, copian, duplican y borran juntos.
- **Ajuste** elige las divisiones: compases, 1/2, 1/4, 1/8, 1/16 o tresillos. El **imán** hace que los clips se peguen a ellas, y la **tijera** parte un clip donde haces clic.
- Cada pista muestra el nombre de su instrumento y sus efectos. Un clic los abre y la **x** los quita.
- Arrastra sobre los números de arriba para marcar un bucle.
- Muévete con las barras o con la rueda. **Ctrl** + rueda, la rueda sobre los números o los botones **−** y **+** acercan o alejan, también en el piano roll; **Mayús** + rueda va hacia los lados.
- En el menú de un audio, **Trocear con Dioniso** lo corta en trozos que puedes tocar.

### Mixer

- Hay 40 canales y el Master. Cada pista entra sola en uno, y puedes cambiarlo en la propia pista.
- Todos salen al Master. El cable de cada canal muestra adónde va: cámbialo para juntar varios en un grupo.
- Cada canal muestra sus efectos. Añádelos ahí, o con **+ fx** en la pista. La **x** quita un efecto.

### Automatización

1. Mueve el mando que quieras automatizar y pulsa **+ Pista → Automatización**, o elígelo en la lista.
2. Aparece una pista con una curva dentro de la canción. Cambia su forma ahí mismo.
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
- El **arpegiador** reparte los acordes de 26 formas. Siempre guarda los acordes originales, así que puedes cambiar un arpegio ya hecho o deshacerlo.
- **Humanizar** hace que un acorde suene tocado a mano. Una perilla separa sus notas y la otra cambia su volumen. Una nota queda siempre a tiempo, para que el acorde no se salga del ritmo.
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

## In English

Olimpo is two things with the same name:

- **Windows program:** a studio for making complete songs with the plugins on this page.
- **Plugin for your DAW:** a library with every sound, to search, hear and layer.

**Download**

- [Olimpo for PC](../../../releases/download/olimpo-v2.5.0/Olimpo-2.5.0-PC.zip): extract the folder and open `Olimpo.exe`. Nothing gets installed. The first time, Windows may show a warning because the signature is our own: choose **More info → Run anyway**.
- [Plugin for your DAW](../../../releases/download/olimpo-v2.5.0/Olimpo-2.5.0-VST3.zip): copy the whole `VST3/Olimpo.vst3` folder to `C:\Program Files\Common Files\VST3` and rescan your plugins.

**The plugin**

1. Put it on an instrument track and click a sound in the list. It plays a short phrase and its instruments open as tabs.
2. Play it with a MIDI keyboard, the keys at the bottom or your computer keyboard.
3. Use **ADSR** to change the instrument's envelope, and the six macro knobs for the overall sound.
4. Press **Effects** to open Polytheist. Hermes, for voices, is in the instrument list.

All its instruments are built in: there is nothing else to install.

**The Windows program**

1. Choose a template or start from scratch.
2. Drag an instrument from **VST**, on the right, to the song.
3. Double-click the track to write its notes.
4. Press the space bar to listen, and **Export** when you finish.

It has a 40-channel mixer, automation, recording with sounds by genre, scales and chords explained, and it reads the VST3 plugins you already have installed.

**Language:** the Windows program follows your Windows language: Spanish or English. Change it in the **Project** menu. The plugin opens in English; change it in **More**.

## Licencia

[GNU AGPLv3](../LICENSE). Usa [JUCE](https://juce.com), que tiene su propia licencia, y [TinySoundFont](https://github.com/schellingb/TinySoundFont) (MIT).
