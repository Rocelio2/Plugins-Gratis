# Hermes

Un modulador de voz: cambia el tono, la formante y la velocidad, convierte una voz en otra, la hace cantar como un robot o la vuelve la de un dios. Funciona como programa de Windows y como plugin. También viene dentro de [Olimpo](../Launcher).

![Hermes](captura.png)

## Descarga

- **Programa de escritorio:** descarga [Hermes.exe](../../../releases/download/hermes-v1.0.0/Hermes.exe) y ábrelo. Es un solo archivo y no se instala nada. Va firmado como SGOP con una firma propia, que Windows no reconoce, así que la primera vez puede mostrar un aviso: **Más información → Ejecutar de todas formas**.
- **Plugin para tu DAW:** descarga [Hermes 1.0.0 VST3](../../../releases/download/hermes-v1.0.0/Hermes-1.0.0-VST3.zip), extráelo y copia la carpeta `VST3/Hermes.vst3` completa a `C:\Program Files\Common Files\VST3`. Después vuelve a escanear los plugins.

## Cómo se usa

1. Elige tu micrófono y pulsa **Grabar**. Pulsa otra vez para terminar. También puedes soltar un audio en la ventana.
2. Elige una voz en la lista de arriba. Hay 40: dioses, personajes, vocoder, talk box y cambios de voz.
3. Mueve las perillas mientras suena.
4. Pulsa **Exportar** y elige MP3, WAV, FLAC u OGG.

Tu grabación no se modifica: puedes cambiar de voz las veces que quieras.

**Escucharme** cambia tu voz mientras hablas. Usa auriculares para que no se acople.

### Voz

| Perilla | Qué hace |
| --- | --- |
| Tono | Sube o baja la voz sin cambiar su velocidad |
| Formante | Cambia el tamaño de la garganta: más grande o más pequeña, sin mover el tono |
| Velocidad | Habla más rápido o más lento, con el mismo tono. Solo con grabaciones |
| Cinta | Cambia la velocidad y el tono a la vez |

**De hombre a mujer** y **De mujer a hombre** miden tu grabación y la cambian lo justo. Las octavas, la doble voz y el coro de hasta ocho voces suman copias de la tuya.

### Vocoder y talk box

El vocoder hace hablar a un sintetizador con tu voz. El talk box imita el instrumento del tubo en la boca. Los dos necesitan notas, y en **Notas** eliges de dónde salen:

- **Teclado:** las tocas en el teclado de abajo o con uno MIDI.
- **Siguen mi voz:** Hermes escucha la nota que cantas y añade el acorde.
- **Acorde fijo:** siempre el mismo.

Con **Grabar notas**, lo que toques mientras suena la voz se queda guardado y sale al exportar.

### Mezcla y efectos

A la derecha están el volumen y el paneo de la voz, el vocoder, el talk box y la voz original: puedes usarlos a la vez. En **Efectos** hay reverb, delay, saturación, compresor, radio, robot y trémolo.

### Dentro de un DAW

Pon Hermes como efecto en la pista de la voz. Para tocar el vocoder, envíale notas MIDI. Si grabas o cargas un audio en Hermes, **Seguir la canción** lo reproduce junto con tu proyecto.

## Licencia

[GNU AGPLv3](../LICENSE). Usa [JUCE](https://juce.com), que tiene su propia licencia.
