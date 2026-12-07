# 06 — Estructura de contenedores FSYS

## Alcance y método

La inspección IO-02.3 cubre 7.654 contenedores FSYS de Pokémon XD, revisión 0 en las tres regiones.
Se verificaron los manifiestos de IO-02.2, se recorrió de nuevo la FST y se comprobó la firma de
cada candidato mediante la vista lógica CISO. Las lecturas de miembros se limitaron a cabeceras
de hasta 16 bytes y las verificaciones de intervalos se hicieron sin descomprimir ni extraer.
R1 volvió a recorrer los mismos contenedores e inspeccionó los 32 bytes de cada bloque final.
La cobertura experimental abarca únicamente Pokémon XD.
[Inventario FST](04_file_inventory.md) · [Cobertura FSYS](08_fsys_member_inventory.md)

## Cabecera

Todos los offsets de campos e intervalos de esta sección se expresan en bytes. Un puntero o
desplazamiento almacenado toma como origen el inicio de su contenedor FSYS, salvo indicación
expresa. Se leyó un prefijo de `0x60` bytes. El último campo referenciado termina en `0x4c`
y la tabla de punteros comenzó en `0x60` en los 7.654 contenedores. El contenedor mínimo observado
mide 160 bytes. Estos hechos establecen el alcance comprobado del prefijo, con independencia de
la mínima representación que pudiera admitir otro juego o constructor.

| Offset | Tamaño y tipo | Interpretación y evidencia |
|---|---|---|
| `0x00` | 4 bytes ASCII | Firma `FSYS`, coincide con las 7.654 extensiones |
| `0x04` | 4, u32 BE | Discriminante observado `0x00000201`, `0x00000102` o `0x00000104`. Su significado como versión queda sin acreditar |
| `0x08` | 4, u32 BE | Identificador de grupo según StarsMmd. Varía y se repite en el corpus. No sirve como identidad única |
| `0x0c` | 4, u32 BE | Cantidad de punteros a descriptores. Coincide con los miembros encontrados, de 0 a 836 por contenedor |
| `0x10` | 4, u32 BE | Banderas con valores observados `0x80000000`, `0x80000001`, `0xc0000000` y `0xc0000001`. En contenedores no vacíos, el bit bajo coincide con la presencia de algún nombre alternativo. La semántica de los demás bits queda abierta |
| `0x14`, `0x18` | 4 cada uno, u32 BE | Valores observados `3` y `0x40`. Significado pendiente |
| `0x1c` | 4, u32 BE | Campo desconocido. Se preserva su valor original. Coincide con `0x48` en los 7.654 casos |
| `0x20` | 4, u32 BE | Longitud declarada total. Coincide con el tamaño FST en todos los contenedores |
| `0x24–0x3f` | 28 bytes | Ceros observados. Su función o posible uso en otros casos queda sin determinar |
| `0x40` | 4, u32 BE | Inicio de la tabla de punteros a descriptores. Comprobar el offset antes de `N ≤ (inicio del bloque final − offset) / 4` |
| `0x44` | 4, u32 BE | Inicio de la zona de nombres, acotada en estas muestras por el primer descriptor válido |
| `0x48` | 4, u32 BE | Inicio declarado de datos. Los rangos positivos de los miembros comienzan a partir de este punto |
| `0x4c–0x5f` | 20 bytes | Ceros observados. Función pendiente |
| `S − 0x20` | `0x20` bytes | Inicio del bloque final, con `S` igual al tamaño total. En el corpus contiene 28 bytes cero y cuatro de firma |
| `S − 4` | 4 bytes ASCII | Firma `FSYS` al final del bloque en los 7.654 contenedores |

Los valores de `0x04` cuentan respectivamente 2.594/16/1 en Europa, 2.523/16/1 en Estados
Unidos y 2.486/16/1 en Japón. El cruce de `0x04` con `0x10` muestra combinaciones distintas,
sin justificar una estructura de campos diferente. La longitud declarada incluye el bloque final.
La coincidencia de `0x1c` y `0x48` sugiere una relación con el inicio de datos. StarsMmd llama
`unknown4` al campo `0x1c`. Se observaron valores entre `0x80` y `0x1be40`, con 85 distintos
en Europa, 83 en Estados Unidos y 81 en Japón. Su significado sigue abierto.
[Revisión de StarsMmd](#fuentes)

## Índice, descriptores y nombres

```text
FSYS
  +0x00  Cabecera hasta 0x60
     |
     +-- @0x40 -> N punteros u32 BE, relativos al inicio FSYS
     |               |
     |               +--> prefijo de descriptor de 0x30 bytes
     |                         |--> nombres dentro de la zona @0x44
     |                         +--> intervalo de datos del miembro
     +-- @0x48 -> inicio de la zona de datos [@0x48, S-0x20)
  S-0x20 Inicio del bloque final de 32 bytes
         28 bytes cero observados
  S-4    Marca FSYS
  S      Fin del contenedor
```

El puntero número `i` se lee en `tabla + 4 × i` y contiene por sí mismo la dirección del
descriptor. Los descriptores consecutivos observados distan `0x70` bytes. La sonda sigue
cada puntero y solo interpreta su prefijo de `0x30`. El significado de los bytes entre
prefijos queda pendiente. Los punteros a nombres apuntan hacia la zona de nombres de
su contenedor y los de datos a la zona declarada. Ninguno se usa como offset físico CISO.

| Offset en descriptor | Tamaño y tipo | Interpretación y restricciones observadas |
|---|---|---|
| `+0x00` | 4, palabra BE | La palabra junta los dos primeros bytes, que se tratan como identificador u16, el byte `+0x02` de tipo y el byte `+0x03`, cero en el corpus. Se conservan palabra y partes. El alcance del identificador fuera de su contenedor está por estudiar |
| `+0x04` | 4, u32 BE | Offset del miembro relativo al FSYS. Offset lógico en disco = inicio lógico FSYS + este valor |
| `+0x08` | 4, u32 BE | Tamaño de salida declarado, nunca comprobado mediante descompresión |
| `+0x0c` | 4, u32 BE | Banderas. En las muestras, el bit `0x80000000` coincide con cabecera LZSS y tamaños coherentes |
| `+0x10`, `+0x18`, `+0x28`, `+0x2c` | 4 cada uno, u32 BE | Palabras cero en el corpus. Función desconocida |
| `+0x14` | 4, u32 BE | Longitud almacenada. Comprende la cabecera de 16 bytes cuando hay LZSS |
| `+0x1c` | 4, u32 BE | Puntero a nombre alternativo. Cero indica ausencia observada |
| `+0x20` | 4, u32 BE | Índice de tipo según la fuente. En los 23 tipos observados, su valor es la mitad del byte de tipo. Semántica completa pendiente |
| `+0x24` | 4, u32 BE | Puntero a nombre corto. Todos los miembros observados tienen uno no vacío |

Todos los nombres referenciados terminan en NUL dentro de la zona validada. Los bytes observados
son ASCII. Esto no establece la codificación general. Los nombres alternativos presentes
difieren en bytes de los cortos. La identidad del miembro conserva índice y metadatos de su
contenedor. Los nombres repetidos son observaciones válidas del corpus y el inventario no los
convierte en rutas. Se registran por separado puntero ausente, cadena vacía, referencia inválida
y bytes originales cuando existen.

## Validación y límites

- Verificar la firma, acotar prefijos, exigir límites del contenedor FST y comprobar que el índice
  cabe antes de multiplicar. Vigilar punteros fuera de límites, descriptores truncados y bases mal
  aplicadas. Tratar una lectura corta como error.
- Para un intervalo `[offset, offset + tamaño)`, primero comprobar `offset ≤ límite` y
  `tamaño ≤ límite − offset`. Comprobar el intervalo completo del nombre hasta el NUL y limitar
  la memoria de tabla y nombres. Se usaron límites de sonda de 65.536 entradas y 1.024 bytes por
  búsqueda de nombre, sin otorgarles valor normativo.
- Buscar intersecciones entre miembros y con las franjas de metadatos conocidas. Registrar
  identificadores duplicados y solapamientos, que podrían indicar alias en otros corpus. La
  ausencia observada de solapamientos entre miembros aquí no prohíbe referencias compartidas.
- La sonda R1 usa el intervalo de datos `[inicio de datos, S − 0x20)` del corpus. Un miembro
  positivo puede terminar exactamente en el límite. Un miembro vacío puede apuntar a ese
  límite sin efectuar una lectura. Si un miembro cruza el límite o empieza dentro del bloque
  final con longitud positiva, se diagnostica la invasión y se omite la lectura de su cabecera.
  Se mide por separado la intersección con el prefijo del bloque y con la marca.
- Si la longitud declarada supera el intervalo disponible o la lectura del bloque es corta,
  se registra truncamiento. Si el bloque completo no cabe tras la cabecera o las estructuras
  declaradas exceden los límites, se detiene el recorrido. Con una marca incorrecta también
  se detiene. Con marca correcta y algún byte previo distinto de cero, se registra una
  variante sin interpretar, con estado parcial y límite provisional. La política se aplica
  al corpus y deja abierta la validez de variantes futuras.
- R1 verificó alineación de 32 bytes en los 7.654 inicios de zona de datos y los 25.780
  inicios de miembro de tamaño positivo, tanto respecto al inicio FSYS como en offsets
  del disco lógico. Los tamaños de contenedor son múltiplos de 32. Los offsets de la zona
  de nombres y de los descriptores son múltiplos de 16 respecto al FSYS. Las comprobaciones
  de alineación son observaciones y la sonda no las usa como condición de rechazo.
- El constructor de la revisión citada de StarsMmd reserva `0x20` bytes al final, escribe
  la marca en los últimos cuatro y alinea a 32 bytes el inicio de la zona de datos y el
  inicio de cada miembro. Sus decisiones de escritura corroboran el patrón que se observó.
  El propósito de los primeros 28 bytes finales queda abierto. El inventario los cuenta
  dentro del bloque final y mide el relleno anterior por separado.
  [Fuente](#fuentes) · [Estadísticas de relleno](08_fsys_member_inventory.md#clasificación-y-anomalías)
- Separar validez estructural, consistencia de las declaraciones y conformidad de una futura
  política de extracción. El tamaño de salida no autoriza reservas de memoria. Una posible
  extracción debe rechazar rutas absolutas, escapes de directorio, alias de nombres, rutas
  reservadas, controles y enlaces peligrosos antes de escribir en el destino.
[Guardas de FST y del host](01_gamecube_disc.md) · [Guardas de compresión](07_fsys_compression_research.md)

### Ejemplo y pruebas sintéticas

Considérese un contenedor inventado con `N = 1`, tabla en `0x60` y puntero `0x80` en esa
tabla. El prefijo del descriptor ocupa `[0x80, 0xb0)`. Si su campo de datos vale `0x100` y
el contenedor empieza en el offset lógico `0x2000`, su primer byte corresponde a `0x2100`.
Para resolverlo dentro de un CISO interviene el mapa del disco, que se mantiene fuera de FSYS.

Se volvieron a ejecutar las 25 pruebas históricas con datos inventados. Incluyeron contenedor mínimo de
cabecera, cero miembros, uno, varios, nombre ausente o repetido, miembro vacío, cabecera o
descriptor truncado, firma incorrecta, conteo y tabla inválidos, nombre sin NUL, offset y tamaño
fuera de límite, tamaño de salida excesivo, firma o cabecera LZSS truncada, solapamiento, relleno, bytes
desconocidos y cruces de bloques CISO. R1 conserva los 25 casos, ajusta los fixtures afectados
por el nuevo límite y añade 10 casos dedicados al bloque final y a sus límites. Las 35 pruebas
R1 pasaron. Las pruebas LZSS solo evaluaron metadatos.

## Integración futura con IO-01

La capa PC abrirá una vista posicionada ISO o CISO. Sobre ella se delimitará cada contenedor por
su intervalo FST. El lector portable puede leer prefijos y tablas acotadas con
`xd_binary_reader_read_u32_be`, `xd_binary_reader_read_u16_be` y `xd_binary_reader_read_u8`.
La ordenación LE pertenece al encabezado del CISO, no a estos campos de FSYS. Usar u64 para
offsets de imagen, enteros de ancho fijo al decodificar y comprobaciones previas a cualquier
conversión a `size_t`. Una búsqueda de NUL opera sobre bytes con límites explícitos y sin
depender de la codificación del host.

El parser futuro entregará intervalos y estados, con errores distintos para truncamiento,
rango y semántica. El descompresor tratará sus entradas y salidas por separado. La API IO-01
se conserva. Esta fase no decide una descompresión en tiempo real para 3DS.
[Contrato de IO-01](../BUILDING.md#6-lector-binario-portable)

## Fuentes

Consultadas el 7 de diciembre de 2026. La correlación de campos y tamaños procede del corpus de XD.

- StarsMmd, Blender-Addon-Gamecube-Models, commit `dc71de837978a6a2fe8c5082f2840cfafb135235`,
  sección FSYS de `docs/fsys-tool.html`. Referencia descriptiva de cabecera, nombres, descriptores,
  contenedor y cabecera de compresión. Licencia GPL-3.0. El documento atribuye su código a GoD-Tool
  y la variante de compresión a la línea QuickBMS. Esas referencias tienen dependencia y las
  convenciones del constructor no acreditan universalidad. [Documento](https://github.com/StarsMmd/Blender-Addon-Gamecube-Models/blob/dc71de837978a6a2fe8c5082f2840cfafb135235/docs/fsys-tool.html) ·
  [Licencia](https://github.com/StarsMmd/Blender-Addon-Gamecube-Models/blob/dc71de837978a6a2fe8c5082f2840cfafb135235/LICENSE)
- Manurocker95, GameCube2Unity, publicación de foro del 11-08-2026, mensaje 505545, §§18.1–18.9.
  Describe punteros, tipos, nombre alternativo y el dialecto documentado de LZSS. No declara
  licencia ni revisión inmutable en la publicación. El autor acredita el complemento de StarsMmd.
  Su lector cubre un subconjunto de modelos y el autor reporta pruebas en Pokémon Colosseum PAL.
  Su mapeo `.dat` de los tipos `0x02` y `0x04` queda como referencia dependiente. [Publicación](https://whackahack.com/foro/threads/gc-ingenieria-inversa-de-los-modelos-3d-de-pokemon-colosseum-y-pokemon-xd-gamecube2unity-game-cube.69324/#post-505545)
- snatcherLeo, orre-engine-docs, `72e410fc0d9314bd7bc9ceb62e54d5c1a2f70f8f`,
  `systems/pokemon-data.md`, CC0-1.0. Contexto para identificadores de contenedor y posibles catálogos
  en Colosseum y XD. Cita información aportada por terceros, incluida la comunidad de StarsMmd. No
  valida campos binarios en los tres discos y la licencia no acredita su procedencia.
  [Notas](https://github.com/snatcherLeo/orre-engine-docs/blob/72e410fc0d9314bd7bc9ceb62e54d5c1a2f70f8f/systems/pokemon-data.md) · [Licencia](https://github.com/snatcherLeo/orre-engine-docs/blob/72e410fc0d9314bd7bc9ceb62e54d5c1a2f70f8f/LICENSE)
- Nisto, musyx-extract, `a0a4e0e807a0ad3c8d16e8c847bc71c1ad056cef`, `README.md`, sin licencia
  explícita identificada. Documenta pares de archivos MusyX y no establece el layout FSYS ni la
  familia de los miembros de este corpus. Se conserva solo como contexto de audio.
  [README](https://github.com/Nisto/musyx-extract/blob/a0a4e0e807a0ad3c8d16e8c847bc71c1ad056cef/README.md)

Las sondas son originales y externas al repositorio. Las fuentes se usaron como referencias
descriptivas y se contrastaron con observaciones, sin incorporar su código.
