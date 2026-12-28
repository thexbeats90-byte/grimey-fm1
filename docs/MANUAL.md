# Manual

![Inicio](img/splash.png) ![Los cuatro efectos](img/fx.png) ![El arpegio](img/arp.png)

GRIMEY es un sampler con su propia caja de discos: 33 piezas oscuras de uno o dos compases, originales y de pocas notas, tocadas con instrumentos
reales grabados. El FM-1 elige un disco, lo frena, lo corta en 16 trozos y lo vuelve a montar.

## Empezar
| Control | Qué hace |
| --- | --- |
| **PLAY** | Tocar / parar |
| **HOME** | Otro loop: otro disco, otros cortes |
| **Teclas** | Cada una pone el sample a otra altura |
| **ALGORITHM** | Estilo: QUEENS (cortes secos, a dos alturas), BUFFALO (casi entero, lento), LOOP (entero y ancho), BRUTAL (muy cortado) |
| **ARP** | Arpegia el sample. Cada pulsación, un arpegio distinto |
| **REC** | Modo SP: el loop completo y después cada capa sola, con un compás de silencio entre ellas |
| **SELECT** | Elegir capa: LOOP, GHOST, LEAD, STAB o DUST |
| **PRESETS** | El sonido de la capa elegida (abajo) |
| **SEL** | Silenciar la capa elegida |
| **OCT- / OCT+** | Octava de las teclas |

## Las teclas
El DO central es el sample tal cual; cada tecla lo sube o lo baja un semitono.

- **Parado:** suena el disco a esa altura mientras la mantienes. Varias teclas hacen acordes con él.
- **Sonando:** todo el loop se mueve a esa altura mientras la mantienes, sin perder el tempo.
- **Con ARP encendido:** el arpegio recorre las teclas que mantengas. Con una sola, mueve a esa altura el arpegio del disco.

## Las capas
Al empezar suenan LOOP, GHOST y DUST. **LEAD y STAB están silenciadas** para dejar aire: elígelas con SELECT y pulsa SEL.

| Capa | Qué es | PRESETS | Las teclas |
| --- | --- | --- | --- |
| **LOOP** | El disco cortado | Los 33 discos | El sample, afinado |
| **GHOST** | El mismo disco detrás de sí mismo | REVERSE, OCTAVE, FREEZE, ECHO | El efecto, afinado |
| **LEAD** | Un solista que responde | FLUTE, TRUMPET, VIOLIN, CELESTE, GUITAR, RHODES | Melodía |
| **STAB** | Golpes cortos | Cuatro trozos fuertes del disco | El golpe, afinado |
| **DUST** | Ruido de fondo | VINYL, TAPE, RAIN | Frenan la cinta mientras las mantienes |

Los marcados con · son loops de un compás; el resto, de dos.

| Disco | Suena a | Disco | Suena a | Disco | Suena a |
| --- | --- | --- | --- | --- | --- |
| CELESTE | celesta y piano | VELVET · | guitarra de jazz | MORGUE · | vibráfono con arco y piano |
| DON | piano de jazz | ROMA | guitarra de nailon | COLD WAR · | salterio y piano |
| GALLOWS · | piano seco, a golpes | NARCO | guitarra española | NOIR | trompeta con sordina |
| SHADOWS | piano a dos alturas | ACID · | fuzz y órgano | CONSIGLIERE · | metal con sordina |
| GIALLO | clavecín y violines | OPIUM · | cítara en trémolo | SICARIO · | trombón |
| SMOKE | Wurlitzer | STILETTO · | cuerda pellizcada | CORNICHE | fagot y pizzicato |
| MIRAGE · | Rhodes y trompa | BROWNSTONE · | marimba y vibráfono | SOLITAIRE | clarinete y arpa |
| PIANETA · | Pianet | WIDOW | violín y cuerdas | FOG | vibráfono y flauta |
| VESPERS · | órgano antiguo y campana | TREMOR · | trémolo de cuerda y piano | DUST BOWL | armónica y guitarra |
| WARD 9 · | caja de música | HUSTLER | violines y Rhodes | LAST CALL | saxo y piano |
| DUEL | guitarra con trémolo | FURS · | violines y arpa | TENEMENT | oboe y arpa |

## Las páginas
Cada botón abre su página y cada página tiene su propio dibujo. Pulsa otra vez el mismo botón para pasar a la siguiente; después de la última
vuelve el árbol.

| Botón | Página | Knob 1 | Knob 2 | Knob 3 | Knob 4 |
| --- | --- | --- | --- | --- | --- |
| **HOME** | HOME | PITCH | CHOP | CUT | BPM |
| **FX** | FX | **VINYL** | **REVERB** | **DISTORT** | **CASSETTE** |
| | FX 2 | CUT | LOW CUT | ECHO | TIME |
| **ENV** | MIXER | LOW (cuerpo) | MID (centro) | HIGH (brillo) | WIDTH (anchura) |
| | LAYERS | LOOP | GHOST | LEAD | STAB (volúmenes) |
| | SHAPE | ATTACK | LENGTH | RELEASE | DUST |
| **LFO** | LFO | WOW | FLUTTER | TREMOLO | RATE |
| **GLO** | GLOBAL | BPM | SWING | PITCH (más lento, más grave) | BARS (1, 2, 4) |
| **ARP** | ARP | MODE | RATE | RANGE (octavas) | RANDOM (azar) |
| **SEQ** | SEQ | STEP | SLICE | PLAY: FWD, REV, OFF, HOLD | REPEAT (1, 2, 4) |
| | CHOP | CHOP (cuánto corta) | REPEAT | REVERSE | HOLES (silencios) |
| **EDIT** | EDIT | START | TUNE | FLIP (un compás sí y otro no, a otra altura) | LOCK (capa) |
| **SAVE** | SAVE | SLOT | LOAD | SAVE | ERASE |

- **VINYL:** compresión, chasquidos y alabeo de un plato. **CASSETTE:** saturación, agudos que se van, soplido, oscilación y enganches de cinta.
- **ARP:** gira MODE hasta OFF para apagarlo. Toca una nota limpia del disco por los acordes de ese disco, en una frase de un compás que se repite. Con RANDOM alto deja más silencios, mete trozos del disco, salta de octava o va del revés. En esta página las teclas mueven siempre el arpegio.
- **SEQ:** aquí las teclas blancas son los 16 trozos y las negras el de su izquierda del revés. Cada una se escribe en el paso actual y pasa al siguiente.

## Guardar: 32 casillas
Hay dos bancos, A y B, de 16. Cada casilla guarda todo: disco, cortes, efectos, mezcla y arpegio.

- **SAVE** abre la página. **SAVE otra vez** guarda en la casilla elegida.
- En la página, **una tecla blanca** elige su casilla y la carga si tiene algo. **OCT- / OCT+** cambia de banco.
- **LOAD** y **SAVE** (knobs 2 y 3): un giro a la derecha. **ERASE**: tres pasos seguidos, para no borrar sin querer.
- Atajos desde cualquier página: **SAVE + tecla blanca** guarda; **HOME + tecla blanca** carga.
- Lo último que guardaste es lo que suena al encender.

## Combinaciones con HOME
- **HOME + ARP**: cortes nuevos solo para la capa elegida.
- **HOME + SEL**: bloquear la capa. Con LOOP bloqueada, HOME cambia lo demás y conserva disco, tono y tempo.
- **HOME + OCT- / OCT+**: loop anterior / siguiente (los últimos 16).

## La pantalla
El árbol cambia con cada disco. Los cuatro cuervos son LOOP, GHOST, LEAD y STAB: graznan cuando suena su capa, se van si la
silencias y tienen el ojo rojo si está bloqueada. La fila de trozos muestra dónde se corta el disco: rojo, del revés; oscuro, silencio; fino,
sigue. En la página ARP los cuervos son las notas que vienen. La luna roja es el modo SP.

## Samplear en la SP-404
Conecta la salida del FM-1 a la entrada de línea, arma la grabación en la SP y pulsa REC en el FM-1.

## Antes de instalar
GRIMEY ocupa casi toda la memoria del FM-1. **Al instalarlo se borra lo que otros firmwares tengan guardado** (proyectos,
sonidos): haz antes una copia con el editor de ese firmware. Las memorias de las betas anteriores de GRIMEY tampoco se conservan, porque los discos son otros.
