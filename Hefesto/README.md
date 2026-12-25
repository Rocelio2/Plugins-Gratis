# Hefesto

Crea tus propios kicks, cajas, claps, hats y subidas, y móntalos en un secuenciador de pasos. Todo el sonido se genera al momento: no lleva grabaciones. También viene dentro de [Olimpo](../Launcher).

![Hefesto](captura.png)

## Instalación

1. Descarga [Hefesto 1.0.0](../../../releases/download/hefesto-v1.0.0/Hefesto-1.0.0-Windows.zip) y extrae el ZIP.
2. Copia la carpeta `VST3/Hefesto.vst3` completa a `C:\Program Files\Common Files\VST3`.
3. Vuelve a escanear los plugins en tu DAW.

## Cómo se usa

1. Elige un kit arriba a la derecha: pone ocho sonidos, un ritmo y un tempo.
2. Pulsa **Tocar**. Si tu DAW está reproduciendo, Hefesto sigue la canción.
3. Haz clic en las casillas para poner o quitar golpes. Arrastra una casilla hacia arriba o hacia abajo para cambiar su fuerza, y hacia los lados para pintar varias.
4. Haz clic en un sonido de la izquierda para escucharlo y cambiarlo con las perillas.

Hay ocho patrones, de la **A** a la **H**, de 16 o 32 pasos.

## Sonidos

Hay 48 sonidos hechos: kicks de EDM, house, techno, reguetón, hardcore, trap, funk, rock y más; cajas, claps, hats, platos, toms y subidas normales e invertidas.

| Perilla | Qué hace |
| --- | --- |
| Tono, Caída | Altura y duración |
| Golpe, Tiempo golpe | Cuánto baja el tono al empezar, y en cuánto tiempo |
| Clic, Ruido, Brillo | El ataque, el aire y lo abierto que suena |
| Saturación | Calienta o destroza el sonido |
| Comp. paralela | Suma una copia muy comprimida: más cuerpo sin perder el golpe |
| Reverb 80s | Reverb grande que se corta de golpe. **Corte reverb** decide cuándo; al máximo se apaga sola |
| Largo | Duración de las subidas, en compases |

Para usar un sample propio, arrástralo sobre un sonido o pulsa **Cargar sample**. Se guarda dentro del proyecto.

## Desde el teclado

Las notas de **C1** a **G1** tocan los ocho sonidos. Con el secuenciador en **Con notas**, las notas de **C3** a **G3** hacen sonar los patrones A a H mientras duran: así se cambia de ritmo a lo largo de la canción.

## Licencia

[GNU AGPLv3](../LICENSE). Usa [JUCE](https://juce.com), que tiene su propia licencia.
