# Publicarlo en The Firmware Hub

Normas leídas el 30 de diciembre de 2026 en [thefirmwarehub.com/submit](https://thefirmwarehub.com/submit/).

| Piden | Estado |
| --- | --- |
| Código abierto, con `LICENSE` | Hecho: MPL-2.0 |
| `fmhub.json` válido e imagen cuadrada | Hecho |
| Identificador que no use nadie | Hecho: `FM-1_4793`, libre en el catálogo ese día |
| Cargador de actualizaciones en el paquete | Hecho: el de fm1-base |
| Admitir el chip de memoria nuevo | Hecho: `856014` y `B36014` |
| Decir de dónde sale cada sonido | Escrito en `sounds`; **lo confirmas tú**, que respondes de los derechos |
| **Probado en un FM-1 real** | **Falta** |
| Versión en GitHub con el `.fwsc` | Falta: después de la prueba |
| Código `verify` | Falta: lo da el hub al enviar el formulario |

## La prueba
Haz antes la copia de [INSTALAR.md](INSTALAR.md). Apunta qué firmware y qué versión usas en cada paso.

- [ ] Instalar GRIMEY desde el firmware oficial V15.
- [ ] Instalarlo desde otro firmware.
- [ ] Desde GRIMEY, instalar otro firmware, y que arranque.
- [ ] Todas las páginas, los efectos, los trozos en las teclas y una toma en TAKE, sin cortes ni cuelgues.
- [ ] Guardar, apagar, encender: sigue ahí.

## Publicar y enviar
1. `git tag v1.0 && git push origin v1.0`. El constructor del hub (`zvenson/fm1-build`) compila, firma y publica la versión.
2. Rellenar [el formulario](https://thefirmwarehub.com/submit/): nombre, repositorio y cómo lo probaste.
3. Abrir el enlace del correo que manda el hub.
4. Añadir a `fmhub.json` el código que da: `"verify": "hub-..."`, y subirlo.
