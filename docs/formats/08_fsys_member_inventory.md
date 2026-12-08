# 08 — Inventario estructural de miembros FSYS

## Cobertura

Se contrastaron las 7.710 entradas de archivo FST con los manifiestos de IO-02.2. Los candidatos
por extensión y los encontrados por firma coinciden en los 7.654 casos. Ningún archivo de otra
extensión contenía la firma al inicio. Los 25.780 descriptores se recorrieron de nuevo en sus
contenedores regionales. Los SHA-256 de archivo de IO-02.2 se reutilizaron para comparar
identidad de contenedores, sin repetir el cálculo por archivo. R1 comprobó de nuevo el SHA-256
físico de cada imagen antes y después de su recorrido en solo lectura.
[Metodología](06_fsys_container.md)

| Comprobación | `GXXP01` | `GXXE01` | `GXXJ01` |
|---|---:|---:|---:|
| Contenedores FSYS por firma y extensión | 2.611 | 2.540 | 2.503 |
| Interpretados / parciales / no interpretados | 2.611 / 0 / 0 | 2.540 / 0 / 0 | 2.503 / 0 / 0 |
| Bytes totales de contenedores | 1.108.442.464 | 1.081.744.288 | 1.077.899.040 |
| Tamaño de contenedor mínimo / máximo | 160 / 136.765.088 | 160 / 131.180.768 | 160 / 135.317.056 |
| Contenedores con 0 miembros | 21 | 19 | 19 |
| Contenedores con 1 miembro | 2.058 | 2.030 | 2.025 |
| Contenedores con 2 miembros | 190 | 186 | 182 |
| Contenedores con 3 a 19 miembros | 307 | 284 | 256 |
| Contenedores con 20 o más miembros | 35 | 21 | 21 |
| Máximo de miembros por contenedor | 836 | 836 | 836 |
| Miembros totales | 9.345 | 8.419 | 8.016 |
| Intervalo de bytes almacenados por miembro | 27–136.764.608 | 27–131.180.288 | 27–135.316.576 |
| Intervalo de bytes de salida declarados | 26–136.764.608 | 26–131.180.288 | 26–135.316.576 |
| Bytes almacenados de miembros | 1.106.692.494 | 1.080.128.640 | 1.076.356.772 |
| Bytes de salida declarados de miembros | 1.523.951.309 | 1.455.668.450 | 1.436.028.327 |
| Grupos de nombre duplicado por contenedor, sumados | 501 | 358 | 346 |
| Miembros con nombre alternativo | 1.593 | 1.941 | 1.365 |
| Miembros sin nombre / con tamaño almacenado cero | 0 / 0 | 0 / 0 | 0 / 0 |
| Grupos de identificador duplicados | 0 | 0 | 0 |

Los volúmenes de contenedor corresponden a archivos FST. Los almacenados de miembros cuentan
cada intervalo declarado por su descriptor e incluyen cabeceras LZSS. El volumen de salida
declarada suma el campo homólogo, sin acreditar salida real. El recuento por contenedor usa
su tabla de punteros. Los nombres repetidos se agrupan en cada contenedor por bytes del nombre
alternativo cuando existe y por nombre corto en los demás casos. Un grupo tiene al menos dos
miembros. Se comprobaron tanto la palabra identificadora como su parte u16, sin duplicados
dentro de contenedores.

## Comparación regional

Hay **2.611 rutas FSYS** distintas. 2.503 son comunes a las tres ediciones, 37 aparecen solo
en la pareja Europa–Estados Unidos y 71 solo en Europa. Hay **234 rutas FSYS** con tres hashes
históricos distintos. Es la parte FSYS de las 236 rutas de IO-02.2 considerando todas las
extensiones. Los hashes acreditan diferencias de bytes a escala de contenedor. La función
o el contenido interno de cada recurso siguen por determinar.

| Par | Rutas comunes | Mismo SHA histórico | Cabecera distinta | Conteo distinto | Punteros distintos | Nombres distintos | Identificadores o tipos distintos | Tamaños distintos | Perfil de compresión distinto |
|---|---:|---:|---:|---:|---:|---:|---:|---:|---:|
| `GXXP01` / `GXXE01` | 2.540 | 2.269 | 206 | 163 | 198 | 194 | 187 | 231 | 163 |
| `GXXP01` / `GXXJ01` | 2.503 | 2.214 | 222 | 166 | 200 | 192 | 173 | 260 | 166 |
| `GXXE01` / `GXXJ01` | 2.503 | 2.215 | 204 | 11 | 182 | 37 | 15 | 257 | 11 |

Cada columna técnica compara listas de metadatos en orden de puntero, incluida su longitud.
Puede haber diferencias simultáneas en varias columnas. La comparación de perfiles no
empareja recursos por índice ni interpreta sus funciones. Los perfiles de contenedores con
hash histórico igual coincidieron en todos los campos comparados. El perfil de encabezado
incluye campos de longitud, conteos y punteros. Los valores de `0x04` y las banderas del
contenedor aparecen en las tres ediciones, con frecuencias distintas y un mismo layout
estructural observado. [Variantes de cabecera](06_fsys_container.md#cabecera)

## Clasificación y anomalías

| Nivel de identificación | `GXXP01` | `GXXE01` | `GXXJ01` |
|---|---:|---:|---:|
| Verificado por firma directa | 28 | 28 | 28 |
| Probable | 0 | 0 | 0 |
| Inferido por tipo o nombre | 1.054 | 1.319 | 925 |
| Desconocido | 8.263 | 7.072 | 7.063 |

Los 28 verificados por región presentan la firma directa `54 48 50 00` de THP, sin
decodificación de vídeo. YAGCD §15.34 describe esa firma en la edición de 23-12-2006
consultada el 7 de diciembre de 2026. La licencia de la página queda sin identificar.
[YAGCD §15.34](https://hitmen.c02.at/files/yagcd/yagcd/chap15.html#sec15.34)

Algunos tipos y nombres sugieren modelos, cámaras, datos genéricos, animación o texto.
R1 bajó a Inferido los 749 miembros antes clasificados como Probable. Todos tienen un
nombre alternativo con extensión `.dat` y un nombre corto con otra extensión o sin extensión.
Los conteos por región son 161, 485 y 103. Por tipo `0x02` son 56, 56 y 32, y por tipo
`0x04` son 105, 429 y 71. La familia sugerida queda como hipótesis. Los estados Verificado
y Desconocido conservaron sus cifras. Los miembros LZSS se clasificaron por metadatos FSYS.

StarsMmd asigna `mdat` a `0x02` y `dat` a `0x04`. GameCube2Unity emplea `.dat` para ambos,
se apoya en StarsMmd y describe pruebas en Pokémon Colosseum PAL. Las referencias aportan
evidencia dependiente. La coincidencia de sufijo y tipo de descriptor sirve como indicio.
R1 retiró de la sonda las asociaciones de `.fdat` y `.rdat` con `0x04` por falta de respaldo.
[Revisión de StarsMmd](https://github.com/StarsMmd/Blender-Addon-Gamecube-Models/blob/dc71de837978a6a2fe8c5082f2840cfafb135235/docs/fsys-tool.html) ·
[GameCube2Unity](https://whackahack.com/foro/threads/gc-ingenieria-inversa-de-los-modelos-3d-de-pokemon-colosseum-y-pokemon-xd-gamecube2unity-game-cube.69324/#post-505545)

La disponibilidad regional de nombres alternativos afecta qué extensión se usa para la
inferencia. El cambio de confianza responde al criterio de clasificación. Los descriptores,
los nombres observados y los perfiles estructurales coinciden con los manifiestos históricos.
Las diferencias de bytes acreditadas siguen siendo las del cotejo de hashes por contenedor.

No se encontraron firmas FSYS discordantes, tamaños de contenedor distintos de lo declarado,
punteros fuera de límites, nombres sin NUL, miembros vacíos, solapes de datos ni inconsistencias
entre indicador LZSS y su cabecera. Los punteros se encontraban en orden ascendente de datos
en las muestras, una observación que no se usa como requisito. Los 7.654 bloques finales
de `0x20` bytes presentan 28 ceros seguidos de `FSYS`. Ningún miembro invade ese intervalo.
En las tres regiones terminan exactamente en su inicio 250, 238 y 233 miembros positivos.

| Región | Contenedores | Huecos internos a cero / bytes | Colas históricas a cero / bytes | Colas R1 a cero / bytes |
|---|---:|---:|---:|---:|
| `GXXP01` | 2.611 | 5.651 / 91.445 | 2.611 / 110.449 | 2.340 / 37.341 |
| `GXXE01` | 2.540 | 4.829 / 78.614 | 2.540 / 107.738 | 2.283 / 36.618 |
| `GXXJ01` | 2.503 | 4.491 / 73.481 | 2.503 / 105.975 | 2.251 / 35.891 |

El recuento histórico incluía los 28 ceros del bloque final en la cola de cada contenedor.
R1 los resta y suma únicamente las colas de longitud positiva dentro de la zona de datos.
Los denominadores siguen siendo 2.611, 2.540 y 2.503 contenedores. La longitud de cola
R1 varió entre 0 y 31 bytes. Los huecos internos conservaron sus conteos.

Las sondas inspeccionaron íntegramente los huecos de hasta 128 bytes en la zona de datos.
No hubo huecos más largos en esa zona ni huecos inspeccionados con bytes no nulos. Los
campos desconocidos y el espacio entre prefijos de descriptores no se clasificaron
automáticamente como relleno.

## Límites y prioridades

Los manifiestos privados usan UTF-8 y preservan los bytes de nombre en hexadecimal. El orden
es por región, índice FST e índice de miembro. Los nombres y los hashes por contenedor no
se publican. Los manifiestos R1 se guardaron aparte y añaden el inicio y estado del
bloque final, el límite de datos, la relación de cada miembro con ese límite, los solapes
en bytes y las extensiones corta, alternativa y preferida. Se cotejaron las filas y los
recuentos con los CSV históricos. La comparación regional coincide byte a byte.
IO-02.3 quedó formalmente cerrado tras la verificación final independiente PASS del commit
`3c99c9dad4d1531caba92723dfc427e601fd637b`.

La evidencia prioriza verificar el dialecto LZSS y sus límites antes de interpretar el
contenido de los miembros. Quedan por estudiar campos desconocidos, función del posible
catálogo, recursos con familia incierta y alcance real de las diferencias regionales en
IO-02.4. No hay mediciones de hardware, requisitos definitivos de RAM ni inferencias
sobre idiomas. [Compresión y riesgos](07_fsys_compression_research.md)
