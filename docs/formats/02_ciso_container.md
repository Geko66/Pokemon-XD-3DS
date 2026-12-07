# 02 — Contenedor CISO de bloques dispersos para GameCube

## Alcance

Especificación de investigación IO-02.1-R1. Las tres copias examinadas usan una cabecera CISO de tamaño
fijo, bloques almacenados completos y metadatos NKit v2 al final. El acceso posicionado permite leer la
cabecera lógica y la FST con buffers acotados. [01 — Imagen lógica GameCube y FST](01_gamecube_disc.md) ·
[03 — Comparación regional](03_regional_disc_comparison.md)

## Fuentes

Consulta del 7 de diciembre de 2026. Se describen hechos del formato y resultados observados.

| Fuente y revisión | Sección y evidencia | Licencia y límite |
|---|---|---|
| Dolphin 2509, `f0519d4f6cfa650846674d0b15849035b4c27e74`, [CISOBlob.h](https://github.com/dolphin-emu/dolphin/blob/f0519d4f6cfa650846674d0b15849035b4c27e74/Source/Core/DiscIO/CISOBlob.h) y [CISOBlob.cpp](https://github.com/dolphin-emu/dolphin/blob/f0519d4f6cfa650846674d0b15849035b4c27e74/Source/Core/DiscIO/CISOBlob.cpp) | Cabecera `0x8000`, mapa de presencia, longitud como cota superior, lectura por partes y relleno lógico con ceros | GPL-2.0-or-later. Referencia técnica de la vista CISO base. El código trata cualquier valor distinto de `1` como ausencia, aunque la cabecera documenta solo `0` y `1` |
| Wiimms ISO Tools, [ISO Images §2.4](https://wit.wiimm.de/info/iso-images.html) y [wit info, image-format](https://wit.wiimm.de/wit/cmd-info.html), páginas sin revisión visible | Nombres CISO y WBI, bloques en orden ascendente y atributo `nosize` | Fuente independiente de Dolphin para el orden y la ausencia de longitud original exacta en CISO. Licencia de las páginas sin identificar. Las recomendaciones para cargadores pertenecen a esas herramientas |
| `file` 5.46, [magic/Magdir/console en FILE5_46](https://github.com/file/file/blob/FILE5_46/magic/Magdir/console) y [COPYING](https://github.com/file/file/blob/FILE5_46/COPYING) | Reglas de reconocimiento para formatos que comparten `CISO` | BSD de dos cláusulas. Sus coincidencias son heurísticas y el fichero cita `CISOBlob.h` de Dolphin para la variante GameCube/Wii |
| `nod`, `ebd80cac99b48a323200d84365e07a58cc27412d`, [nkit.rs](https://github.com/encounter/nod/blob/ebd80cac99b48a323200d84365e07a58cc27412d/nod/src/io/nkit.rs) y [ciso.rs](https://github.com/encounter/nod/blob/ebd80cac99b48a323200d84365e07a58cc27412d/nod/src/io/ciso.rs) | Cabecera y campos opcionales NKit, orden de bits y localización de los metadatos tras los bloques CISO | MIT OR Apache-2.0. Implementación CISO independiente de Dolphin. Para NKit se contrasta esta implementación con los valores y la coherencia interna de las tres copias. Alcance limitado a los campos observados |

## Estructura física

```text
0x0000          0x0004               0x0008                0x8000
+---------------+--------------------+---------------------+-------------------------+
| firma CISO    | B (u32 LE)         | 0x7ff8 bytes de mapa| bloques presentes       |
+---------------+--------------------+---------------------+-------------------------+
                                                             después: posible sufijo
```

| Offset físico | Bytes | Campo | Interpretación |
|---|---:|---|---|
| `0x0000` | 4 | Magic | Bytes ASCII `CISO` (`43 49 53 4f`). Para una lectura como `u32` LE resulta `0x4f534943` |
| `0x0004` | 4 | `B`, `u32` little-endian | Bytes por bloque. Debe ser mayor que cero antes de dividir o traducir offsets |
| `0x0008` | `0x7ff8` | Mapa, un byte por bloque | `0` ausente y `1` presente. El mapa determina la presencia. Los bloques presentes se almacenan en orden lógico ascendente |
| `0x8000` | `B × N_presentes` | Datos mapeados | Concatenación de bloques de tamaño `B` |
| Final de datos mapeados | Variable | Sufijo físico opcional | Queda fuera del mapa y de su capacidad lógica. En las tres copias contiene metadatos NKit v2 |

La cabecera descrita carece de un campo de versión y de un campo de tamaño original exacto. Los bloques
ausentes se leen como ceros virtuales. Al coincidir los primeros cuatro bytes con el CSO de PSP, el magic
solo sirve como primer filtro. En PSP el campo de `0x04` pertenece a otra estructura y el índice usa un
esquema de compresión diferente. En esta copia, el mapa binario, el tamaño disponible de los bloques y
una cabecera GameCube válida en la vista lógica corroboran conjuntamente la variante.

## Traducción y guardas

Para un offset lógico `L`, usar `i = L / B` por división entera y `r = L % B`. Si `mapa[i]` vale `1`,
sea `P(i)` el número de valores `1` en los índices anteriores a `i`. El byte está en el offset físico
`0x8000 + P(i) × B + r`. Con `mapa[i] = 0`, el byte es cero. Un vector de sumas prefijas permite
calcular `P(i)` sin recorrer el mapa para cada lectura. Con `0x7ff8` entradas, una suma prefija máxima
de `32.760` cabe en un entero de 16 bits sin signo.

Para leer un intervalo, validar todo su rango antes de traducirlo. Dividirlo a continuación en tramos
de hasta `B - r` bytes y tratar cada tramo según su propia marca de presencia. Se admite longitud cero
hasta el final lógico sin efectuar lecturas. El mapa define una **capacidad**, `0x7ff8 × B`. El final del
último bloque presente define una **extensión almacenada en el espacio lógico**. El tamaño nominal de un
disco GameCube es una tercera magnitud, documentada en [01](01_gamecube_disc.md).

- Comprobar la longitud mínima de la cabecera, la firma y `B > 0`. El modo estricto propone aceptar
  solo marcas `0` y `1`. La política de compatibilidad para otras marcas queda pendiente.
- Con `S` como tamaño físico y `H = 0x8000`, verificar `H <= S` y `N_presentes <= (S - H) / B`
  antes de multiplicar. Así se comprueba que todos los bloques completos caben en el archivo.
- Comprobar que la capacidad lógica y cada conversión caben en el tipo de offset. Validar `L <= límite`
  y `longitud <= límite - L`. Para cada tramo presente, volver a comprobar el rango físico y tratar
  una lectura corta como error. La implementación de PC debe usar offsets de archivo de al menos 64 bits.
- Mantener acotados los buffers de lectura y la memoria del mapa. Calcular con `uint64_t` y convertir a
  `size_t` después de comprobar el límite. Un tamaño de bloque grande no obliga a reservar ese tamaño.
- Registrar los bytes físicos sobrantes y excluirlos de la traducción lógica. Comprobar si forman
  metadatos NKit en el final calculado de los datos CISO. Admitir su ausencia y tratar un sufijo
  desconocido como opaco. Un requisito general de fin físico exacto excluiría las tres muestras.

El backend de PC expondrá una interfaz de lectura lógica compartida con ISO plano. Para la cabecera utiliza
`xd_binary_reader_read_u32_le` de IO-01 sobre un buffer acotado y `xd_binary_reader_read_u8` para las marcas.
El backend se encarga de E/S, offsets y límites globales. La capa de interpretación de disco usa las
funciones big-endian de IO-01 sobre los bytes que entrega esa interfaz.

## Metadatos NKit v2 observados

Las tres copias contienen la marca `NKIT  v2` justo al final de los bloques CISO. Para Europa el sufijo
ocupa el intervalo físico `[0x43008000, 0x43008240)`. Su longitud de 576 bytes coincide exactamente con
68 bytes de cabecera y 508 bytes de mapa de relleno. La marca, los campos y la coincidencia entre los dos
mapas respaldan que las imágenes se empaquetaron con metadatos NKit y se omitió el relleno pseudoaleatorio.
[Lectura del sufijo CISO en nod](https://github.com/encounter/nod/blob/ebd80cac99b48a323200d84365e07a58cc27412d/nod/src/io/ciso.rs) ·
[Campos NKit en nod](https://github.com/encounter/nod/blob/ebd80cac99b48a323200d84365e07a58cc27412d/nod/src/io/nkit.rs)

| Offset relativo al sufijo | Tamaño | Campo y valor observado |
|---|---:|---|
| `+0x00` | 8 | ASCII `NKIT  v2` |
| `+0x08` | 2 | `u16` BE, longitud de cabecera `0x44` (68 bytes) |
| `+0x0a` | 2 | `u16` BE, banderas `0x005f`. Los bits `0x01` a `0x10` indican los cinco campos siguientes. `nod` denomina `Encrypted` al bit `0x40`, cuyo significado para estas copias GameCube queda sin verificar |
| `+0x0c` | 8 | `u64` BE, tamaño original declarado de 1.459.978.240 bytes (`0x57058000`) |
| `+0x14` | 4 | `u32` BE, CRC32 declarado |
| `+0x18` | 16 | Secuencia de bytes, MD5 declarado |
| `+0x28` | 20 | Secuencia de bytes, SHA-1 declarado |
| `+0x3c` | 8 | `u64` BE, XXH64 declarado |
| `+0x44` | 508 | Mapa de relleno pseudoaleatorio. La ranura `i` usa el byte `i / 8` y el bit `7 − (i % 8)`, numerado desde el bit menos significativo |

Para este CISO, la longitud de mapa usada por `nod` equivale a
`ceil(ceil(8.511.160.320 / B) / 8)` bytes. Es un dimensionamiento de los metadatos, independiente del
tamaño efectivo de un disco GameCube. En Europa los 161 bits activos corresponden exactamente a las
ranuras ausentes `[3, 164)` dentro del rango efectivo. Ningún bit activo apunta a una ranura presente
o fuera de ese rango. Los hashes declarados son compatibles con la intención de identificar la imagen
restaurada. Sus valores, conservados en el informe privado, quedan sin verificar.

La vista CISO base entrega ceros para toda ranura ausente. El mapa NKit indica que esas 161 ranuras
europeas corresponden a relleno pseudoaleatorio en la imagen original. Restaurar el disco exigiría
reproducir ese relleno y verificar el resultado completo. Los rangos de la FST y de los archivos no tocan
las ranuras omitidas en ninguna muestra. Esa comprobación acredita la cobertura del mapa, mientras la
integridad del contenido requeriría una verificación independiente.

La validación futura debe comprobar versión, longitud mínima, coherencia entre banderas y longitud de
cabecera, y longitud del mapa antes de leerlo. Ha de cotejar el tamaño declarado con la capacidad lógica
y verificar si los bits de relleno apuntan a ranuras ausentes dentro de la extensión declarada. Debe
registrar por separado las ausencias sin bit activo, ya que las dos marcas representan propiedades
distintas. Ante metadatos incompatibles o incompletos, informar del error y prescindir de ellos para la
restauración. Los campos NKit son informativos para la vista base. La restauración completa queda aplazada
y la prioridad es extraer correctamente los recursos.

## Resultados directos de la copia europea

| Magnitud | Resultado |
|---|---:|
| Tamaño físico | 1.124.106.816 bytes (`0x43008240`) |
| Firma | `CISO` |
| Cabecera e inicio de datos | 32.768 bytes (`0x8000`) |
| Tamaño de bloque `B` | 2.097.152 bytes (`0x200000`, 2 MiB) |
| Entradas del mapa | 32.760 (`0x7ff8`) |
| Bloques presentes y ausentes | 536 y 32.224. Todas las marcas son `0` o `1` |
| Bytes almacenados según el mapa | 1.124.073.472 |
| Final físico exclusivo de datos mapeados | 1.124.106.240 (`0x43008000`) |
| Sufijo físico | NKit v2, 576 bytes, de los que 82 son distintos de cero |
| Capacidad lógica total del mapa | 68.702.699.520 bytes (`0xfff000000`) |
| Último bloque presente y final exclusivo redondeado | Índice `696` y 1.461.714.944 bytes (`0x57200000`) |
| Tamaño efectivo y tamaño original declarado en NKit | 1.459.978.240 bytes (`0x57058000`), coincide con el nominal GameCube |
| Bloques que intersectan el rango efectivo | 697 en total. 536 presentes y 161 ausentes, todos ellos marcados como relleno NKit |
| Entradas fuera del rango efectivo | 32.063, todas ausentes |
| Último bloque, índice `696` | 360.448 bytes dentro del disco efectivo |
| Cola lógica almacenada más allá del tamaño nominal | 1.736.704 bytes del último bloque presente, todos cero. Independiente del sufijo físico de 576 bytes |

Los 536 bloques presentes caben en el rango físico mapeado. Un contraste posicionado confirmó que la FST
empieza en el bloque lógico `2` a 510.976 bytes del inicio de bloque, con dos bloques presentes anteriores.
Su intervalo físico es `[0x484c00, 0x49af74)`. El contraste reprodujo el conteo sin enumerar nombres.

R1 contrastó lecturas de 16 bytes con ocho bytes a cada lado de cada frontera. Dentro del rango efectivo
hay 696 fronteras de bloque. La frontera saliente de la última ranura (`696→697` en `0x57200000`) eleva
el recuento a 697 con la convención de la auditoría. Está fuera del tamaño efectivo y dentro de la
capacidad del mapa. Se comprobó por separado el cruce del final efectivo en `0x57058000`, que cae dentro
de la ranura 696. La suma `536 + 161 = 697` cuenta las ranuras que intersectan el disco. El recuento de
697 fronteras incluye la frontera saliente. Todas las muestras coincidieron con el oráculo posicionado.

| Transición | Fronteras interiores | Con frontera saliente | Primer offset lógico muestreado |
|---|---:|---:|---:|
| presente → presente | 534 | 534 | 2.097.144 |
| presente → ausente | 1 | 2 | 6.291.448 |
| ausente → ausente | 160 | 160 | 8.388.600 |
| ausente → presente | 1 | 1 | 343.932.920 |

El SHA-256 completo coincidió antes y después del análisis de cada copia. Identifica el contenedor
inspeccionado. Las cabeceras, las FST y NKit aportan evidencia de las estructuras observadas. Quedan
pendientes la verificación de los hashes originales declarados, la restauración y la comparación con
un volcado de referencia.

## Pruebas sintéticas propuestas

Los siguientes casos usan bytes inventados. Para el ejemplo de frontera, `B=4` y la parte inicial del mapa
contiene `[1, 0, 1]`, con todas las posiciones posteriores a cero. Los dos bloques físicos contienen
`10 11 12 13` y `20 21 22 23` en hexadecimal. Leer ocho bytes a partir de `L=2` debe dar
`12 13 00 00 00 00 20 21` sin reservar espacio para la imagen lógica.

| Caso | Entrada sintética y resultado esperado |
|---|---|
| Cabecera válida y truncada | Firma y cabecera de `0x8000` bytes con cuerpo coherente. Reducir a `0x7fff` y rechazar |
| Magic incorrecto y variante diferente | Alterar la firma o usar la firma `CISO` con campos de otra variante. Rechazar al validar el layout interior |
| Tamaño inválido y mapa inválido | `B=0` o marca `2` en modo estricto. Rechazar antes de traducir offsets |
| Bloques presentes y ausentes | Mapa `[1,0,1]`. Comprobar rango físico almacenado y ceros para el hueco |
| Fronteras | Ejercer las cuatro combinaciones de presencia. Comprobar el resultado y que una lectura tras el fin falla |
| Cuerpo truncado y offsets físicos inválidos | Marcar dos bloques presentes y guardar solo uno. Rechazar antes de la lectura lógica |
| Sufijo no mapeado | Añadir bytes inventados no nulos después del cuerpo. Informar el sobrante y conservar el mismo mapa lógico |
| NKit v2 válido | Sufijo inventado con versión, campos y mapa de longitud coherente. Comprobar tamaño declarado, marcas de relleno y alcance informativo |
| NKit truncado | Probar menos de 12 bytes de preámbulo, cabecera declarada incompleta y mapa físicamente corto. Identificar metadatos truncados |
| Tamaño NKit incoherente | Longitud de cabecera incompatible con sus banderas. Detectar antes de acceder a campos o al mapa |
| Mapas incoherentes | Activar un bit de relleno para una ranura presente o posterior al rango efectivo. Informar la incoherencia. Un hueco sin bit se registra por separado |
| Desbordamientos y memoria | Usar offsets cercanos a `UINT64_MAX`, un tamaño de bloque extremo y tamaños mayores que `SIZE_MAX`. Rechazar intervalos fuera de rango antes de sumar y respetar los límites de memoria |

Quedan pendientes el parser definitivo, el significado del bit `0x40`, la restauración y la compatibilidad
con otras variantes. Los formatos adicionales se evaluarán antes de incorporarse. El extractor conservará
por separado el tamaño físico, la capacidad del mapa, la extensión almacenada y el tamaño efectivo.
