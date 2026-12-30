# grimey-fm1

Firmware para el M-VAVE FM-1 que genera samples melódicos oscuros para una SP-404 MKII por línea. Sin batería ni bajo.
Es un sampler: 20 "discos" muy distintos, cortados de grabaciones de uso libre con el sonido de lo que samplean Daringer, Havoc o The Alchemist (jazz, soul, música de cine), que frena, corta e invierte. Las teclas tocan el sample ya chopeado; un knob cambia el tono, y lo que tocas se puede grabar en el loop.
Sobre [fm1-base](https://github.com/tidelands/fm1-base). Manual: [docs/MANUAL.md](docs/MANUAL.md). Por qué suena así: [docs/ANALISIS.md](docs/ANALISIS.md).

**Probar en el navegador:** <https://thexbeats90-byte.github.io/grimey-fm1/>

**Estado:** compila para el FM-1 y pasa las pruebas en el simulador. `firmware/grimey-fm1-beta11.fwsc` es
una beta que **todavía no se ha instalado en ningún FM-1 real**: puede fallar, y es bajo tu responsabilidad.
Ocupa casi toda la memoria: al instalarla **se borra lo que otros firmwares tengan guardado**. Haz antes una copia.

**Instalar desde el navegador:** <https://thexbeats90-byte.github.io/grimey-fm1/install/> (Chrome o Edge). Antes, lee la [guía paso a paso](docs/INSTALAR.md).

![QUEENS, BUFFALO, LOOP y BRUTAL](docs/img/estilos.png)
![FX, MIXER, TAKE, SEQ, EDIT y SAVE](docs/img/paginas.png)

## Compilar

    ./build.sh              # descarga el fm1-base con el que se ha probado; build/grimey.fwsc
    ./build.sh --host       # simulador: build/host/grimey_host tests/basic.txt CARPETA
    sh tests/run_tests.sh   # el sonido, los trozos en las 27 teclas, cada mando y 400 loops al azar

Hacen falta las herramientas de fm1-base (`tools/setup_toolchain.sh`). Para usar otra copia: `FM1_BASE=RUTA ./build.sh`.
Publicarlo en The Firmware Hub: [docs/HUB.md](docs/HUB.md).

## Archivos

- `engine.c`, `engine.h`: cortes, voces, efectos y secuenciador; sin llamadas a la placa.
- `crate.h`: el audio de los discos, comprimido. Lo hacen `crate/dig.py` (busca compases), `crate/picks.py` (los elegidos), `crate/inst.py` y `crate/choir.py` (instrumentos),
  `crate/press.py` (empalme, cinta, mezcla) y `crate/codec.py` (códec MDCT propio), con numpy, scipy y soundfile.
- `views.c`: el dibujo de cada página.
- `scene.c`: el dibujo (árbol, cuervos, luna, ciudad), los textos y la pantalla de inicio.
- `app.c`, `app.h`, `fm1.toml`, `words.tsv`: panel y ajustes de fm1-base.
- `pixfont.h`: letra Terminus (OFL 1.1), hecha con `tools/gen_pixfont.py`.

## Licencia

MPL-2.0. Los discos son grabaciones en dominio público, CC0 o CC BY; los instrumentos, CC0, CC BY y MIT. Autores y licencias en [crate/SOUNDS.md](crate/SOUNDS.md). La letra Terminus, OFL 1.1 (`LICENSES/`). La idea de una planta que crece con la música viene de
[CoralFlower](https://github.com/FicusFicusov/CoralFlower); el dibujo y el código son propios.

`docs/emu` es el emulador web de fm1-base (MPL-2.0); su lector de pantalla lleva eSpeak NG (ver `docs/emu/reader`).
