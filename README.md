# grimey-fm1

Firmware para el M-VAVE FM-1 que genera loops de boom bap oscuro para samplear (pensado para una SP-404 MKII por
línea). Sobre [fm1-base](https://github.com/tidelands/fm1-base). Manual: [docs/MANUAL.md](docs/MANUAL.md).

**Estado:** el motor y el generador están probados en un ordenador (`tests/render.c`). El firmware completo todavía
no se ha compilado ni probado en un FM-1.

## Probar el sonido en un ordenador

    cc -O2 -I. -I$FM1_BASE/include tests/render.c -o render -lm
    ./render demos          # escribe los WAV y hace las comprobaciones
    ./render loops 0 400    # 400 loops al azar

## Archivos

- `engine.c`, `engine.h`: generador, voces, efectos y secuenciador; sin llamadas a la placa.
- `app.c`, `app.h`, `fm1.toml`, `words.tsv`: panel, pantalla y ajustes de fm1-base.
