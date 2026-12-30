# Análisis: de qué está hecho un sample grimey, y qué hace GRIMEY con ello

Se separa lo que dicen las fuentes de lo que es decisión nuestra. No se ha copiado ninguna grabación comercial: los discos
del FM-1 salen de grabaciones de uso libre ([crate/SOUNDS.md](../crate/SOUNDS.md)). El análisis sale de entrevistas, artículos y créditos de samples, no de medir
ni escuchar las grabaciones comerciales. **Aviso:** desde aquí esas páginas no se podían abrir; lo que se cita viene de los resúmenes del buscador, no de
los artículos completos.

## Lo que cuentan las fuentes

| Quién | Qué hace | Fuente | En el FM-1 |
| --- | --- | --- | --- |
| **Daringer** | Loops de piano de jazz de los vinilos de su padre, girados y **frenados**; prog-rock italiano que da frío | [Okayplayer](https://www.okayplayer.com/behind-the-beat-how-dr-birds-cemented-the-impact-of-griselda-daringer-on-hip-hop/694483) | Los discos suenan de 1 a 6 semitonos por debajo de su tono |
| **Daringer** | Se salta las flautas del disco y se queda con la parte **malvada** | Una entrevista en podcast; el buscador la resume sin decir cuál. Sobre su método: [Ambrosia for Heads](https://ambrosiaforheads.com/2022/09/producer-daringer-on-creating-griselda-sound/), [HexLoops](https://hexloops.com/producers/daringer) | `dig.py` busca los compases con acordes menores, disminuidos y semidisminuidos |
| **Beat Butcha** (*WWCD*) | Sin samples ajenos: toca un acorde, le pone emulación de cinta, añade guitarra y **se samplea a sí mismo** | [Ambrosia for Heads](https://ambrosiaforheads.com/2019/12/griselda-daringer-beat-butcha-no-samples-wwcd/), [DJBooth](https://djbooth.net/features/2020-09-24-beat-butcha-audiomack-interview/) | La cinta y el corte de todos los discos |
| **Havoc** (*Shook Ones Pt. II*) | Unos 3 segundos de piano de Herbie Hancock, frenados y tocados a **dos alturas** | [Tracklib](https://www.tracklib.com/blog/sample-breakdowns-nas-jayz-mobbdeep-nujabes) | EDIT > FLIP: un compás sí y otro no a otra altura |
| **The Alchemist** | Referente del loop **sin batería**; cortar es deshacer cada trocito y volver a montarlo. *The Realest* es un loop de dos compases tal cual | [Complex](https://amp.www.complex.com/music/the-alchemist-interview-best-hip-hop-producer-alive-2021/), [Billboard](https://www.billboard.com/music/rb-hip-hop/conway-the-machine-alchemist-lulu-interview-9346312/), [MusicRadar](https://www.musicradar.com/news/the-alchemist-beatmaking-tips) | Los discos duran uno o dos compases; estilo LOOP (casi entero) frente a BRUTAL (muy cortado) |

Los créditos de samples de Griselda (WhoSampled, que editan sus usuarios) apuntan al mismo sitio: canción italiana de los 70 y
80 ([*GODS Don't Bleed*](https://www.whosampled.com/Westside-Gunn/GODS-Don't-Bleed/), Ornella Vanoni;
[*Allah Sent Me*](https://www.whosampled.com/Westside-Gunn/Allah-Sent-Me/), Mina), música de librería
([*Pissy Work*](https://www.whosampled.com/Westside-Gunn/Pissy-Work/), Nick Ingman) y prog
([*Jasmine's*](https://www.whosampled.com/Benny-the-Butcher/Jasmine's/), Bruford).

*A Friend of Ours* (2018), de **Benny the Butcher**, va por ahí: *Jackpot* samplea música de librería
([Brian Bennett, *Solstice*, 1978](https://www.whosampled.com/sample/576607/Benny-the-Butcher-Elcamino-Jackpot-Brian-Bennett-Solstice/)) y *The Hunter 2*, una
canción con voz y orquesta ([*Superstar*, de los Carpenters](https://www.whosampled.com/album/Benny-the-Butcher/A-Friend-Of-Ours/)). De los samples de la segunda parte no encontramos datos.

## Lo que decidimos a partir de ahí

- **Grabaciones, no notas sueltas.** Todos esos samples son conjuntos enteros sonando a la vez en una sala, muchos con voz. Un instrumento tocado nota a nota
  no llega ahí. Desde la beta 8 los discos son compases de grabaciones.
- **El mismo tipo de disco, no solo la misma oscuridad.** Hasta la beta 10 había tango, koto, duduk y sinfónica: oscuro, pero no lo que ellos samplean. Desde la 11 cada disco responde a una referencia (abajo).
- **Sin su batería ni su bajo.** Casi todos los originales los llevan: `clean.py` los quita con un separador de pistas (MDX-Net, de KUIELab).
- **Reconocible después de frenarlo.** Un clasificador de sonidos (YAMNet, de Google) escuchó cada disco como lo toca el FM-1, y se eligió cuánto frenarlo para que siguiera oyendo un saxo o un vibráfono, y no un ruido.
- **Solo el sample.** Al empezar no hay nada encima: las demás capas esperan silenciadas.
- **Armonía.** Sobre todo compases en acordes menores, disminuidos o semidisminuidos. Cada disco lleva escrita la suya: el solista solo usa esas notas.
- **Pocas notas.** `dig.py` castiga los compases llenos, y los discos se frenan de 0 a 3 semitonos antes de cortarlos, además de lo que los frena el FM-1. Los 16 trozos de cada disco se compararon entre sí, y se descartaron los compases con trozos casi iguales. Media: 1,7 notas por segundo, frente a 1,9 en la beta 9.
- **Compases que dan la vuelta.** `dig.py` busca los que empiezan en un ataque, dejan sitio y acaban donde empiezan. Los eligió un programa, no un oído.
- **Espacio para ti.** Sin batería y con los graves recortados: el bajo y el ritmo los pones en la SP.
- **La suciedad es un mando, no un defecto.** El audio va a 22 kHz con un códec propio que deja su ruido más o menos a la altura de lo que
  el oído tapa (0 dB de media según nuestro modelo, +3 en lo peor). Lo sucio lo añades tú con VINYL, DISTORT y CASSETTE.

## Qué disco responde a qué sample

Ningún disco copia ni imita la melodía de la referencia: se busca el mismo instrumento, la misma época y el mismo ambiente.

| Lo que samplearon | Es | Discos del FM-1 |
| --- | --- | --- |
| Havoc, [*Shook Ones Pt. II*](https://www.tracklib.com/blog/sample-breakdowns-nas-jayz-mobbdeep-nujabes): Herbie Hancock, *Jessica* (1969) | Balada de jazz, piano | STAIRWELL, THE BRIDGE, SUNDAY |
| La misma: Quincy Jones, *Kitty with the Bent Frame* (1971) | Cuerdas de película, de miedo | SNAKE EYES, MIDNIGHT |
| Daringer, [*Air Holez*](https://www.whosampled.com/sample/766882/Conway-the-Machine-Westside-Gunn-Air-Holez-Stanley-Turrentine-You/): Stanley Turrentine, *You* | Saxo de soul jazz | LATE SHOW, NIGHT SHIFT |
| Conway, [*Sky Joint*](https://www.whosampled.com/Conway-the-Machine/Sky-Joint/): Alan Tew, *The Detectives* | Música de librería, policíaca | DETECTIVE, KNUCKLES, FUNERAL |
| Daringer, en [*FLYGOD*](https://albumism.com/features/westside-gunn-debut-album-flygod-album-anniversary): una guitarra eléctrica de jazz francés, frenada | Guitarra | PARIS, THE WOODS |
| Daringer: Gary Burton, *Las Vegas Tango* | Jazz de vibráfono | NUMBERS, HOTEL |
| Daringer, para Conway: Van der Graaf Generator, *A Plague of Lighthouse Keepers* (1971) | Rock progresivo, órgano | CATHEDRAL, GREASE, SMOKE |
| Benny the Butcher, [*The Hunter 2*](https://www.whosampled.com/album/Benny-the-Butcher/A-Friend-Of-Ours/): Carpenters, *Superstar* | Voz y orquesta | CHURCH, CHOIR LOFT, COLD WAR |

## Los cuatro efectos y la SP-404 MKII

Roland describe en su [Cassette Sim](https://static.roland.com/manuals/sp-404mk2_reference_v4/en-US/7985575578563211.html) seis
parámetros: TONE, HISS, AGE, DRIVE, WOW/FLUTTER y CATCH (cuánto se ha estirado la cinta). Aquí un solo mando los mueve juntos: agudos
que se van, soplido, saturación, oscilación de tono y pequeños enganches de la cinta. VINYL hace lo mismo con la compresión, el ruido
y el alabeo de un plato. Son efectos escritos desde cero que imitan la idea; **no son los de Roland ni suenan idénticos**.
