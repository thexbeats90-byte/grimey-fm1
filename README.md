# grimey-fm1

Firmware para el M-VAVE FM-1 que genera samples melódicos oscuros para una SP-404 MKII por línea. Sin batería ni bajo.
Sobre [fm1-base](https://github.com/tidelands/fm1-base). Manual: [docs/MANUAL.md](docs/MANUAL.md).

**Probar en el navegador:** <https://thexbeats90-byte.github.io/grimey-fm1/>

**Estado:** compila para el FM-1 y pasa las pruebas en el simulador. `firmware/grimey-fm1-beta4.fwsc` es
una beta que **todavía no se ha instalado en ningún FM-1 real**: puede fallar, y es bajo tu responsabilidad.

![QUEENS, BUFFALO, LOOP y BRUTAL](docs/img/estilos.png)

## Compilar

Con una copia de fm1-base y sus herramientas (`tools/setup_toolchain.sh`):

    tools/build.py RUTA/grimey-fm1          # build/grimey.fwsc
    tools/build.py RUTA/grimey-fm1 --host   # simulador: build/host/grimey_host tests/basic.txt CARPETA
    tools/build.py RUTA/grimey-fm1 --web    # emulador: build/emu

## Probar el sonido en un ordenador

    cc -O2 -I. -I$FM1_BASE/include tests/render.c -o render -lm
    ./render demos          # escribe los WAV y hace las comprobaciones
    ./render loops 0 400    # 400 loops al azar

## Archivos

- `engine.c`, `engine.h`: generador, voces, efectos y secuenciador; sin llamadas a la placa.
- `scene.c`: el dibujo (árbol, cuervos, luna, ciudad), los textos y la pantalla de inicio.
- `app.c`, `app.h`, `fm1.toml`, `words.tsv`: panel y ajustes de fm1-base.
- `pixfont.h`: letra Terminus (OFL 1.1), hecha con `tools/gen_pixfont.py`.

## Licencia

MPL-2.0; la letra Terminus, OFL 1.1 (`LICENSES/`). La idea de una planta que crece con la música viene de
[CoralFlower](https://github.com/FicusFicusov/CoralFlower); el dibujo y el código son propios.

`docs/emu` es el emulador web de fm1-base (MPL-2.0); su lector de pantalla lleva eSpeak NG (ver `docs/emu/reader`).
