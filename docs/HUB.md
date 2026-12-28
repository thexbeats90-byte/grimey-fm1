# Publicarlo en The Firmware Hub

El hub ([thefirmwarehub.com](https://thefirmwarehub.com)) solo lista firmwares **probados en un FM-1 real**. Ya está preparado todo lo
que se puede preparar sin el aparato. Faltan estos pasos, que son tuyos:

1. **Probarlo.** Instala la beta desde el firmware oficial V15 y también desde otro firmware; después instala otro encima, para ver que se puede
   salir. Usa las páginas y los efectos un rato con cuatro notas mantenidas y el arpegio a 1/32: es lo que más exige al procesador.
2. **Comprobar el identificador.** Los paquetes responden `FM-1_47...`. Mira en el hub que nadie más lo use; se cambia en `fm1.toml` (`id_prefix`).
3. **Activar Actions** en GitHub, si no lo están, y ejecutar a mano *release* (Actions > release > Run workflow). Compila y firma sin publicar.
4. **Publicar la versión**: `git tag v1.0 && git push origin v1.0`. El constructor del hub (`zvenson/fm1-build`) compila, firma y publica.
5. **Enviarlo** en [thefirmwarehub.com/submit](https://thefirmwarehub.com/submit/) con la dirección del repositorio.

La ficha es `fmhub.json` (texto, imagen, créditos). El flujo de GitHub todavía **no se ha ejecutado nunca**.
