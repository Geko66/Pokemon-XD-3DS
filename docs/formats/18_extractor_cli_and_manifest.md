# 18 — CLI, manifiesto y reproducibilidad

Los nombres y la gramática son propuestas para IO-03. Las garantías de escritura, límites y
estados son los de [validación y seguridad](17_extractor_validation_and_security.md).

## Comandos propuestos (CLI-01)

| Invocación | Trabajo | Salida |
|---|---|---|
| `xdextract identify --input <archivo>` | Reconocer backend, identidad, región, revisión y grado de soporte con cabeceras acotadas | Resumen en stdout. Sin recorrer ni exportar recursos. |
| `xdextract inspect --input <archivo>` | Mostrar rangos, cabeceras e incidencias estructurales. Puede recorrer la FST y sus FSYS con lecturas acotadas. | Observaciones y metadatos en stdout. |
| `xdextract list --input <archivo>` | Enumerar FST y FSYS en orden canónico, con clasificación y cobertura | Inventario en stdout. |
| `xdextract validate --input <archivo>` | Validar todos los rangos requeridos por el alcance y las representaciones solicitados | Resultado e incidencias en stdout. Un sumidero de descarte permite comprobar LZSS y hashes sin escribir recursos. |
| `xdextract manifest --input <archivo>` | Generar manifiesto de inventario y validación. Verifica la identidad física de entrada por SHA-256. | JSON privado en stdout por defecto. El perfil `--audience public` emite una proyección independiente y autorizable. |
| `xdextract extract --input <archivo> --parent <directorio-local> --name <destino-nuevo>` | Planificar y publicar los recursos solicitados en un destino local nuevo | Conjunto de archivos y `manifest.json` dentro de la transacción. Resumen final en stdout. |
| `xdextract --help`, `xdextract <comando> --help`, `xdextract --version` | Ayuda global, ayuda por orden y versión de herramienta/esquema | Texto en stdout y código 0. |

Se proponen verbos distintos para que ninguna inspección active la extracción. `--input` nombra
un único archivo local regular. IO-03.7-A ofrece los comandos de lectura y la generación solicitada
de manifiestos y diagnósticos por stdout/stderr. La CLI de esa fase carece de acceso a un escritor
de payloads. IO-03.7-B habilita `extract` con los dos argumentos de destino explícitos.
`--scope fst|fsys|all` define qué se requiere. `fst` incluye archivos de la FST, incluidos
contenedores íntegros, y `fsys` incluye sus miembros por índice. `all` es la unión y el valor
por defecto de `list`, `validate`, `manifest` y `extract`. El manifiesto declara el alcance
efectivo, también cuando el hallazgo de incidencias impide cubrirlo.

`--representation stored|stored-and-decoded`, en `validate`, `manifest` y `extract`, define
qué resultados se requieren. `stored` es el valor por defecto y conserva bytes originales
incluso si la familia no se conoce, siempre que los rangos sean válidos. `stored-and-decoded`
también exige salida estricta para los miembros marcados como comprimidos en el alcance
elegido. La solicitud de una salida necesaria sin compresión soportada o descodificación
verificada falla. Los archivos FST planos y los contenedores completos tienen representación
almacenada. La disponibilidad de un derivado de uno de sus miembros no cambia su identidad.
La clasificación de mensajes se aplica a una vista válida disponible bajo el alcance y
presupuesto. Se puede omitir con un estado explícito cuando su estructura no se ha examinado.

`--format text|json` selecciona la presentación en los comandos de lectura cuando corresponde.
`manifest` emite JSON por contrato. stderr recibe diagnósticos humanos, progreso y datos nativos
del host. En `--format json`, stdout contiene un solo documento por invocación.
`--diagnostic` se reserva para `inspect` y `validate`. Permite explicar resultados parciales,
colas LZSS e hipótesis documentadas. No habilita escritura ni altera lo que cuenta como
validación estricta. Las opciones desconocidas, repetidas de forma contradictoria o incompatibles
se rechazan. La revisión de dialectos no se deriva de la extensión. Se mantiene una interfaz
estable tras la aprobación de su primera implementación. No hay acceso a red, descargas,
telemetría ni mecanismos para eludir protecciones de acceso.

## Códigos de salida (CLI-02)

| Código | Diagnóstico o condición determinante | `result.state` |
|---:|---|---|
| 0 | Operación completada en el alcance pedido. `UNKNOWN_RESOURCE` es informativo si se preservó el recurso íntegro en la representación requerida. En extracción se publicó el conjunto verificado. | `complete` |
| 1 | `INTERNAL_ERROR`. Invariante rota o fallo inesperado de la herramienta. | `failed` |
| 2 | Uso incorrecto, antes de abrir la entrada. | `failed` |
| 3 | `INVALID_INPUT`, `TRUNCATED`, `OVERFLOW` o `INVALID_LZSS` en parte requerida. | `failed` |
| 4 | `UNSUPPORTED_FORMAT`, `UNSUPPORTED_REVISION` o `UNSUPPORTED_COMPRESSION` cuando es un requisito de la operación. | `failed` |
| 5 | `READ_IO`, `SOURCE_CHANGED` o `SOURCE_UNSTABLE`. En el último caso se puede dar diagnóstico de solo lectura con campos sin verificar. | `failed`, o `partial` para el diagnóstico sin garantías de fuente |
| 6 | `UNSAFE_PATH`, `COLLISION`, `DEST_CHANGED` o `DEST_UNSUPPORTED`. | `failed` |
| 7 | `WRITE_IO` o `DURABILITY_UNCONFIRMED`. | `failed` o `visible_durability_unconfirmed`, respectivamente |
| 8 | `LIMIT_EXCEEDED` u `OUT_OF_MEMORY`. | `failed` |
| 9 | `CANCELLED` antes de publicar. | `cancelled` |
| 10 | Diagnóstico parcial sin un fallo determinante de los códigos específicos. | `partial` |
| 11 | `AMBIGUOUS_LAYOUT` en un layout requerido por la operación. | `partial` si sólo se informa una inspección/validación de diagnóstico, o `failed` si era necesario completarla |
| 12 | `COMPATIBILITY_PENDING`. La identidad se conoce y el soporte aún no se establece. | `compatibility_pending` |

`identify` devuelve 0 si identifica una edición dentro del perfil soportado. Esto confirma el
resultado de identificación, cuyo alcance se limita a las cabeceras consultadas. Con identidad
conocida y soporte aún por determinar, devuelve la identidad disponible, `edition.support=pending`,
el diagnóstico `COMPATIBILITY_PENDING` y exit 12. Si está establecido que la revisión queda fuera
del perfil, conserva la identidad que se pudo leer, declara `edition.support=unsupported` y devuelve
exit 4 con `UNSUPPORTED_REVISION`. Un layout ambiguo ajeno al alcance solicitado puede
conservarse como recurso opaco, con `UNKNOWN_RESOURCE` en lugar de un fallo de layout requerido.

La capa interna conserva los códigos de [ERR-01](17_extractor_validation_and_security.md#errores-y-resultado).
Se devuelve el primer fallo determinante en orden canónico de etapas y entidades, aunque se
registren otros. Una invariante rota se notifica con 1, incluso si impide construir la salida JSON.
La cancelación anterior a publicar y la durabilidad sin confirmar tras publicar mantienen sus
estados específicos. Un diagnóstico con datos parciales puede incluir observaciones en el JSON
sin convertir un error específico en 0 o 10. El manifiesto preparado para publicación indica
`complete` sólo para el contenido verificado. La persistencia posterior corresponde al resultado
de la CLI. [Pruebas de códigos y publicación](17_extractor_validation_and_security.md#casos-sintéticos)

## Identidades y nombres seguros

Dentro del manifiesto, el espacio de nombres es el de una sola entrada y edición. Una entidad
tiene índice FST, y un miembro añade índice dentro de su FSYS. Así se preservan duplicidades
de nombres, IDs FSYS repetidos y offsets compartidos. El SHA-256 físico distingue entradas
cuando está verificado. Si aún falta el hash, la identidad estructural solo es local al informe
y no se combina entre ejecuciones. La representación distingue original y salida descodificada.
Los ID de tablas de mensajes son metadatos del miembro, con su propio ámbito.

Se propone un árbol canónico, relativo al destino nuevo, con índices hexadecimales ASCII en
minúsculas de ocho dígitos, complementados con ceros. Los prefijos y extensiones son fijos.

| Recurso | Regla | Ejemplo con índices inventados |
|---|---|---|
| Archivo FST | `f/<fst8>.bin` | `f/00000007.bin` |
| Miembro almacenado | `m/<fst8>/<member8>.stored.bin` | `m/00000007/00000002.stored.bin` |
| Miembro LZSS descodificado | `m/<fst8>/<member8>.decoded.bin` | `m/00000007/00000002.decoded.bin` |
| Manifiesto privado | `manifest.json` | `manifest.json` |

Los directorios FST son entidades del manifiesto. La jerarquía original se reconstruye a
partir de sus padres y componentes en bytes. El árbol de disco no depende de la codificación
de esos componentes. En `all`, el contenedor almacenado y sus miembros por separado son
representaciones distintas y se contabilizan ambas en el presupuesto. Una proyección futura
a nombres legibles requerirá una política reversible y su propio cotejo de colisiones.

## Borrador de esquema privado v1 (MAN-01)

Esta sección guía el diseño. Las tablas de claves aún no constituyen un contrato serializable
definitivo. **Condición de entrada a IO-03.7-A:** aprobar y auditar un esquema exhaustivo para
los perfiles privado y público antes de escribir el serializador. Por cada estructura raíz o
anidada se fijarán claves obligatorias y opcionales, tipos y dominios exactos, orden total de
serialización, semántica de ausentes/desconocidos y política del consumidor ante claves no
reconocidas. Incluir representación reversible de nombres originales, escape exacto de
caracteres, UTF-8, finales de línea, separación de datos deterministas y metadatos de ejecución,
y versionado de cambios. Registrar vectores de manifiesto canónico y pruebas byte a byte entre
Windows y Linux para casos normales, ausencias, diagnósticos y proyección pública. T-MAN-01
deberá usar ese contrato aprobado, con salidas de referencia de fixtures inventados.

El borrador propone las siguientes claves raíz, en orden. Un cambio incompatible incrementa
`schema_version`. El consumidor rechaza versiones que no implemente.

| Campo raíz | Tipo y contenido |
|---|---|
| `schema_version` | Entero `1`. |
| `tool` | `name`, `version` y `revision` (cadena de versión, revisión de herramienta o `null`). |
| `profile` | `scope`, `representation`, `validation_level`, `limits_profile` y `effective_limits`, en ese orden. Incluye versión de reglas y límites aplicados. |
| `input` | `backend` (`iso`, `ciso` o `unknown`), `physical_bytes`, `logical_capacity_bytes`, `stored_logical_end`, `effective_disc_bytes`, `sha256_physical`, `coverage` y `nkit`. El hash físico exige identidad y estabilidad verificadas y una lectura completa del mismo objeto abierto. Si no se acredita la estabilidad, `sha256_physical` es `null`. |
| `edition` | `game_id_hex`, `game_id_ascii`, `disc_number`, `revision`, `region`, `bi2_region` y `support`. La revisión u8 y región son campos distintos. `support` distingue compatibilidad confirmada, pendiente y no soportada. |
| `fst` | Array de entradas FST por índice. Cada entidad contiene índice, padre, clase, nombre, `disc_offset`/`stored_size` si es archivo, cobertura, clasificación y diagnósticos referenciados. |
| `containers` | Array por índice FST. Cada contenedor contiene índice, base lógica, tamaño declarado, rango final, estado de layout, campos opacos, clasificación y miembros. |
| `artifacts` | Array de representaciones evaluadas por entidad. Incluye identificador (`fst_index`, `member_index` o `null` y `representation`), `safe_path` relativo o `null`, `byte_size`, `sha256` y estado. |
| `diagnostics` | Array de `code`, `severity`, `stage`, identidad de entidad, `offset_domain`, `offset` y `length`, con contexto tipado y sin texto libre dependiente del host. |
| `result` | `state`, totales requeridos, completados, omitidos, truncados y errores por código. Una representación requerida sin verificar impide un resultado completo. |

`nkit` es `null` si no está presente o un objeto con estado `opaque|observed|inconsistent`,
rango físico del sufijo, banderas, tamaño original y digests declarados, cada uno con algoritmo
y evidencia `declared_unverified`. La cobertura usa intervalos y estados
`present|virtual_zero|mixed|unknown`. El tamaño físico, la capacidad del mapa, el tamaño
efectivo y los hashes declarados permanecen diferenciados.

Cada `member` conserva como mínimo `member_index`, `descriptor_offset`, `id_word`, `member_id`,
`type_byte`, `type_index`, `flags`, nombre corto/alternativo, `container_offset`,
`disc_offset`, `stored_size`, `declared_output_size`, `coverage`, `compression`,
`classification`, `message_table` y referencias de diagnóstico. `compression` distingue
`stored`, `lzss`, `unknown`, `invalid`, sus evidencias y `consumed_bytes`/`trailing_bytes`
cuando se comprobó. `message_table` lleva marcador original, clave de idioma cuando esté
respaldada, variante, contador, rangos y estado `recognized|unclassified|invalid_candidate`.
El estado de controles desconocidos se expresa con diagnósticos y rangos opacos, sin texto
ni secuencias comerciales.

Los rangos se representan por `offset_domain`, `offset` y `length`, con longitud cero
para un intervalo vacío conocido. `coverage` contiene `state` y `ranges`, donde cada
tramo añade su propio `state` y se ordena por offset. `message_table` conserva la relación
`entries` como lista de objetos `entry_index`, `id`, `offset`, `length` en orden de
índice. Dos entradas pueden compartir el mismo rango y quedan identificadas por separado.
Los objetos de metadatos opacos guardan `field`, `range` y `value_hex` o `null`.

Los nombres se registran como `state` (`present|empty|missing|invalid`) y `bytes_hex`
(secuencia en hexadecimal minúsculo sin prefijo o `null`). El nombre FST de varios niveles
se almacena como cadena de entidades padre, ampliable a componentes cuando se genere un
informe, nunca como ruta operativa. `classification` contiene `family`, `confidence`
(`verified|probable|inferred|unknown`) y una lista de evidencias tipadas. `verified` se
refiere a la prueba indicada (firma o layout) y no acredita semántica. Los metadatos opacos
se registran mediante rangos o campos numéricos identificados. Los bytes del recurso quedan
en el archivo local de extracción.

`artifact.status` usa `verified`, `written`, `skipped`, `failed` o `not_requested`.
`verified` significa comprobado por un comando de lectura y `written` se usa para contenido
confirmado en la transacción de extracción. El hash se calcula por representación sobre
sus bytes exactos. Ausencias o valores no comprobados se representan con `null` y el estado
correspondiente. Cero, cadena vacía y lista vacía se reservan para casos conocidos. Los enteros
de hasta 32 bits pueden ser números JSON. Todo tamaño, conteo acumulado u offset de 64 bits
se codifica como cadena decimal sin signo ni ceros iniciales, salvo `"0"`. Las firmas binarias,
hashes y metadatos de bits usan hex minúsculo de longitud definida. Un hash SHA-256 verificado
tiene exactamente 64 caracteres hex. Usar `disc_logical`, `source_physical`, `container_relative`,
`member_relative` o `decoded_relative` como dominios. Los dominios no se suman sin pasar por
la traducción descrita en el [documento 16](16_extractor_architecture.md).

## Determinismo y privacidad

**MAN-02 — Núcleo reproducible.** UTF-8 sin BOM, LF final, JSON compacto sin indentación y
sin claves duplicadas. Serializar las claves de cada estructura en el orden de su contrato,
con claves de mapas de códigos o límites en orden ordinal ASCII. Escapar comillas, barra
inversa y controles de forma estable. El separador de rutas generadas es `/` en todos los hosts.
Las estructuras anidadas usan el orden en que se describen sus campos. El resto de mapas
auxiliares usa orden ordinal ASCII. Las cadenas de metadatos conservan su forma original.
Ordenar FST por índice, contenedores por índice FST, miembros por índice de tabla y
representaciones por `stored` antes de `decoded` dentro de su entidad. Ordenar diagnósticos
por etapa, entidad, dominio, offset y código, con un orden de etapa fijado por el flujo de
arquitectura. Empates idénticos se consolidan con recuento. Los tiempos, rutas absolutas,
directorio de trabajo, errores nativos, identidad de host, espacio libre y tiempos de proceso
quedan en un registro local independiente. En la misma versión y configuración de validación,
iguales bytes de entrada y resultados en el mismo alcance producen iguales bytes de manifiesto.
Comparar niveles equivalentes: los resultados de extracción y validación tienen estados de
artefacto distintos.

**MAN-03 — Proyección pública.** El manifiesto privado puede contener el hash físico de la
imagen, nombres originales, offsets, hashes de recursos y digests NKit declarados. Ningún
manifiesto incluye payloads, textos ni binarios comerciales. La proyección pública tiene
esquema separado y lista de campos permitidos: versión de herramienta, familias de formato,
tamaños y resultados de fixtures propios, alcance de las pruebas, recuentos generales
autorizados y categorías abstractas de error. Se excluyen identificadores de imágenes
privadas, rutas de origen o destino, nombres originales del corpus, huellas físicas o de
recursos, digests declarados por NKit, trazas, datos personales y credenciales. La autorización
de publicar es externa a esta CLI, que solo devuelve la proyección a stdout.
[Política de recursos del proyecto](../ASSETS_POLICY.md)
