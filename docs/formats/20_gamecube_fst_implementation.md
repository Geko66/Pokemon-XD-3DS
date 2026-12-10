# 20 — Lector GameCube y FST (IO-03.3)

La biblioteca de PC `xd_extractor_gamecube` abre una vista ISO o CISO de
IO-03.2. Las lecturas de esa vista usan la fuente posicionada de IO-03.1. El
lector interpreta los campos BE con IO-01 y no traduce offsets a posiciones
físicas. Valida metadatos estructurales y enumera entradas sin leer contenido de
archivos. [Arquitectura](16_extractor_architecture.md#interfaz-de-io-033)

## Perfil convencional e I-01

| Magnitud | Procedencia |
|---|---|
| Tamaño físico | `XdGcInfo.disc.source.size`, al abrir la fuente |
| Tamaño solicitado a CISO | `XdGcInfo.requested_ciso_size`, fijado a `0x57058000` para CISO y AUTO antes de leer la cabecera. ISO explícito pasa `XD_DISC_SIZE_UNSPECIFIED` |
| Tamaño nominal | `XdGcInfo.nominal_size`, política del perfil convencional completo |
| Tamaño lógico efectivo | `XdGcInfo.disc.logical_size`, devuelto por la vista. El perfil exige coincidencia con el nominal |
| Capacidad del mapa | `XdGcInfo.disc.map_capacity`, capacidad teórica CISO |
| Tamaño declarado por NKit | `XdGcInfo.disc.nkit.declared_size` cuando `fields_available` es verdadero. Se interpreta junto al estado del sufijo |

El tamaño nominal histórico es 1.459.978.240 bytes (`0x57058000`). Para
2.097.152 bytes por bloque, la división da 696 bloques completos y 360.448
bytes del último bloque, por lo que se requieren 697 posiciones lógicas.
El límite de ese último bloque redondeado es `0x57200000`, a 1.736.704
bytes del final nominal. IO-03.2 oculta esa cola de la vista. Esta geometría
pertenece al perfil de GameCube. [Imagen lógica](01_gamecube_disc.md) ·
[Contenedor](02_ciso_container.md) · [Comparación regional](03_regional_disc_comparison.md)

ISO plano exige selección explícita y tamaño exacto. AUTO solo reconoce CISO.
Para CISO, el perfil admite bloques de 2 MiB y exige evidencia almacenada en
la cabecera de arranque, BI2, el rango completo del apploader, la cabecera y
secciones positivas de DOL, la FST y la última posición lógica del disco.
El lector comprueba antes de aceptar el objeto que los límites sean coherentes
y que la firma sea GameCube. La cobertura se obtiene exclusivamente mediante
`xd_disc_coverage`. Si se omite la última posición, el perfil devuelve
`XD_GC_AMBIGUOUS_LAYOUT` para evitar equiparar esa disposición con una imagen
convencional completa. La última ranura almacenada y el rechazo de archivos
que invaden metadatos protegidos son políticas defensivas provisionales de
este perfil GameCube. IO-03.8 debe validarlas en las tres ediciones comerciales
tras autorización específica del director e investigar los rechazos antes de
relajar las restricciones. La comprobación no distingue todas las posibles fuentes
de un contenedor reconstruido y no acredita integridad ni autenticidad. Las
imágenes planas reducidas, otra geometría CISO y Wii quedan fuera de este
perfil. NKit solo acompaña el resultado de IO-03.2.

## Reconocimiento y rangos de arranque

`xd_gc_read_header` reconoce una cabecera almacenada de 0x440 bytes en una vista
prestada. Conserva los seis bytes de ID (juego y fabricante), número de disco,
revisión, ambas palabras de firma y los 0x3e0 bytes del título. La longitud del
título es la posición del primer cero, o toda la ventana cuando falta el
terminador. El contrato conserva también los bytes que siguen al primer cero.
Solo la firma GameCube habilita la interpretación del resto de la cabecera.
Wii se devuelve como no soportado y la coexistencia de ambas firmas se
diagnostica como ambigua.

Los identificadores exactos `GXXP01`, `GXXE01` y `GXXJ01` se registran como
Europa, Estados Unidos y Japón, respectivamente. La revisión 0 está
reconocida. Una revisión diferente conserva el ID y la región con estado
`XD_GC_UNSUPPORTED_REVISION`. Un ID ajeno conserva los bytes con región
desconocida. La región BI2 se informa por separado. Su coincidencia con el
ID es un dato diagnóstico. Una estructura válida se puede enumerar también
con ID o revisión desconocidos. La compatibilidad del juego requiere pruebas
independientes. Europa sigue como objetivo inicial, Estados Unidos como
referencia prioritaria del decomp compatible y Japón como referencia adicional.
[Cabeceras regionales](03_regional_disc_comparison.md) · [Procedencia](../../CLAUDE.md)

La validación completa comprueba pares offset/longitud con la resta respecto al
límite. La reserva FST debe cubrir la longitud real y solo esta última delimita
la lectura. El offset de BI2 sigue a la cabecera y se preserva el código de región
de BI2. Para delimitar el apploader se leen las longitudes del cuerpo y del
tráiler en su cabecera de 0x20 bytes. El DOL aporta una cabecera de 0x100 bytes
y 18 pares de offset relativo y longitud. Las ranuras con longitud cero son
inactivas. Las secciones positivas deben comenzar tras la cabecera y caber en
el disco. Se ignoran direcciones de carga, BSS y punto de entrada. El rango
`dol` devuelto es la extensión envolvente. La protección de solapes usa los
intervalos reales de cabecera y secciones, incluidos sus rangos individuales,
y permite huecos entre secciones. No se presupone orden ni contigüidad de las
estructuras. [Arranque y apploader, YAGCD §13](https://hitmen.c02.at/files/yagcd/yagcd/chap13.html) ·
[Campos DOL, YAGCD §14.2](https://hitmen.c02.at/files/yagcd/yagcd/chap14.html#sec14.2)

## FST y enumeración

- Antes de reservar, se comprueba que la tabla quepa en el disco y en el
  presupuesto, que la raíz tenga tipo directorio, nombre y padre cero, y que
  su contador sea positivo y quepa en `tamaño / 12`. Se coteja de nuevo la raíz
  al leer la tabla en ventanas de hasta 1 MiB. Una discrepancia se propaga
  como cambio de fuente y la apertura falla sin publicar el objeto.
- Cada entrada emplea tres palabras BE. Los tipos admitidos son archivo 0 y
  directorio 1. Se rechazan los demás como disposición no soportada. Una pila
  acotada valida la jerarquía en preorden. Un directorio debe declarar el
  padre activo y su fin debe quedar después de su índice y dentro del padre.
  Final igual al del padre y directorios vacíos son válidos.
- La raíz tiene índice y padre 0 y nombre ausente. El área de nombres ocupa
  el resto de la longitud real. Cada nombre referido debe empezar dentro de
  ella y alcanzar su terminador en el presupuesto. Se permiten nombres vacíos,
  referencias compartidas y referencias a sufijos. Bytes no ASCII, secuencias
  no UTF-8, separadores, punto, doble punto, nombres reservados y variantes de
  mayúsculas se conservan como datos. Nombres iguales bajo el mismo padre
  quedan marcados. La identidad es el índice FST. La futura ruta de salida se
  construirá por índices en la capa de extracción, con políticas de host
  separadas.
- Se valida el rango de cada archivo. Una longitud cero puede empezar
  exactamente en el final nominal y no necesita cobertura. Un rango positivo
  puede terminar exactamente en el final. El lector anota cobertura almacenada,
  virtual o mixta sin leer el archivo. Se rechaza una intersección positiva con
  un metadato protegido. Los alias exactos y los solapamientos de rangos
  positivos distintos se conservan con marcas separadas por entrada, incluso
  si una entrada reúne ambas condiciones. No hay fusión de entradas.
- Las consultas exponen el índice original, el padre, el fin exclusivo de los
  directorios, el nombre original y sus límites, y el offset y tamaño para
  archivos. Los conteos de archivos y directorios son independientes y el
  conteo de directorios incluye la raíz. [Especificación FST](01_gamecube_disc.md#fst)

## Vida útil, errores y presupuestos

Inicializar con `XD_GC_IMAGE_INIT` o `xd_gc_init`. `xd_gc_open` adquiere y
posee el disco. `xd_gc_close` libera la tabla, los metadatos y la fuente y
admite llamadas repetidas. La apertura solo completa el objeto tras validar
toda la estructura y revalidar la fuente. Ante un fallo, libera sus
asignaciones y deja cerrado un objeto que estaba cerrado. El objeto no se
copia ni se comparte mediante fork. Las llamadas requieren serialización por
instancia y pueden concurrir entre instancias independientes.

`xd_gc_info` y `xd_gc_entry` revalidan antes de escribir en el destino.
`xd_gc_check` transmite el requisito de estabilidad de su llamante. Se
conserva `UNVERIFIED` para diagnóstico y la lease como candidata. Una pérdida
detectada invalida la sesión subyacente y sus errores se propagan sin reabrirla.
Los nombres prestados duran hasta el cierre. Los metadatos ya copiados son
observaciones de la construcción y su posesión no acredita vigencia. El objeto
no ofrece una garantía continua de inmutabilidad. La publicación segura
corresponde a IO-03.7-B. [Perfiles de fuente](17_extractor_validation_and_security.md#perfiles-de-io-031-read-01)

| Estado | Ejemplos |
|---|---|
| `XD_GC_UNRECOGNIZED` | Falta la firma GameCube en una cabecera completa |
| `XD_GC_UNSUPPORTED` | Wii, tamaño plano incompatible, geometría CISO distinta, tipo FST ajeno al perfil |
| `XD_GC_MALFORMED` | Cabecera truncada, cota, raíz, nombre o jerarquía inválidos |
| `XD_GC_AMBIGUOUS_LAYOUT` | Firmas dobles, cola CISO sin respaldo o intersección con rango protegido |
| `XD_GC_MISSING_METADATA` | Rango estructural con cobertura virtual |
| `XD_GC_LIMIT_EXCEEDED`, `XD_GC_OUT_OF_MEMORY` | Superación de una cuota o fallo de asignación, respectivamente |
| `XD_GC_DISC_ERROR` | Conserva el código IO-03.2 y, si procede, el motivo IO-03.1 |
| `XD_GC_INVALID_ARGUMENT`, `XD_GC_BAD_STATE`, `XD_GC_OUT_OF_RANGE` | Llamada inválida, objeto en un estado incompatible o índice de enumeración fuera de rango |

El perfil aplica las cotas iniciales de la especificación de seguridad. Son
32 MiB de tabla, 262.144 entradas, 256 directorios por debajo de la raíz en
una rama y 1.024 bytes inspeccionados por nombre, incluido el cero final.
El llamante puede bajar estas cuotas con `XdFstLimits`. El tamaño permitido
se comprueba antes de asignar y no se aumenta por el contador del medio.
La tabla, el índice de entradas y el vector temporal de ordenación reservan
hasta 68 MiB según las cotas estáticas. IO-03.1 e IO-03.2 usan ventanas
acotadas. El recorrido FST no usa recursión dependiente de la entrada.
Un resumen de 697 consultas de cobertura CISO permite clasificar cada rango
por dos consultas al prefijo de ranuras omitidas en memoria. [Presupuestos](17_extractor_validation_and_security.md#escritura-recuperación-y-límites)

## Verificación sintética

| Requisito | Casos cubiertos |
|---|---|
| DISC-01 e I-01 | ISO dispersa nominal, CISO equivalente, geometría o longitud incompatible, cobertura virtual de metadatos, NKit contradictorio, firmas y rangos de arranque |
| T-REG-01 | Los tres IDs, otro fabricante, revisión desconocida, BI2 discrepante y desconocida |
| T-FST-01 | Raíz mínima, árboles, padres y terminaciones, profundidad, tipos, cotas y nombres en bytes |
| T-FST-02 | Archivo vacío al límite, rango positivo al límite, rangos fuera de disco, alias, intersecciones y clases de cobertura |
| T-READ-01 | Fallos de fuente, invalidación en apertura y tras ella, limpieza y lectura en varias ventanas |
| SEC-01 | Casos de nombres hostiles como datos. La planificación de rutas y la escritura quedan fuera de IO-03.3 |

El generador diferencial construye los árboles antes de serializarlos y emplea
una comparación por pares para marcas de duplicado y solapamiento. Comprueba
ambas vistas contra ese modelo mediante la semilla `0x33f57209`. Las mutaciones
explícitas tienen resultados esperados por construcción, incluida una revisión
no soportada que conserva validez estructural. Se comprueba el espacio
asignado a las ISO dispersas antes de leerlas. [Pruebas de PC](../BUILDING.md#9-cabecera-gamecube-y-fst-io-033)
