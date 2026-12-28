# De dónde sale cada sonido

La música es propia (`scores.py`). Las notas son grabaciones de instrumentos de estas bibliotecas, elegidas por su licencia:

| Biblioteca | De | Licencia | Instrumentos |
| --- | --- | --- | --- |
| [VSCO 2 Community Edition](https://github.com/sgossner/VSCO-2-CE) | Versilian Studios | CC0 1.0 | violines, violas, chelos, trémolos, pizzicatos, violín, flauta, clarinete, oboe, fagot, trompeta y trompa con sordina, trombón, piano vertical |
| [VCSL](https://github.com/sgossner/VCSL) | Versilian Studios | CC0 1.0 | piano Knight, clavecín, salterio, vibráfono (también con arco), marimba, glockenspiel, campanas, chimes, cítara Dan Tranh, armónica, saxo, órgano de tubos, órgano renacentista, arpas |
| [Black And Green Guitars](https://github.com/sfzinstruments/karoryfer.black-and-green-guitars) y [Emilyguitar](https://github.com/sfzinstruments/karoryfer.emilyguitar) | Karoryfer Samples | CC0 1.0 | guitarras eléctricas y de nailon |
| [jRhodes3d](https://github.com/sfzinstruments/jlearman.jRhodes3d) | jlearman | **CC BY 4.0** (las muestras) | Rhodes |
| [E-Pianos](https://github.com/sfzinstruments/GregSullivan.E-Pianos) | Greg Sullivan | **CC BY 3.0** | Wurlitzer EP200, Hohner Pianet T |

Cambios: las notas se recortan, afinan, igualan de volumen, mezclan con sala y cinta y se comprimen (`press.py`, `codec.py`).
Las dos bibliotecas CC BY piden que se cite a sus autores si redistribuyes el firmware. Para la música que hagas con el FM-1, la de
jRhodes3d dice expresamente que no pide nada.

Al clonar *Black And Green Guitars*, git convierte saltos de línea dentro de los WAV y los estropea sin avisar: antes de extraerlos, escribe
`* -text -eol` en `.git/info/attributes`.
