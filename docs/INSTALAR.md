# Instalar GRIMEY en el FM-1

> **Beta sin probar en un FM-1 real.** Puede fallar. Los pasos 1 y 2 son tu camino de vuelta: no te los saltes.

Necesitas un ordenador, Chrome o Edge y un cable USB **de datos**, conectado directamente y no a través de un hub.

## 1. Copia de seguridad completa
1. Descarga [M-Flasher](https://jvitkauskas.github.io/m-apps/flasher/) (Windows, macOS o Linux; no es oficial de M-VAVE).
2. Enciende el FM-1 con normalidad, conéctalo por USB y abre M-Flasher.
3. Pulsa **DOWNLOAD MODE**. Si no aparece el FM-1, usa **CHOOSE ITS MIDI PORT** y elige su puerto. La pantalla del FM-1 se queda como estaba: es normal.
4. Elige **Back up the whole flash** y guarda los archivos en un sitio seguro.

## 2. Menú de recuperación
En M-Flasher, **Install m-bootloader**. Cambia el arranque del FM-1 para que puedas reinstalar firmware aunque el que tenga no arranque.
Después cierra M-Flasher, desenchufa el FM-1, apágalo y enciéndelo. Comprueba que arranca como siempre antes de seguir.

## 3. Instalar GRIMEY
1. Con el FM-1 encendido y conectado, cierra cualquier programa o pestaña que use MIDI.
2. Abre <https://thexbeats90-byte.github.io/grimey-fm1/install/> en Chrome o Edge. Deja sin marcar «Also install m-bootloader»: ya lo tienes.
3. Pulsa **Install**, marca «I've backed up, or have nothing to keep», confirma y permite el MIDI.
4. **No desenchufes ni apagues** hasta que ponga **Done**. Puede tardar varios minutos, con la pantalla en UPDATING o apagada.
5. Tiene que arrancar en GRIMEY. Pulsa **PLAY**.

## Si algo va mal
| Qué pasa | Qué hacer |
| --- | --- |
| «FM-1 not found» | Cambia de cable, cierra otros programas MIDI y pulsa **Install** otra vez |
| Se corta a medias | Vuelve a conectar el USB y pulsa **Install** otra vez: continúa |
| No arranca | Enciéndelo con **PLAY** pulsado: menú de recuperación. O con **REC** pulsado: modo descarga, y en M-Flasher **Restore a backup** |
| Quieres volver a lo de antes | M-Flasher, **Restore a backup** |
| Quieres el firmware oficial | En la página de instalación, «Back to the stock firmware» |

## Qué probar después
PLAY, HOME varias veces, las teclas, FX con los cuatro knobs, una toma en TAKE (botón ARP), y SAVE. Apaga, enciende y mira si lo guardado sigue ahí.
Si se cuelga, **no lo apagues**: abre la página de instalación, «Report a problem», «Read the crash report», y copia el texto.
