# Hermes

Un modulador de voz: cambia el tono, la formante y la velocidad, convierte una voz en otra, la hace cantar como un robot o la vuelve la de un dios. Funciona como programa de Windows y como plugin. También viene dentro de [Olimpo](../Launcher).

![Hermes](captura.png)

## Descarga

- **Programa de escritorio:** descarga [Hermes.exe](../../../releases/download/hermes-v1.1.0/Hermes.exe) y ábrelo. Es un solo archivo y no se instala nada. Va firmado como SGOP con una firma propia, que Windows no reconoce, así que la primera vez puede mostrar un aviso: **Más información → Ejecutar de todas formas**.
- **Plugin para tu DAW:** descarga [Hermes 1.1.0 VST3](../../../releases/download/hermes-v1.1.0/Hermes-1.1.0-VST3.zip), extráelo y copia la carpeta `VST3/Hermes.vst3` completa a `C:\Program Files\Common Files\VST3`. Después vuelve a escanear los plugins.

## Cómo se usa

1. Elige tu micrófono y pulsa **Grabar**. Pulsa otra vez para terminar. También puedes soltar un audio en la ventana.
2. Elige una voz en la lista de arriba. Hay 106: dioses, personajes, voces para cantar, vocoder y talk box para hombre y para mujer, reverbs, aparatos y cambios de voz.
3. Mueve las perillas mientras suena.
4. Pulsa **Exportar** y elige MP3, WAV, FLAC u OGG.

Tu grabación no se modifica: puedes cambiar de voz las veces que quieras.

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

- **Limpiar:** cuánto ruido quita. Con 60 % suele bastar.
- **Cuidar agudos:** devuelve el brillo de la voz que la limpieza se llevaría.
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

## Licencia

[GNU AGPLv3](../LICENSE). Usa [JUCE](https://juce.com), que tiene su propia licencia.
