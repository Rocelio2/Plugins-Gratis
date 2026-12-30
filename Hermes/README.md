# Hermes

*English? [Jump to the English guide](#in-english).*

Un modulador de voz: cambia el tono, la formante y la velocidad, convierte una voz en otra, la hace cantar como un robot o la vuelve la de un dios. Funciona como programa de Windows y como plugin. También viene dentro de [Olimpo](../Launcher).

![Hermes](captura.png)

## Descarga

- **Programa de escritorio:** descarga [Hermes.exe](../../../releases/download/hermes-v1.3.0/Hermes.exe) y ábrelo. Es un solo archivo y no se instala nada. Va firmado como SGOP con una firma propia, que Windows no reconoce, así que la primera vez puede mostrar un aviso: **Más información → Ejecutar de todas formas**.
- **Plugin para tu DAW:** descarga [Hermes 1.3.0 VST3](../../../releases/download/hermes-v1.3.0/Hermes-1.3.0-VST3.zip), extráelo y copia la carpeta `VST3/Hermes.vst3` completa a `C:\Program Files\Common Files\VST3`. Después vuelve a escanear los plugins.

## Cómo se usa

1. Elige tu micrófono y pulsa **Grabar**. Pulsa otra vez para terminar. También puedes soltar un audio en la ventana.
2. Elige una voz en **Presets**, arriba. Hay 140: dioses, demonios, robots, personajes, voces para cantar, vocoder y talk box para hombre y para mujer, reverbs, aparatos y cambios de voz.
3. Mueve las perillas mientras suena.
4. Pulsa **Exportar** y elige MP3, WAV, FLAC u OGG.

Tu grabación no se modifica: puedes cambiar de voz las veces que quieras.

### Presets

Cada botón de arriba abre una clase de voz: **Dioses**, **Demonios**, **Robots**, **Personajes** y **Más**. Las flechas pasan a la anterior y a la siguiente.

Para crear los tuyos:

1. Deja la voz como te guste y pulsa **Guardar preset**.
2. Escribe un nombre. Lo encuentras en **Mis presets**.

Cada preset es un archivo `.hermes` en `Documentos/Hermes`, y puedes compartirlo. Para añadir el de otra persona, suéltalo en la ventana o usa **Mis presets → Añadir un preset de un archivo**.

### Encender y apagar

Cada parte tiene un botón redondo. **Con luz** se está usando; **sin luz** no hace nada. Un punto de color en una pestaña avisa de que ahí hay algo encendido.

- La barra **Mezcla** de cada efecto elige cuánto se oye del efecto y cuánto del sonido sin él.
- **Apagar todo**, arriba, deja tu voz tal cual. Al pulsarlo otra vez, todo vuelve a como estaba.

**Escucharme** cambia tu voz mientras hablas. Usa auriculares para que no se acople.

### Voz

| Perilla | Qué hace |
| --- | --- |
| Tono | Sube o baja la voz sin cambiar su velocidad |
| Formante | Cambia el tamaño de la garganta: más grande o más pequeña, sin mover el tono |
| Velocidad | Habla más rápido o más lento, con el mismo tono. Solo con grabaciones |
| Cinta | Cambia la velocidad y el tono a la vez |
| Afinar | Lleva tu voz a las notas de la escala de abajo. Con **Tarda** en 0 suena muy robótico; más alto, casi no se nota |
| Tipo de audio | **Voz sola** para alguien hablando o cantando; **Con música** para canciones o varias voces. En automático, Hermes lo decide al cargar el audio |

### Limpiar ruido

En la pestaña **Voz**, quita el ventilador, el soplido o la calle mientras hablas:

- **Tipo de ruido:** **Constante** para ventilador, soplido o zumbido. **Todo, con IA** quita también teclado, golpes y calle. Es solo para voz sin música y gasta más procesador. La IA va dentro de Hermes: no usa internet ni envía tu voz a ningún sitio.
- **Limpiar:** cuánto ruido quita. Con 60 % suele bastar.
- **Cuidar agudos:** devuelve el brillo de la voz que la limpieza se llevaría. Solo con ruido constante.
- **Mezcla:** junta la voz limpia con la original.
- **Oír lo que quita:** suena solo el ruido eliminado. Si oyes tu voz ahí, baja **Limpiar**.

Funciona con grabaciones y con el micrófono. Una grabación larga tarda un poco en limpiarse; mientras tanto se oye sin limpiar.

**De hombre a mujer** y **De mujer a hombre** miden tu grabación y la cambian lo justo. En la pestaña **Voces**, las octavas, la doble voz y el coro de hasta ocho voces suman copias de la tuya.

### Vocoder y talk box

El vocoder hace hablar a un sintetizador con tu voz. El talk box imita el instrumento del tubo en la boca. Los dos necesitan notas, y en **Notas** eliges de dónde salen:

- **Teclado:** las tocas en el teclado de abajo o con uno MIDI.
- **Siguen mi voz:** Hermes escucha la nota que cantas y añade el acorde.
- **Acorde fijo:** siempre el mismo.

Hay presets hechos para voz de hombre y para voz de mujer. **Oír solo el vocoder** y **Oír solo el talk box** apagan los otros sonidos de la mezcla.

Para que el vocoder se entienda mejor, sube **Claridad**, **Eses** y **Bandas**, y baja **Soltar**. Para uno antiguo, al revés. En el talk box, sube **Consonantes** y toca una nota a la vez. Los dos funcionan mejor si hablas claro y cerca del micrófono; con voces agudas, baja una octava las notas.

Con **Grabar notas**, lo que toques mientras suena la voz se queda guardado y sale al exportar.

### Mezcla y efectos

A la derecha están el volumen y el paneo de la voz, el vocoder, el talk box y la voz original: puedes usarlos a la vez.

- **Efectos:** voz metálica, megáfono, saturación, compresor, trémolo, filtro, lo-fi, tartamudeo, puerta y suavizar eses.
- **Espacio:** delay, siete tipos de reverb, brillo celestial, chorus, flanger, phaser y ancho. **Apartarse** baja la reverb mientras hablas.
- **Pulir:** un ecualizador y un compresor sencillos, al final de todo, para que la voz suene mejor. Cada uno tiene sus presets y su botón. El compresor es suave a propósito: nunca aprieta más de 6 dB.

### Dentro de un DAW

Pon Hermes como efecto en la pista de la voz. Para tocar el vocoder, envíale notas MIDI. Si grabas o cargas un audio en Hermes, **Seguir la canción** lo reproduce junto con tu proyecto.

## Idioma

Hermes se abre en inglés. Para verlo en español, pulsa **Español** arriba. El cambio vale para todos los plugins de Olimpo de tu ordenador.

## In English

Hermes is a voice changer: pitch, formant, speed, male to female and back, vocoder, talk box, choirs, gods, demons and robots. It runs as a Windows program and as a plugin.

**Download:** [Hermes.exe](../../../releases/download/hermes-v1.3.0/Hermes.exe) needs no installation. The first time, Windows may show a warning because the signature is our own: choose **More info → Run anyway**. For your DAW, download the [VST3](../../../releases/download/hermes-v1.3.0/Hermes-1.3.0-VST3.zip) and copy the whole `VST3/Hermes.vst3` folder to `C:\Program Files\Common Files\VST3`.

**Use:**

1. Choose your microphone and press **Record**. Press it again to stop. You can also drop audio onto the window.
2. Choose a voice in **Presets**, at the top. There are 140: gods, demons, robots, characters, singing, vocoder, talk box and more.
3. Turn the knobs while it plays.
4. Press **Export** and choose MP3, WAV, FLAC or OGG.

**Your own presets:** press **Save preset** and give it a name. It appears in **My presets**, and it is saved as a `.hermes` file in `Documents/Hermes` that you can share. To add someone else's, drop the file onto the window.

**In a DAW:** put Hermes as an effect on the voice track. To play the vocoder, send MIDI notes to it.

**Language:** Hermes opens in English. The **Español** button at the top switches it to Spanish.

## Licencia

[GNU AGPLv3](../LICENSE). Usa [JUCE](https://juce.com), que tiene su propia licencia, y [DeepFilterNet](https://github.com/Rikorose/DeepFilterNet) de Hendrik Schröter, con [licencia MIT](ia/LICENCIA-DeepFilterNet.txt).
