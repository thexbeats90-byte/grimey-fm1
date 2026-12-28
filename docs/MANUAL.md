# Manual

![Inicio](img/splash.png) ![Página de cortes](img/chop.png) ![Secuencia](img/seq.png)

GRIMEY es un sampler con su propia caja de discos: doce piezas oscuras de dos compases, originales, tocadas con
instrumentos reales grabados. El FM-1 elige un disco, lo frena, lo corta en 16 trozos y lo vuelve a montar.

## Empezar
| Control | Qué hace |
| --- | --- |
| **PLAY** | Tocar / parar |
| **HOME** | Otro loop: otro disco, otros cortes |
| **ALGORITHM** | Estilo: QUEENS (cortes secos), BUFFALO (casi entero, lento), LOOP (entero y ancho), BRUTAL (muy cortado) |
| **REC** | Modo SP: el loop completo y después cada capa sola, con un compás de silencio entre ellas |
| **SELECT** | Elegir capa: LOOP, GHOST, LEAD, STAB o DUST |
| **PRESETS** | El sonido de la capa elegida (abajo) |
| **SEL** | Silenciar la capa elegida |
| **OCT- / OCT+** | Octava de las teclas |

## Las capas
| Capa | Qué es | PRESETS | Las teclas |
| --- | --- | --- | --- |
| **LOOP** | El disco cortado | Los 12 discos | Blancas: los 16 trozos, como pads. Negras: el trozo de su izquierda, del revés |
| **GHOST** | El mismo disco detrás de sí mismo | REVERSE, OCTAVE, FREEZE, ECHO | El efecto, afinado |
| **LEAD** | Un solista que responde | FLUTE, TRUMPET, VIOLIN, CELESTE | Melodía |
| **STAB** | Golpes cortos | Cuatro trozos fuertes del disco | El golpe, afinado |
| **DUST** | Ruido de fondo | VINYL, TAPE, RAIN | Frenan la cinta mientras las mantienes |

Discos: CELESTE, GIALLO (clavecín), GALLOWS (piano), WIDOW (cuerdas), FOG (flauta y vibráfono), CHAPEL (órgano), NOIR
(trompeta con sordina), HARP, GLASS (salterio), REEDS (clarinete y oboe), SAX, TREMOR (trémolo).

## Las páginas
Cada botón cambia lo que hacen los cuatro knobs. Su nombre sale arriba.

| Botón | Knob 1 | Knob 2 | Knob 3 | Knob 4 |
| --- | --- | --- | --- | --- |
| **FX** | CUT | DRIVE | ECHO | ROOM |
| **ENV** | ATTACK | LENGTH (trozos cortos o enteros) | WIDTH | Volumen de la capa elegida |
| **ENV** otra vez | LOOP | GHOST | LEAD | STAB (volúmenes) |
| **LFO** | WOW | FLUTTER | TREMOLO | DUST |
| **GLO** | BPM | SWING | PITCH (como un disco: más lento, más grave) | BARS (1, 2, 4) |
| **ARP** | CHOP (cuánto corta) | REPEAT | REVERSE | HOLES (silencios) |
| **SEQ** | STEP | SLICE | PLAY: FWD, REV, OFF, HOLD | REPEAT (1, 2, 4) |
| **EDIT** | START (dónde empieza el disco) | TUNE | LOW CUT | LOCK (capa) |

**Montar tu propio corte:** pulsa SEQ, elige la capa LOOP y toca las teclas: cada una escribe su trozo en el paso actual y
pasa al siguiente. Si cambias el BPM y vuelves a tocar PITCH, el tempo ya no sigue al tono.

## Combinaciones con HOME y SAVE
- **HOME + ARP**: cortes nuevos solo para la capa elegida (en LOOP, el mismo disco cortado de otra forma).
- **HOME + SEL**: bloquear la capa. Con LOOP bloqueada, HOME cambia lo demás y conserva disco, tono y tempo.
- **HOME + OCT- / OCT+**: loop anterior / siguiente (los últimos 16).
- **SAVE**: guarda el loop, que vuelve al encender. **SAVE + tecla blanca**: a una memoria. **HOME + tecla blanca**: la carga.

## La pantalla
El árbol cambia con cada disco. Los cuatro cuervos son LOOP, GHOST, LEAD y STAB: graznan cuando suena su capa, se van si la
silencias y tienen el ojo rojo si está bloqueada. La fila de trozos muestra dónde se corta el disco: naranja, normal; rojo,
del revés; oscuro, silencio; fino, sigue. La luna roja es el modo SP.

## Samplear en la SP-404
Conecta la salida del FM-1 a la entrada de línea, arma la grabación en la SP y pulsa REC en el FM-1.

## Antes de instalar
GRIMEY ocupa casi toda la memoria del FM-1. **Al instalarlo se borra lo que otros firmwares tengan guardado** (proyectos,
sonidos): haz antes una copia con el editor de ese firmware.
