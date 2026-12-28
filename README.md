# grimey-fm1

Firmware para el M-VAVE FM-1 que genera samples melódicos oscuros para una SP-404 MKII por línea. Sin batería ni bajo.
Sobre [fm1-base](https://github.com/tidelands/fm1-base). Manual: [docs/MANUAL.md](docs/MANUAL.md).

**Estado:** compila para el FM-1 y pasa las pruebas en el simulador. Todavía no se ha instalado en un FM-1 real.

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
- `app.c`, `app.h`, `fm1.toml`, `words.tsv`: panel, pantalla y ajustes de fm1-base.
