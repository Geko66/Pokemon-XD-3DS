# 01 — Imagen lógica GameCube y File System Table

## Alcance

Especificación de investigación IO-02.1-R1. Todos los offsets de este documento son **lógicos** y se cuentan
en bytes desde el inicio del disco GameCube, salvo los índices de FST y los offsets relativos indicados.
Una imagen plana entrega estos bytes directamente. En las copias examinadas los entrega la vista descrita
en [02 — Contenedor CISO](02_ciso_container.md). Los valores de las tablas de este documento corresponden
a Europa. [03 — Comparación regional](03_regional_disc_comparison.md) registra las tres copias. La inspección
se limita a cabeceras, metadatos de la FST y comprobaciones de rango.

## Fuentes

Consulta del 7 de diciembre de 2026. Las descripciones siguientes se basan en hechos sobre los formatos.

| Fuente y revisión | Sección y evidencia | Licencia y límite |
|---|---|---|
| [Yet Another GameCube Documentation](https://hitmen.c02.at/files/yagcd/yagcd/chap13.html), edición cuyo [índice](https://hitmen.c02.at/files/yagcd/yagcd/index.html) indica 23-12-2006 | §§13.1–13.4. Tamaño nominal, cabecera, BI2, apploader y campos de la FST | Licencia de la página sin identificar. Referencia descriptiva, distinta de las implementaciones citadas. Las notas dudosas quedan fuera de la especificación |
| Dolphin 2509, `f0519d4f6cfa650846674d0b15849035b4c27e74`, [FileSystemGCWii.cpp](https://github.com/dolphin-emu/dolphin/blob/f0519d4f6cfa650846674d0b15849035b4c27e74/Source/Core/DiscIO/FileSystemGCWii.cpp#L89-L124) y [selección de plataforma](https://github.com/dolphin-emu/dolphin/blob/f0519d4f6cfa650846674d0b15849035b4c27e74/Source/Core/DiscIO/FileSystemGCWii.cpp#L226-L289) | Dirección y decodificación del nombre, índices del árbol, unidades de offset, NUL final y límite de tamaño | GPL-2.0-or-later. Comportamiento de una implementación. Se contrasta con YAGCD y las copias, y los límites de Dolphin quedan como referencia |
| Dolphin 2509, [VolumeDisc.cpp](https://github.com/dolphin-emu/dolphin/blob/f0519d4f6cfa650846674d0b15849035b4c27e74/Source/Core/DiscIO/VolumeDisc.cpp#L67-L74), [VolumeGC.cpp](https://github.com/dolphin-emu/dolphin/blob/f0519d4f6cfa650846674d0b15849035b4c27e74/Source/Core/DiscIO/VolumeGC.cpp) y [Enums.h](https://github.com/dolphin-emu/dolphin/blob/f0519d4f6cfa650846674d0b15849035b4c27e74/Source/Core/DiscIO/Enums.h#L41-L49) | Ventana de lectura de título, región de BI2 y significado del valor `2` | GPL-2.0-or-later. Una región de disco identifica un mercado, con independencia de los idiomas presentes en un título concreto |
| [WiiBrew, Wii disc, página vigente](https://wiibrew.org/wiki/Wii_disc), cuyo enlace permanente indica la revisión 122714 | § «System Area» y tabla de particiones. Códigos de región y firmas de plataforma | Fuente independiente de YAGCD para firmas y región. Licencia de la página sin identificar. La URL directa de la revisión 122714 devolvió HTTP 403 a Claude y se consultó la página vigente |
| Microsoft Learn, [Naming Files, Paths, and Namespaces](https://learn.microsoft.com/en-us/windows/win32/fileio/naming-a-file), actualización 2024-08-28, y [File streams](https://learn.microsoft.com/en-us/windows/win32/fileio/file-streams), actualización 2025-07-08 | Restricciones de nombres y rutas Win32 y sintaxis de flujos NTFS | Fuente del host, independiente de la documentación de GameCube. Documentación del [repositorio Win32 bajo CC BY 4.0](https://github.com/MicrosoftDocs/win32/blob/docs/LICENSE). Los límites dependen del sistema de archivos y de la API |

## Estructura y cabecera

```text
Offset lógico     Contenido
0x0000–0x043f     Cabecera de arranque (0x440 bytes)
0x0440–0x243f     BI2 (0x2000 bytes)
0x2440            Inicio del apploader
[DOL offset]      Inicio del ejecutable DOL
[FST offset]      Entradas de 12 bytes seguidas por la tabla de nombres
[offsets FST]     Rangos declarados de archivos
```

Las últimas tres líneas son referencias, sin imponer orden ni contigüidad. El tamaño nominal de un disco
GameCube estándar es 1.459.978.240 bytes (`0x57058000`). El tamaño efectivo disponible lo comunica la vista
lógica. El valor nominal es una referencia aparte para detectar discrepancias. [YAGCD §13](https://hitmen.c02.at/files/yagcd/yagcd/chap13.html)

| Offset | Bytes | Tipo y orden | Significado y comprobación | Valor observado y evidencia |
|---|---:|---|---|---|
| `0x0000` | 4 | ASCII fijo | Código de juego. Contiene prefijo de plataforma, dos caracteres de título y código de región | `GXXP`, lectura lógica de cabecera |
| `0x0000` | 1 | ASCII | Código de plataforma dentro del identificador. Se contrasta con la firma de disco | `G`, lectura de cabecera |
| `0x0003` | 1 | ASCII | Código de región. `P` corresponde al mercado PAL. Los idiomas requieren inspección aparte | `P`, lectura de cabecera |
| `0x0004` | 2 | ASCII fijo | Código de fabricante. Junto al código de juego forma el identificador de seis caracteres | `01` e identificador `GXXP01`, lectura de cabecera |
| `0x0006` | 1 | `u8` | Número de disco | `0`, lectura de cabecera |
| `0x0007` | 1 | `u8` | Revisión declarada | `0`, lectura de cabecera |
| `0x0018` | 4 | `u32` BE | Posición de la firma Wii. Permite distinguir el tipo de imagen antes de interpretar el resto | `0x00000000`, lectura de cabecera |
| `0x001c` | 4 | `u32` BE | Firma GameCube. Se exige `0xc2339f3d` para el backend GameCube | `0xc2339f3d`, lectura de cabecera |
| `0x0020` | `0x3e0` según YAGCD | Campo de bytes acotado | Título interno. Buscar NUL dentro de la ventana elegida. Dolphin examina `0x60` bytes y WiiBrew describe 64 desde el mismo inicio | `POKeMON XD`, ASCII. Primer NUL en `0x2a`, dentro de las tres ventanas |
| `0x0420` | 4 | `u32` BE | Offset lógico del DOL. Comprobar que apunta dentro de la imagen antes de usarlo | `0x00020300` (131.840), dentro del mapa y de un bloque presente. Contenido del DOL pendiente |
| `0x0424` | 4 | `u32` BE | Offset lógico de la FST. Validar junto al tamaño | `0x0047cc00` (4.705.280), lectura de cabecera y contraste físico |
| `0x0428` | 4 | `u32` BE | Longitud de la FST. Debe haber espacio para la raíz y todas las entradas declaradas | `0x00016374` (90.996), intervalo comprobado `[0x47cc00, 0x492f74)` |
| `0x042c` | 4 | `u32` BE | Reserva máxima declarada para la FST. Comparar con el tamaño real sin usarla para delimitar la tabla leída | `0x00016374` (90.996), coincide con el tamaño real |
| `0x0458` | 4 | `u32` BE | Región de BI2, en `0x18` dentro de BI2 | `2` (PAL), lectura lógica del bloque presente |

`BE` indica big-endian. Los campos ASCII fijos se tratan como bytes, con longitud explícita y sin presuponer
terminador. El contraste físico obtuvo el mismo inicio y conteo de la FST al convertir el puntero lógico en
un rango del contenedor. [YAGCD §§13.1–13.2](https://hitmen.c02.at/files/yagcd/yagcd/chap13.html) ·
[Mapa de regiones](https://github.com/dolphin-emu/dolphin/blob/f0519d4f6cfa650846674d0b15849035b4c27e74/Source/Core/DiscIO/Enums.h#L41-L49)

### Diferencia con Wii

GameCube utiliza la imagen lógica del disco directamente. En el caso Wii hay que seleccionar una partición
y trabajar en su vista de datos. El lector de referencia escala por cuatro los offsets de archivo de Wii
y usa escala uno en GameCube. Los índices de directorio y las longitudes de archivos conservan sus propios
significados. La firma de `0x18` y la de `0x1c` se comprueban antes de elegir las reglas de la plataforma.
[WiiBrew, Wii disc](https://wiibrew.org/wiki/Wii_disc) ·
[Dolphin, selección de escala](https://github.com/dolphin-emu/dolphin/blob/f0519d4f6cfa650846674d0b15849035b4c27e74/Source/Core/DiscIO/FileSystemGCWii.cpp#L226-L239)

## FST

La FST es un recorrido en preorden. Cada entrada mide 12 bytes. Para `N` entradas, la zona fija ocupa
`12 × N` bytes desde el comienzo de la FST y la tabla de nombres ocupa el resto de su longitud declarada.

| Offset en entrada | Bytes | Interpretación |
|---|---:|---|
| `+0x00` | 1 | Tipo. YAGCD documenta `0` para archivo y `1` para directorio. La copia contiene únicamente esos valores |
| `+0x01` | 3 | Offset `u24` BE en bytes desde el inicio de la tabla de nombres |
| `+0x04` | 4 | `u32` BE. Archivo, offset en bytes desde el origen lógico de GameCube. Directorio, índice de su padre |
| `+0x08` | 4 | `u32` BE. Archivo, tamaño en bytes. Directorio, índice de la primera entrada después de su subárbol. En la raíz equivale a `N` |

La raíz está en el índice cero. Su palabra de padre vale cero en la copia y el cursor del recorrido usa
`N` como final exclusivo. Su campo de nombre vale cero y se omite para construir rutas. Un directorio vacío
tiene final `índice + 1`. Un nombre no raíz debe empezar dentro de la tabla y encontrar un NUL antes de
la frontera de la FST. El nombre es una secuencia de bytes hasta ese NUL. La decodificación para mostrar o
extraer requiere una política explícita y datos de prueba adicionales.

YAGCD llama «next offset» a la última palabra del directorio. El lector de referencia y la estructura
observada la interpretan como **índice exclusivo de entrada**. Dolphin
considera directorio cualquier byte de tipo distinto de cero. Conservar `0` y `1` como alcance de un
modo estricto es una decisión defensiva, con los valores alternativos pendientes de estudiar.
[YAGCD §13.4](https://hitmen.c02.at/files/yagcd/yagcd/chap13.html#sec13.4) ·
[Dolphin, tipo y nombre](https://github.com/dolphin-emu/dolphin/blob/f0519d4f6cfa650846674d0b15849035b4c27e74/Source/Core/DiscIO/FileSystemGCWii.cpp#L89-L124)

### Validación conceptual

1. Verificar tamaño mínimo y firma de cabecera. Comprobar cada intervalo con `inicio <= límite` y
   `longitud <= límite - inicio`. Para CISO, comprobar la presencia física de los bloques de metadatos
   antes de aceptar sus valores como evidencia de la imagen.
2. Leer la raíz solo después de comprobar que existen 12 bytes. Exigir `1 <= N <= tamaño_fst / 12` antes
   de multiplicar. Calcular el inicio y los bytes restantes de la tabla de nombres.
3. Inicializar una pila con el par `(índice raíz, N)`. Para cada índice siguiente, cerrar los directorios
   cuyo final coincide con ese índice. La entrada actual debe quedar dentro del intervalo del padre activo.
4. En directorios, comprobar que el padre coincide con el de la pila y que `índice < fin <= fin_del_padre`
   antes de apilar. Los padres preceden a sus hijos y los finales no cruzan los límites ancestrales. Estas
   reglas evitan ciclos y rechazan subárboles inconsistentes. Aplicar un límite explícito de profundidad.
5. Validar cada referencia de nombre y su terminador. Para los archivos comprobar los rangos frente a la
   longitud lógica. Registrar si una extensión usa bloques ausentes en el contenedor. La presencia física
   identifica los bloques almacenados y no certifica el contenido de los archivos.

Los límites de memoria y tiempo son políticas del lector futuro. Debe haber un máximo configurable de
tamaño FST, además de límites para la lectura y la profundidad. La sonda usó un máximo de 8 MiB por lectura
y profundidad máxima de 1.024 directorios bajo la raíz. Dolphin usa un máximo de 128 MiB por FST y exige
un NUL al final de la tabla. El lector futuro puede adoptar un perfil que verifique ese NUL global,
además de comprobar cada nombre referenciado. Puede paginar entradas y nombres, con un presupuesto
independiente para la pila. La validez individual de los rangos se comprueba aunque existan
solapamientos. R1 contó por separado los pares de archivos con rangos positivos solapados.

Para extracción posterior, validar cada nombre como componente antes de construir la ruta. Rechazar
componentes vacíos, `.` y `..`, rutas absolutas, prefijos de unidad y UNC, `/`, `\` y nombres reservados
del sistema de destino. En Windows, rechazar también `<`, `>`, `:`, `"`, `|`, `?`, `*` y los
controles ASCII `0x00–0x1f`. Rechazar `nombre:flujo` para impedir el acceso a flujos alternativos NTFS.
Comprobar el límite de cada componente y de la ruta completa según la API y el sistema de archivos del
host. Comprobar nombres equivalentes por mayúsculas, normalización, espacios o puntos finales y alias
propios de la plataforma. Planificar colisiones y sobrescrituras antes de escribir.
Abrir los destinos bajo un directorio autorizado, evitando enlaces simbólicos y puntos de reanálisis en
toda la cadena, y comprobar el confinamiento en el momento de la escritura con las primitivas del host.
Estas condiciones son políticas de extracción, distintas de las reglas binarias de la FST.

Conservar los bytes del nombre hasta el primer NUL. Dolphin decodifica los nombres de FST como
Shift-JIS. La codificación del futuro extractor se fijará con evidencia según el formato y, cuando
proceda, la región y revisión. Probar decodificación estricta, tratar secuencias inválidas o no
representables como error o mediante una conversión reversible explícita, y aplicar las reglas del
host después de decodificar. Comprobar colisiones antes de escribir. Tras el NUL pueden comenzar
otros datos de la tabla. Un nombre ya decodificado o suministrado a la capa de extracción con NUL
interno se rechaza para evitar que una API lo trunque.
[Decodificación en Dolphin](https://github.com/dolphin-emu/dolphin/blob/f0519d4f6cfa650846674d0b15849035b4c27e74/Source/Core/DiscIO/FileSystemGCWii.cpp#L89-L124) ·
[Reglas de nombres Win32](https://learn.microsoft.com/en-us/windows/win32/fileio/naming-a-file) ·
[Flujos NTFS](https://learn.microsoft.com/en-us/windows/win32/fileio/file-streams)

### Resultados directos del recorrido

| Comprobación | Resultado observado |
|---|---|
| Raíz | Tipo `1`, campo de nombre `0`, padre `0`, final exclusivo `2.636` |
| Conteo | 2.636 entradas. 2.633 archivos y 3 directorios incluida la raíz, o 2 sin ella |
| Tabla fija y nombres | 31.632 bytes (`0x7b90`) y 59.364 bytes (`0xe7e4`), respectivamente |
| Nombres no raíz | Todas las referencias dentro de la tabla con un NUL alcanzable. Cero nombres vacíos |
| Árbol | Padres y finales de subárbol consistentes. Profundidad máxima de directorio `1` con raíz a profundidad `0` |
| Archivos | Cero fuera de la capacidad lógica o del tamaño nominal. Cero de tamaño cero. Cero rangos positivos que intersecten bloques ausentes |
| Solapamientos | Cero pares de archivos con rangos positivos solapados. La validez estructural y la cobertura del mapa no verifican la integridad del contenido |
| Mayor final de archivo | 1.459.978.240 (`0x57058000`), coincide con el límite nominal |
| Contraste | Lectura física de la tabla en `[0x484c00, 0x49af74)` confirma el conteo. La sonda no leyó el contenido de los archivos enumerados |

El identificador, la región declarada, los punteros y los conteos son metadatos observados. El código PAL
corresponde a ese mercado. El nombre exterior sugiere cinco idiomas y su confirmación queda pendiente
de IO-02.4. Ningún rango de archivo ni de la FST intersecta las ranuras omitidas que NKit clasifica como
relleno pseudoaleatorio. La vista lógica CISO las presenta como ceros. Los hashes declarados por NKit
siguen sin verificar y comprobar la integridad del disco requiere evidencia por separado.
[Metadatos NKit v2](02_ciso_container.md#metadatos-nkit-v2-observados)

La planificación previa asumía `GXXE01`, mientras la copia inicial es `GXXP01`. El director técnico
ha fijado `GXXP01` como objetivo inicial del port y `GXXE01` como referencia prioritaria del decomp
cuando la revisión sea compatible. `GXXJ01` amplía el contraste regional. Los tres identificadores se
verificaron en las cabeceras lógicas. [Estrategia regional](03_regional_disc_comparison.md)

## Arquitectura futura e integración con IO-01

```text
Archivo local -> lectura física posicionada -> backend ISO o CISO -> lectura lógica
                                                                  |
                                                         buffer acotado + IO-01
                                                                  |
                                                       cabecera GC -> FST -> enumeración
                                                                            |
                                                                   extracción posterior (PC)
```

La capa de PC mantendrá tamaño físico y offsets en `uint64_t`. Convierte a `size_t` solo después de acotar
la cantidad solicitada por el tamaño del buffer y `SIZE_MAX`. El backend ISO reusa la lectura física con
offset lógico igual a físico. El backend CISO traduce la dirección y divide las lecturas en fronteras de
bloque. En ambos casos IO-01 opera sobre la cabecera o el tramo de FST ya cargado en memoria. Utilizar
`xd_binary_reader_read_u32_be`, `xd_binary_reader_read_u8`, `xd_binary_reader_seek` y
`xd_binary_reader_remaining` para campos acotados. Una entrada puede leerse como tres palabras BE y
separar tipo y nombre mediante máscaras. ISO y CISO compartirán la vista lógica. El backend CISO
identificará NKit como metadatos opcionales. Se evaluarán otros formatos antes de incorporarlos.
Identificar la región y revisión antes de interpretar estructuras propias del juego. Priorizar la
extracción correcta, con la restauración NKit completa aplazada. IO-01 conserva su API y el acceso
posicionado mantiene el uso de RAM acotado.

## Pruebas sintéticas propuestas

| Caso | Entrada inventada y resultado esperado |
|---|---|
| Cabecera válida y truncada | Buffer de `0x440` con firma GC y campos dentro de la vista. Repetir con `0x427` bytes y rechazar la cabecera incompleta |
| Firma incorrecta y plataforma Wii | Alterar `0x1c` o aportar solo la firma Wii en `0x18`. Rechazar en el backend GameCube |
| FST mínima / raíz vacía | `(tipo=1, padre=0, fin=1)` en 12 bytes y sin tabla de nombres. Listado vacío |
| FST sin NUL final | Un nombre referenciado sí termina en NUL y queda un byte posterior distinto de cero. El perfil que exige NUL global lo rechaza |
| FST en un bloque ausente | Ubicar la FST en un hueco o hacer que su rango lo cruce. Rechazar el metadato antes de interpretar ceros virtuales |
| Tipos de entrada 2–255 | Rechazo en modo estricto. En modo de compatibilidad que admite tipos no nulos, comprobar las reglas de directorio |
| Archivo único y varios archivos | Raíz `N=2` o `N=3`, nombres sintéticos con NUL y rangos válidos. Verificar conteos y que el límite exacto se acepta |
| Directorios anidados y hermanos | Raíz `N=5`, directorio `1` con final `4`, hijo directorio `2` con final `4`, archivo `3` y hermano `4`. Verificar cierre de ambos subárboles |
| Final de directorio igual al del padre | Subárbol no raíz con el mismo final exclusivo que su padre. Aceptar si los rangos están anidados |
| Último archivo y final lógico exacto | Archivo válido en el índice `N−1` que ocupa hasta el tamaño lógico exclusivo. Aceptarlo con la entrada incluida |
| FST pequeña y número imposible | FST de 11 bytes o raíz con `N` superior a `tamaño/12`. Rechazar antes de multiplicar |
| FST mayor que el límite configurado | Usar una longitud dentro del disco que supere el máximo elegido. Rechazar antes de reservar o leer |
| Offset de nombre inválido y nombre sin NUL | Offset igual a la longitud de nombres, o nombre que llega al final sin NUL. Rechazar |
| Nombres compartidos o solapados | Dos offsets iguales y otro que apunta a un sufijo del mismo nombre. Validar cada referencia y comprobar después las colisiones de destino |
| Offset de nombre `u24` máximo | Probar `0xffffff` dentro y fuera de la tabla sintética, con presupuesto suficiente para el caso válido. Aceptar solo con NUL alcanzable |
| Offset y longitud de archivo inválidos | Inicio fuera del disco, longitud que excede los bytes restantes y un intento de desbordamiento al sumar. Rechazar sin acceder al rango |
| Índices incoherentes y ciclos | Padre igual al propio índice o distinto del padre activo. Final igual al índice o posterior al del padre. Rechazar |
| Solapamiento y límites de memoria | Dos rangos válidos que se solapan para ejercer la política explícita. FST y árbol que superan los límites configurados para probar terminación acotada |
| Nombres peligrosos | `..`, `/x`, `C:\x`, `CON`, nombre con separador y par `A.bin`/`a.bin`. Probar rechazo o informe de colisión en la capa de extracción, sin abrir un destino |
| Nombres Windows y flujos NTFS | Probar `nombre:flujo`, caracteres `<>"\|?*`, controles y un NUL interno en el nombre entregado al extractor. Rechazar antes de abrir un destino |
| Codificación y longitud | Probar una secuencia Shift-JIS válida no ASCII, otra inválida y una ruta que exceda el límite efectivo del host. Comprobar decodificación o error y conservar el confinamiento |

Los valores de ejemplo son sintéticos. Quedan pendientes el parser definitivo, el análisis de regiones e
idiomas, la selección de políticas de extracción y las comprobaciones independientes sobre la copia.
