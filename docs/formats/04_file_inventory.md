# 04 — Inventario de archivos de la FST

## Alcance y método

IO-02.2 inventarió las entradas de la FST de `GXXP01`, `GXXE01` y `GXXJ01`, todas revisión 0.
Sus SHA-256 físicos coincidieron con los de IO-02.1 y se conservaron durante este análisis. Las
tres muestras son CISO con NKit v2. Los manifiestos de metadatos completos están fuera de Git.
[Comparación de discos](03_regional_disc_comparison.md)

Se reutilizó el acceso lógico de IO-02.1 y se verificaron de nuevo las cabeceras, límites de tablas,
nombres terminados en NUL, padres y finales exclusivos de los subárboles. La identidad de la entrada
conserva su índice FST y la ruta exacta como secuencia de componentes de bytes originales. Los CSV
privados registran un nombre legible en UTF-8 y los bytes originales en hexadecimal. La extensión
normalizada es el sufijo del último punto, si existen un nombre previo y un sufijo, convertido a
minúsculas para clasificar. Los nombres y las rutas usadas para comparar conservan su caja original.

Cada archivo con rango válido y almacenado se leyó en tramos de hasta 1 MiB para SHA-256. Para
clasificar el formato solo se examinaron hasta 64 bytes iniciales. Se registraron bytes procesados,
estado de lectura e intersecciones con bloques omitidos. Los rangos inválidos y los huecos se
excluyen de la igualdad exacta. La suma de tamaños corresponde a archivos de la FST. El disco
incluye también áreas de sistema, tablas y relleno. [Reglas de lectura](01_gamecube_disc.md)

## Resultados y convenciones

La raíz cuenta como un directorio de índice 0. Los tamaños están en bytes.

| Magnitud | `GXXP01` | `GXXE01` | `GXXJ01` |
|---|---:|---:|---:|
| Entradas FST | 2.636 | 2.565 | 2.518 |
| Archivos | 2.633 | 2.562 | 2.515 |
| Directorios con raíz / sin raíz | 3 / 2 | 3 / 2 | 3 / 2 |
| Bytes de entradas / tabla de nombres | 31.632 / 59.364 | 30.780 / 57.628 | 30.216 / 56.701 |
| Bytes lógicos de archivo con SHA-256 | 1.115.527.269 | 1.088.829.157 | 1.084.084.613 |
| Rangos inválidos / lecturas fallidas | 0 / 0 | 0 / 0 | 0 / 0 |
| Pares solapados / archivos que tocan huecos | 0 / 0 | 0 / 0 | 0 / 0 |
| Archivos de tamaño cero / rutas duplicadas | 0 / 0 | 0 / 0 | 0 / 0 |
| Registros de archivo duplicados / colisiones por normalización | 0 / 0 | 0 / 0 | 0 / 0 |

Las tres tablas FST coinciden con IO-02.1. Se verificaron 7.710 entradas de archivo. Todos los
nombres eran ASCII y no se observaron nombres vacíos ni los caracteres problemáticos comprobados
por la sonda. El recuento de colisiones combina normalización NFC, caja y espacios o puntos finales
dentro de cada directorio. La política completa de extracción sigue pendiente.

### Directorios y extensiones

Cada celda de directorio contiene archivos directos y sus bytes. La raíz tiene como descendientes
todos los archivos de su región. Los dos subdirectorios están directamente bajo la raíz.

| Directorio | `GXXP01` | `GXXE01` | `GXXJ01` |
|---|---:|---:|---:|
| `/` | 2.630 / 1.109.798.373 | 2.559 / 1.083.100.261 | 2.512 / 1.078.355.717 |
| `/movie` | 0 / 0 | 0 / 0 | 0 / 0 |
| `/sound` | 3 / 5.728.896 | 3 / 5.728.896 | 3 / 5.728.896 |

La raíz contiene `.bin`, `.bnr`, `.fsys` y `.toc`. Los tres archivos de `/sound` tienen
extensión `.samp` y `/movie` está vacío en las muestras. Se observaron cinco extensiones, todas
en minúsculas, con cero archivos sin extensión y cero variantes de caja.

| Región | Extensión | Archivos | Bytes totales | Mínimo | Máximo | Media |
|---|---|---:|---:|---:|---:|---:|
| `GXXP01` | `.bin` | 17 | 1.261.381 | 6.948 | 107.328 | 74.198,88 |
| `GXXP01` | `.bnr` | 1 | 8.096 | 8.096 | 8.096 | 8.096,00 |
| `GXXP01` | `.fsys` | 2.611 | 1.108.442.464 | 160 | 136.765.088 | 424.527,94 |
| `GXXP01` | `.samp` | 3 | 5.728.896 | 56.928 | 4.023.712 | 1.909.632,00 |
| `GXXP01` | `.toc` | 1 | 86.432 | 86.432 | 86.432 | 86.432,00 |
| `GXXE01` | `.bin` | 17 | 1.265.189 | 6.948 | 107.616 | 74.422,88 |
| `GXXE01` | `.bnr` | 1 | 6.496 | 6.496 | 6.496 | 6.496,00 |
| `GXXE01` | `.fsys` | 2.540 | 1.081.744.288 | 160 | 131.180.768 | 425.883,58 |
| `GXXE01` | `.samp` | 3 | 5.728.896 | 56.928 | 4.023.712 | 1.909.632,00 |
| `GXXE01` | `.toc` | 1 | 84.288 | 84.288 | 84.288 | 84.288,00 |
| `GXXJ01` | `.bin` | 7 | 367.365 | 6.948 | 102.752 | 52.480,71 |
| `GXXJ01` | `.bnr` | 1 | 6.496 | 6.496 | 6.496 | 6.496,00 |
| `GXXJ01` | `.fsys` | 2.503 | 1.077.899.040 | 160 | 135.317.056 | 430.642,84 |
| `GXXJ01` | `.samp` | 3 | 5.728.896 | 56.928 | 4.023.712 | 1.909.632,00 |
| `GXXJ01` | `.toc` | 1 | 82.816 | 82.816 | 82.816 | 82.816,00 |

## Comparación regional

El eje de ruta cuenta un grupo por ruta interna exacta. Hay **2.633 rutas distintas**. Las tres
regiones comparten **2.515**. Otras **47** aparecen en Europa y Estados Unidos, y **71** solo en
Europa. Las demás combinaciones tienen cero rutas. Cada comparación por pares clasifica una ruta
una sola vez. Cuando ambos lados existen, la diferencia de tamaño se cuenta por separado de la
diferencia de SHA-256 con el mismo tamaño.

La auditoría independiente encontró **236 rutas comunes a las tres regiones con tres contenidos
distintos**. El resultado permite acotar comprobaciones de IO-02.4. Las causas de esas diferencias
siguen pendientes de investigación.

| Par (izquierda / derecha) | Misma ruta y contenido | Misma ruta, tamaño distinto | Misma ruta y tamaño, hash distinto | Solo izquierda | Solo derecha |
|---|---:|---:|---:|---:|---:|
| `GXXP01` / `GXXE01` | 2.279 | 218 | 65 | 71 | 0 |
| `GXXP01` / `GXXJ01` | 2.222 | 226 | 67 | 118 | 0 |
| `GXXE01` / `GXXJ01` | 2.223 | 207 | 85 | 47 | 0 |

La diferencia Europa–Estados Unidos se explica en el recuento por 71 rutas FSYS adicionales.
Estados Unidos tiene 47 más que Japón, 37 FSYS y 10 BIN. Europa tiene 118 más que Japón, 108 FSYS
y 10 BIN. Todas las rutas adicionales están directamente en la raíz. Los diez BIN adicionales de
Europa y Estados Unidos llevan sufijos que sugieren variantes de localización. El alcance real de
idiomas y la función de esos archivos siguen pendientes de IO-02.4.

El eje de contenido cuenta un grupo por el par tamaño y SHA-256. Selecciona solo lecturas completas
de rangos comprobados. Hay **3.208 grupos** con la siguiente presencia exacta.

| Presencia por contenido | Grupos |
|---|---:|
| Solo Europa | 354 |
| Solo Estados Unidos | 282 |
| Solo Japón | 292 |
| Europa y Estados Unidos | 57 |
| Europa y Japón | 0 |
| Estados Unidos y Japón | 1 |
| Las tres | 2.222 |

Los grupos idénticos compartidos por pares son 2.279 para Europa–Estados Unidos, 2.222 para
Europa–Japón y 2.223 para Estados Unidos–Japón. Incluyen los 2.222 grupos comunes a las tres.
Se encontraron cero grupos de contenido duplicado dentro de una región y cero grupos con
contenido idéntico bajo rutas distintas. Las 928 variantes de contenido presentes en una sola
región incluyen versiones distintas de archivos con rutas compartidas. Un hash identifica los
bytes lógicos leídos. La función de un archivo y la autenticidad del volcado requieren otras
evidencias.

## Fuentes y límites

Las cifras proceden de las sondas privadas de IO-02.2. Un segundo cálculo sobre los manifiestos
revisó recuentos, extensiones, rutas, grupos de contenido y los 7.710 hashes entre dos pasadas.
Las comprobaciones de fronteras de IO-02.1 se reutilizaron por la coincidencia del hash físico.
La profundidad de los formatos, el contenido interno de FSYS y la validación física en 3DS
siguen pendientes. [Especificación FST y fuentes](01_gamecube_disc.md) ·
[Identificación de recursos](05_resource_classification.md)
