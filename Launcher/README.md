# Olimpo

Un estudio para hacer canciones completas con los plugins de esta página. Funciona como programa de Windows y como plugin dentro de tu DAW. No hay que registrarse, y solo usa internet para descargar plugins.

![Olimpo](captura.png)

## Descarga

- **Programa de escritorio:** descarga [Olimpo.exe](../../../releases/download/olimpo-v1.0.0/Olimpo.exe) y ábrelo. No se instala nada. No está firmado, así que Windows puede mostrar un aviso: **Más información → Ejecutar de todas formas**.
- **Plugin para tu DAW:** descarga [Olimpo 1.0.0 VST3](../../../releases/download/olimpo-v1.0.0/Olimpo-1.0.0-VST3.zip), extráelo y copia la carpeta `VST3/Olimpo.vst3` completa a `C:\Program Files\Common Files\VST3`. Después vuelve a escanear los plugins.

## Cómo se usa

1. En **Plugins**, descarga los instrumentos que quieras. Olimpo los copia a la carpeta VST3, así que también sirven en cualquier DAW. Windows pedirá permiso.
2. En **Canción**, pulsa **+ Pista** y elige un instrumento, un ritmo o un sample. [Hefesto](../Hefesto), el de los ritmos, ya viene dentro.
3. Haz doble clic en una pista para crear un clip y escribir sus notas.
4. Pulsa la barra espaciadora para escuchar.
5. Pulsa **Exportar WAV** y elige dónde guardarlo.

Dentro de un DAW, Olimpo sigue su tempo y su botón de reproducir.

### La canción

- Arrastra los clips para moverlos y su borde derecho para alargarlos. **Ctrl+D** duplica, **Supr** borra y el clic derecho muestra más opciones.
- Arrastra sobre los números de arriba para marcar un bucle.
- La rueda mueve la vista. **Ctrl** + rueda acerca o aleja; **Mayús** + rueda va hacia los lados.
- Suelta archivos de audio sobre la canción para usarlos como samples.
- **Grabar** guarda lo que toques con un teclado MIDI en la pista elegida.

### Las notas

- Clic para poner una nota, arrastrar para moverla, su borde para alargarla y clic derecho para borrarla.
- **Ctrl** + arrastrar elige varias. **Ctrl+C** y **Ctrl+V** las copian.
- Las notas de la escala se ven más claras. **Solo la escala** impide salirse y **Corregir a escala** arregla lo escrito.
- Elige un acorde en la lista y cada clic lo pone completo.

### Instrumentos y efectos

- Una pista puede tener varios instrumentos, incluso repetidos. **Todos juntos** los combina; **Repartir teclado** da a cada uno su parte, y con la barra de cada uno decides qué notas toca.
- [Polytheist](../Polytheist) se puede poner en una pista o en toda la canción.
- **Congelar** guarda el sonido de la pista y saca sus plugins de la memoria. Pulsa otra vez para volver a editarla.

### Escalas y acordes

22 escalas y 33 acordes explicados: cómo suenan, cuándo usarlos y con qué tener cuidado. Cada escala trae secuencias de acordes que puedes escuchar y poner en tu pista. En **Guía** hay consejos para melodías, bajos, baterías y para ordenar una canción.

### Exportar

Puedes exportar toda la canción, el bucle, una pista o cada pista por separado, en WAV de 24 bits. El archivo aparece debajo de la canción: arrástralo desde ahí a una pista de tu DAW.

Las canciones y los samples se guardan en `Documentos\Olimpo`.

## Licencia

[GNU AGPLv3](../LICENSE). Usa [JUCE](https://juce.com), que tiene su propia licencia.
