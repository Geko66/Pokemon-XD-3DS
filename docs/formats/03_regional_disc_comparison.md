# 03 — Comparación preliminar de discos por región

## Alcance

IO-02.1-R1 compara el contenedor, la cabecera lógica y la FST de tres copias locales. Las regiones se
obtuvieron de la cabecera, y el SHA-256 completo de cada contenedor coincidió antes y después del
análisis. El inventario por nombres, el examen de idiomas, la comparación de ejecutables y la
extracción corresponden a trabajos posteriores.

## Contenedores y cabeceras

Los tamaños se expresan en bytes. Los offsets de DOL y FST son lógicos. El offset de NKit se mide
desde el inicio del contenedor físico.

| Campo | Europa | Estados Unidos | Japón |
|---|---:|---:|---:|
| Identificador lógico | `GXXP01` | `GXXE01` | `GXXJ01` |
| Código de región en el ID / BI2 | `P` / `2` (PAL) | `E` / `1` (NTSC-U) | `J` / `0` (NTSC-J) |
| Fabricante / número de disco / revisión | `01` / `0` / `0` | `01` / `0` / `0` | `01` / `0` / `0` |
| Plataforma / firma GameCube / campo de firma Wii | `G` / `0xc2339f3d` / `0` | `G` / `0xc2339f3d` / `0` | `G` / `0xc2339f3d` / `0` |
| Título interno / primer NUL lógico | `POKeMON XD` / `0x2a` | `POKeMON XD` / `0x2a` | `Pokemon Maximum` / `0x2f` |
| Firma física / contenedor | `CISO` / bloques dispersos | `CISO` / bloques dispersos | `CISO` / bloques dispersos |
| Tamaño físico | 1.124.106.816 | 1.096.843.840 | 1.092.649.536 |
| Capacidad lógica total del mapa CISO | 68.702.699.520 | 68.702.699.520 | 68.702.699.520 |
| Tamaño lógico efectivo / tamaño original declarado | 1.459.978.240 / 1.459.978.240 | 1.459.978.240 / 1.459.978.240 | 1.459.978.240 / 1.459.978.240 |
| Bloques presentes y ausentes del mapa completo | 536 / 32.224 | 523 / 32.237 | 521 / 32.239 |
| Bloques presentes y ausentes en el rango efectivo | 536 / 161 | 523 / 174 | 521 / 176 |
| Sufijo NKit / offset físico | v2, 576 / `0x43008000` | v2, 576 / `0x41608000` | v2, 576 / `0x41208000` |
| Bits activos de relleno / rango de slots | 161 / `[3, 164)` | 174 / `[3, 177)` | 176 / `[4, 180)` |
| Offset DOL | `0x20300` (131.840) | `0x20300` (131.840) | `0x20300` (131.840) |
| Offset FST | `0x47cc00` (4.705.280) | `0x442100` (4.464.896) | `0x41f800` (4.323.328) |
| Tamaño FST / máximo declarado | 90.996 / 90.996 | 88.408 / 88.408 | 86.917 / 86.917 |

Las tres imágenes usan una cabecera física de 32.768 bytes (`0x8000`), bloques de 2.097.152 bytes
(`0x200000`) y un mapa de 32.760 marcas binarias. Los datos mapeados empiezan en `0x8000`.
Para un bloque presente, su posición física se obtiene multiplicando el número de bloques presentes
anteriores por el tamaño de bloque y sumando `0x8000` y el offset interior. La vista base devuelve
ceros en los bloques ausentes. Los mapas NKit identifican todos los huecos dentro del disco efectivo
como relleno pseudoaleatorio omitido. Cada sufijo tiene 68 bytes de cabecera, con banderas `0x005f`,
y 508 bytes de mapa. Después de estos campos no hay otros bytes físicos en las muestras.

En cada copia hay 697 ranuras que intersectan el rango efectivo, con último bloque presente en
la ranura 696. Los primeros 360.448 bytes de esa ranura pertenecen al rango efectivo y los
1.736.704 bytes posteriores se almacenan a cero. Las 32.063 ranuras siguientes están ausentes.
Se comprobó la traducción en las 696 fronteras de bloque interiores y en la salida de la última
ranura. En cada frontera se cotejaron ocho bytes a cada lado con lecturas físicas directas y
ceros virtuales. También se verificó por separado la lectura a través del final efectivo.
[Estructura CISO, NKit y fuentes](02_ciso_container.md)

## File System Table

| Comprobación | `GXXP01` | `GXXE01` | `GXXJ01` |
|---|---:|---:|---:|
| Entradas totales / índice de fin exclusivo de raíz | 2.636 | 2.565 | 2.518 |
| Archivos | 2.633 | 2.562 | 2.515 |
| Directorios con raíz / sin raíz | 3 / 2 | 3 / 2 | 3 / 2 |
| Tabla de entradas / tabla de nombres, en bytes | 31.632 / 59.364 | 30.780 / 57.628 | 30.216 / 56.701 |
| Intervalo lógico de la FST | `[0x47cc00, 0x492f74)` | `[0x442100, 0x457a58)` | `[0x41f800, 0x434b85)` |
| Intervalo físico de la FST | `[0x484c00, 0x49af74)` | `[0x44a100, 0x45fa58)` | `[0x427800, 0x43cb85)` |
| Pares de archivos con rangos positivos solapados | 0 | 0 | 0 |
| Archivos con rangos positivos que tocan bloques omitidos | 0 | 0 | 0 |
| Archivos de tamaño cero / rangos fuera del disco efectivo | 0 / 0 | 0 / 0 | 0 / 0 |

En las tres FST, la raíz tiene tipo 1, nombre 0 y padre 0. El recorrido validó los límites de las
dos tablas, las referencias de nombres y sus terminadores, los índices de padres y los finales
exclusivos de subárbol. La profundidad máxima de directorio fue 1 tomando la raíz como profundidad 0.
El mayor final exclusivo de archivo fue `0x57058000` en los tres casos. La FST y los rangos de
archivos están íntegramente en bloques presentes. La ausencia de intersecciones con bloques
omitidos respalda la viabilidad de acceder directamente a esos rangos de recursos mediante la vista
lógica CISO de las copias analizadas. Los resultados acreditan la cobertura de los rangos. Quedan
pendientes la verificación byte a byte del contenido y la restauración exacta del disco.
[Campos y validación de FST](01_gamecube_disc.md)

## Estrategia regional

- **Europa, `GXXP01`**. Objetivo inicial del port nativo.
- **Estados Unidos, `GXXE01`**. Referencia prioritaria para contrastar la decompilación cuando la
  región y la revisión del ejecutable sean compatibles. La disponibilidad de esta copia permite
  planificar ese contraste. Su compatibilidad y matching siguen pendientes de comprobación.
- **Japón, `GXXJ01`**. Referencia adicional para investigar diferencias regionales.

Las tres regiones son objetivos de compatibilidad futura del extractor de PC. El proyecto utilizará
un único motor nativo, con diferencias gestionadas mediante datos, configuraciones o adaptaciones
justificadas. Las direcciones, funciones, offsets internos y resultados binarios se deben verificar
para la región y revisión a las que se aplican. [Política de recursos](../ASSETS_POLICY.md) ·
[Auditoría de la decompilación](../audit/01_analisis_decompilacion.md)

## Limitaciones

Los hashes originales de NKit son declarados y no se verificaron. El bit `0x40` permanece sin
interpretar en estas copias GameCube. La restauración completa queda aplazada. La búsqueda de una
referencia oficial Redump no aportó una ficha acreditada para la comparación. Los idiomas de las
tres ediciones siguen pendientes de IO-02.4. Estas observaciones corresponden a las tres copias.
La compatibilidad con otros contenedores o revisiones se evaluará aparte.
