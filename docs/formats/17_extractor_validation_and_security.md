# 17 — Validación, seguridad y pruebas del extractor

Estas políticas se proponen para IO-03. Las cotas delimitan lo que la herramienta puede aceptar
y diagnosticar. El [documento 16](16_extractor_architecture.md) describe los layouts y sus
observaciones de corpus. Este documento define las garantías de producción, no la tolerancia de
los formatos originales.

## Estabilidad de la fuente (READ-01)

Abrir una vez un archivo regular local en solo lectura y conservar su descriptor hasta la última
verificación, incluida la previa a publicar. En la apertura se toma identidad, tipo, tamaño físico y
metadatos de modificación del **objeto abierto**. En paralelo, comprobar que la ruta inicial designa
ese mismo objeto. Sustituir la ruta puede dejar el descriptor anterior válido. Escribir o truncar
el objeto abierto puede cambiar sus bytes con la misma identidad. Cada condición se verifica
por separado. Todas las lecturas, incluidas las de SHA-256, se hacen sobre el descriptor inicial.

| Plataforma | Apertura e identidad | Garantía y límites |
|---|---|---|
| Windows | `CreateFileW` con `OPEN_EXISTING`, acceso `GENERIC_READ` y sólo `FILE_SHARE_READ`. Comprobar archivo regular y volumen local. Obtener volumen e ID con `FileIdInfo`, fin de archivo con `FileStandardInfo` y `LastWriteTime` y `ChangeTime` con `FileBasicInfo`. Retener el handle y usar offsets explícitos de 64 bits. | En el filesystem local verificado, la exclusión de `FILE_SHARE_WRITE` y `FILE_SHARE_DELETE` impide aperturas incompatibles para escritura o para borrar/renombrar el archivo. Una incompatibilidad existente o capacidades de compartición/identidad insuficientes impiden obtener una apertura estable. La garantía depende del filesystem y de las aperturas que éste controla. Un cambio de un componente de la ruta todavía requiere comprobar la identidad de la ruta. |
| Linux | Abrir de solo lectura y con cierre al ejecutar otro proceso. Comprobar archivo regular con `fstat` y guardar `st_dev`, `st_ino`, `st_size`, `st_mtim` y `st_ctim`. Retener el descriptor y leer con `pread`. Revalidar la ruta con operaciones de metadatos ancladas y sin seguir su sustitución por enlace. | Un descriptor sigue referenciando el objeto al sustituirse su nombre. `flock` puede coordinar escritores cooperativos y no impide escrituras de procesos ajenos al acuerdo. Tamaño y metadatos permiten detectar cambios observables. Para dar por completo un resultado se exige una fuente inmutable durante la operación, por ejemplo una instantánea local consistente de solo lectura sin vías alternativas de modificación. |

En Windows se puede usar el perfil con exclusión obligatoria sólo si el sistema local ofrece y
verifica las garantías descritas. En cualquiera de los hosts se admite una instantánea privada
estable tomada mediante un mecanismo consistente o copiada de una fuente que ya era estable al
capturarla. Una copia hecha mientras la entrada puede cambiar no establece esa garantía. No basta
un volumen visto en sólo lectura si otra ruta o un handle preexistente puede modificar el mismo
objeto. En un filesystem sin garantías verificadas se necesita una fuente estable admitida por
el contrato. En caso contrario, emitir `SOURCE_UNSTABLE` (exit 5), con diagnóstico parcial como
máximo, sin hash verificado, resultado completo ni publicación.

1. Comprobar metadatos del descriptor e identidad de la ruta al abrir y antes de la primera
   lectura. Usar permisos, compartición y origen de la instantánea para decidir si la fuente
   cumple la precondición de estabilidad.
2. Entre ventanas de E/S, tras una lectura corta o interrupción, comprobar tamaño y metadatos
   sobre el mismo descriptor antes de aceptar más datos. Revalidar la ruta en los límites de
   etapa. Si el tamaño disminuye o aumenta, conservar el límite inicial y abortar. Si hay EOF
   prematuro con metadatos estables, diagnosticar `TRUNCATED`. Con cambio detectado, prevalece
   `SOURCE_CHANGED`.
3. Repetir ambas comprobaciones al terminar la última lectura, también la de hash, y antes de
   confirmar el resultado o renombrar el temporal. Si la ruta desaparece o apunta a otro
   objeto, o cambia tamaño o metadata de modificación del descriptor, diagnosticar
   `SOURCE_CHANGED` (exit 5). Invalidar toda salida derivada de la sesión, limpiar temporales
   propios según SEC-03 y no marcar el resultado como completo. Un error de consulta
   irresoluble impide afirmar estabilidad.

Compartición obligatoria, bloqueo cooperativo y detección posterior tienen alcances distintos.
La igualdad de tamaño, timestamps o hashes leídos al inicio y al final puede omitir escrituras
transitorias o coincidir con una lectura mezclada. Esos cotejos no sustituyen la precondición de
estabilidad ni protegen frente a administradores o agentes con acceso fuera del modelo del host.
La verificación de ruta detecta sustituciones observables y no puede probar que nunca se
produjo un cambio transitorio entre controles.
[Windows CreateFileW](https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-createfilew) ·
[Windows información por handle](https://learn.microsoft.com/en-us/windows/win32/api/winbase/nf-winbase-getfileinformationbyhandleex) ·
[Linux fstat](https://man7.org/linux/man-pages/man2/stat.2.html) ·
[Linux pread](https://man7.org/linux/man-pages/man2/pread.2.html) ·
[Linux flock](https://man7.org/linux/man-pages/man2/flock.2.html)

## Perfiles de IO-03.1 (READ-01)

- **Diagnóstico.** Se conserva la identidad y se buscan cambios observables. El
  resultado permanece `XD_SOURCE_UNVERIFIED`. Las escrituras del mismo tamaño
  pueden quedar sin detectar si preservan determinadas marcas de tiempo o se
  producen dentro de su granularidad. Depende del sistema de archivos y de
  cuándo se toman las muestras. Un archivo corriente, `flock`, una copia ordinaria
  y la igualdad de muestras son insuficientes para declarar inmutabilidad o
  acreditar una extracción completa. Las pruebas conservan la modificación forzada
  de marcas y observan también escrituras del mismo tamaño sin forzarlas y con
  restauración de las marcas de acceso y escritura. Estos últimos casos admiten
  detección o ausencia de detección y siempre mantienen el requisito de garantía.
- **Windows.** El perfil estable usa `FILE_SHARE_READ`, `ReadFile` con `OVERLAPPED`
  y un handle persistente. Comprueba volumen local fijo NTFS, GUID de volumen e
  identidad `FileIdInfo`. Rechaza puntos de reanálisis en el archivo final. Comprueba
  el objeto y vuelve a resolver la ruta para consultar metadatos. La garantía depende
  de la compartición comprobada en el volumen local y de los accesos cubiertos por el
  sistema de archivos. Una apertura incompatible o un mapeo compartido escribible
  impiden obtener el perfil.
- **Linux.** Se abre y revalida la ruta con `openat2` desde la raíz retenida y sin
  seguir enlaces. Se retiene un descriptor de datos del mismo archivo inicialmente
  identificado. Se requiere `off_t` de 64 bits, `/proc/self/fd` y soporte de `openat2`.
  La lease candidata se limita a archivos propios en la familia ext y exige
  `F_SETLEASE(F_RDLCK)`. DrvFs y 9p, incluido `/mnt/c`, se excluyen del candidato y
  del perfil estable. Una apertura de escritura incompatible, incluso por un mapeo
  compartido escribible, impide adquirir la lease.

El monitor Linux bloquea `SIGIO` en su propio hilo, dirige la notificación a ese hilo
y observa el descriptor de `signalfd`. `F_GETLEASE` comprueba también ruptura
pendiente o pérdida aunque la señal no se atienda. El monitor marca el estado terminal
y libera la lease al detectar la ruptura. El lector comprueba antes y después de las
transferencias y al concluir la ventana. Una lectura en vuelo puede acabar. Una
pérdida detectada invalida la sesión con `SOURCE_UNSTABLE` y descarta la ventana
exacta. La identidad de la ruta se comprueba por separado y su sustitución observada
invalida con `SOURCE_CHANGED`. Los fallos de estabilidad cierran los recursos nativos.
La sesión sigue invalidada hasta que el llamante la cierre explícitamente.

`xd_source_info` revalida también antes de devolver información sobre el perfil.
`xd_source_check(..., false)` comprueba la lease candidata. La variante con `true`
exige una garantía estable y devuelve `SOURCE_UNSTABLE` para un perfil insuficiente,
sin invalidarlo por esa sola petición. En cambio, una pérdida observada invalida
la sesión y conserva su causa. El plazo de expulsión es del kernel y puede variar.
Una revocación forzada permite la escritura aunque se conserve el descriptor
original, por lo que la pérdida de la lease invalida el resultado. La comprobación
final y una publicación posterior carecen de atomicidad. IO-03.7-B debe resolver
esa ventana o exigir inmutabilidad acreditada.
Los perfiles de fuentes inmutables, `memfd` sellado y fs-verity quedan diferidos
hasta su validación específica. [Leases de Linux](https://man7.org/linux/man-pages/man2/F_GETLEASE.2const.html) ·
[Resolución de rutas en Linux](https://man7.org/linux/man-pages/man2/openat2.2.html) ·
[Compartición de Windows](https://learn.microsoft.com/en-us/windows/win32/api/fileapi/nf-fileapi-createfilew)

## Nombres y destinos

**SEC-01 — Separar nombres y rutas.** Los nombres FST/FSYS son bytes, no instrucciones de ruta.
Conservarlos en el manifiesto con una codificación reversible. Generar los nombres en disco
exclusivamente a partir de índices FST, índices de miembro y una representación tipada. El
[esquema de nombres](18_extractor_cli_and_manifest.md#identidades-y-nombres-seguros) da un
espacio fijo ASCII en minúsculas. Así, dos miembros con el mismo nombre o ID se preservan por
índice sin depender de un algoritmo de transliteración. Un componente de origen sospechoso
se marca en los metadatos. Puede conservarse bajo el nombre generado sin usar el texto como ruta.

En la frontera de escritura se comprueban todos los componentes generados y el nombre final
aportado por la persona usuaria. Un componente inválido produce `UNSAFE_PATH`. Se rechazan
vacíos, punto y punto doble, NUL y controles, `/` y `\` en un componente, prefijos de unidad y
de dispositivo, rutas absolutas incrustadas, UNC, ADS (dos puntos), metacaracteres y espacios o
puntos finales. También se rechazan los nombres de dispositivo Win32, con o sin extensión,
incluidos `CON`, `PRN`, `AUX`, `NUL` y las familias reservadas `COM` y `LPT`. Se verifican
los límites reales del host antes de crear. El nombre final propuesto no puede contener
mayúsculas ni Unicode y se restringe a 1–64 caracteres ASCII `[a-z0-9][a-z0-9_-]*`, más
la exclusión de reservados. Un padre local absoluto elegido explícitamente puede servir de
ancla, previa apertura y verificación por el host. Esa autorización no se transmite a nombres
de la imagen.

La comparación preventiva aplica las equivalencias del host (mayúsculas, normalización, alias
de volumen) en el espacio de destinos. Con nombres derivados de índices y plantilla ASCII no
se normaliza Unicode del recurso ni se cambia la identidad por un nombre host. Duplicados de
ruta generada, colisiones archivo/directorio, alias o nombres preexistentes producen `COLLISION`.
La autoridad final de no reemplazo es la operación del sistema de archivos. Comparar prefijos
de cadenas, normalizar texto o consultar antes de abrir aporta diagnóstico y no garantiza
confinamiento.
[Nombres Win32](https://learn.microsoft.com/en-us/windows/win32/fileio/naming-a-file) ·
[Flujos NTFS](https://learn.microsoft.com/en-us/windows/win32/fileio/file-streams)

**SEC-02 — Anclar las operaciones.** Abrir y retener handles a la cadena del padre autorizado,
desde una raíz local verificada. Resolver un componente por operación, comprobar el tipo y la
identidad del objeto abierto y prohibir enlaces, puntos de montaje inesperados y puntos de
reanálisis en todas las partes. El padre debe ser un directorio de confianza sin capacidad de
sustitución por terceros fuera del control de la sesión. Verificar permisos y ACL efectivos de
la cadena, incluidos los derechos para renombrar o borrar componentes desde sus padres.
No usar recursos remotos ni volver a abrir rutas absolutas construidas a partir del manifiesto.
Trabajar con un directorio temporal privado nuevo y al mismo nivel que el destino final.
No escribir mediante handles a objetos preexistentes del usuario, aunque sean archivos
regulares. El proceso no pretende aislar a un administrador o a un actor con los mismos
privilegios sobre el destino privado. Si ese aislamiento es necesario, debe aportarlo el host.

| Plataforma | Estrategia inicial propuesta y condición de aceptación |
|---|---|
| Linux | Verificar tipo, propietario, permisos y volumen con el descriptor abierto. Usar resolución relativa a fd con `openat2` y restricciones `RESOLVE_BENEATH`, `RESOLVE_NO_SYMLINKS` y, dentro del volumen autorizado, `RESOLVE_NO_XDEV`. Usar creación exclusiva para archivos de la sesión y publicar con `renameat2` `RENAME_NOREPLACE` dentro del mismo volumen. Probar soporte real del sistema de archivos. Una variante por componentes con `openat` y `O_NOFOLLOW` requiere demostrar garantías equivalentes antes de habilitarla. |
| Windows | Usar APIs Unicode y handles verificados de volumen y directorio. Proponer aperturas relativas de un solo componente con `NtCreateFile` y `RootDirectory`. Abrir sin seguir reparse points, inspeccionar `FILE_ATTRIBUTE_REPARSE_POINT`, tipo e identidad sobre el handle y rechazar enlaces, junctions y alias de volumen, incluidas rutas UNC. Mantener la cadena protegida contra sustitución, comprobar ACL y pedir exclusión de borrado/renombrado mediante el modo compartido donde corresponda. Crear archivos de forma exclusiva y publicar el directorio por handle relativo al padre, sin reemplazo, por ejemplo con `FileRenameInfo`. Validar en el SDK y sistema de archivos elegidos que la combinación mantiene las garantías de confinamiento y no reemplazo antes de habilitarla. |

La propuesta inicial se prueba en sistemas de archivos locales con estas garantías confirmadas,
por ejemplo un volumen NTFS para Windows y ext4 para Linux. Cuando no estén disponibles las
primitivas, el anclaje, los permisos o la verificación de identidad, fallar explícitamente
con `DEST_UNSUPPORTED`, `UNSAFE_PATH` o `DEST_CHANGED` según la causa. Evitar cualquier
degradación a una reapertura por nombre o a un renombrado que reemplace.
Las carpetas sincronizadas, incluidas las de OneDrive cuando usen puntos de reanálisis o carezcan
del confinamiento exigido, pueden ser rechazadas. Elegir un destino local no sincronizado que
cumpla estas condiciones conserva además la privacidad de los recursos.
[Linux openat2](https://www.man7.org/linux/man-pages/man2/openat2.2.html) ·
[Linux renameat2](https://man7.org/linux/man-pages/man2/renameat2.2.html) ·
[Windows NtCreateFile](https://learn.microsoft.com/en-us/windows/win32/api/winternl/nf-winternl-ntcreatefile) ·
[Windows FILE_RENAME_INFO](https://learn.microsoft.com/en-us/windows/win32/api/winbase/ns-winbase-file_rename_info)

## Escritura, recuperación y límites

**SEC-03 — Transacción sin reemplazo.** Construir un plan con todos sus nombres, identidades,
representaciones requeridas y presupuestos antes de escribir. Exigir destino final ausente,
incluidos directorio, archivo o enlace con ese nombre. Un destino aparecido tras planificar
se detecta en la publicación sin reemplazo. Crear un temporal de nombre exclusivo por
ejecución y conservar su identidad y un registro local de propiedad. Usar archivos nuevos
exclusivos y escritura exacta en tramos. Gestionar avances cortos antes de verificar longitud
y hash. Detectar falta de espacio, error de sincronización, pérdida de permisos, cancelación,
colisión y cambio de destino. Verificar y cerrar el contenido y el manifiesto antes del
renombrado final, en el mismo volumen. Hacer las sincronizaciones permitidas y requeridas
por el backend (archivos, directorio y padre en Linux, y flush de archivos en Windows).
La visibilidad íntegra y la durabilidad ante pérdida eléctrica se verifican por separado y
no se promete una garantía que el sistema de archivos no ofrezca.

Antes de publicar, toda representación requerida debe verificarse y el manifiesto debe indicar
el alcance exacto. Los errores sin resolver o recursos faltantes impiden publicar el conjunto.
Una señal de cancelación antes del renombrado aborta. Después de un renombrado confirmado,
el resultado ya es visible y no se borra al recibir cancelación. Si falla la confirmación de
durabilidad posterior, conservar lo publicado, emitir un resultado explícito de publicación
visible con durabilidad sin confirmar y devolver fallo de escritura. Nunca reintentar
publicando sobre un destino existente. Los informes de diagnóstico se emiten fuera del árbol
final, por los canales de la CLI.

Al abortar, limpiar solo temporales cuya identidad y propiedad estén registradas por esa
ejecución, con operaciones ancladas y sin seguir enlaces. Tras un cierre abrupto, la
recuperación puede identificar un temporal conocido y validar de nuevo su padre y su
propiedad. Si falta esa prueba o la limpieza falla, conservar y diagnosticar el temporal.
El reinicio seguro crea una sesión nueva. En esta versión no hay continuación automática,
sobrescritura, borrado del destino existente ni fusión con un árbol ajeno.

**SEC-04 — Presupuestos independientes.** Propuesta para el primer perfil de PC. Son cotas
operativas de la herramienta y deben revisarse con fixtures y medición, sin elevarlas a hechos
del formato. El manifiesto registra el perfil efectivo. No existe un modo ilimitado. El extractor
comprueba cada suma acumulada y comprueba el coste antes de leer, reservar, descodificar o
escribir.

| Recurso | Cota inicial propuesta |
|---|---:|
| Ventana de E/S exacta | 1 MiB por llamada |
| Memoria total de buffers y estructuras dinámicas del extractor | 256 MiB por ejecución, incluidas ventanas temporales |
| FST | 32 MiB, 262.144 entradas y 256 niveles |
| Nombre de origen | hasta 1.024 bytes inspeccionados por referencia, con terminador dentro del rango |
| FSYS | 65.536 punteros por contenedor, lectura por vistas aunque el contenedor supere la memoria disponible |
| Tablas de mensajes | 16 MiB de vista reconocible, con contador acotado por el índice y el presupuesto |
| Salida de una representación derivada | 512 MiB por miembro, limitada además por el presupuesto total |
| Trabajo y volumen | 64 GiB de E/S acumulada de datos, 16 GiB de escritura de datos y 262.144 entradas entre archivos, directorios y artefactos planificados |
| Diagnósticos | primeros 10.000 en orden determinista, más totales por categoría. Un error omitido conserva su efecto en el resultado. |

Conservar estados de progreso, acotar bucles y revisar cancelación entre ventanas y tokens.
Cada token LZSS consume bytes y emite bytes con tamaño acotado. La prueba de razón de expansión
sirve como observación. Los límites de tamaño y trabajo operan aunque el ratio observado sea
pequeño. Al exceder un presupuesto usar `LIMIT_EXCEEDED`. Distinguir agotamiento real de la
memoria del incumplimiento de una cuota declarada. Los límites de las sondas históricas
pertenecen a sus ensayos y no definen el perfil de producción.

## Errores y resultado

**ERR-01 — Diagnósticos estables.** Cada incidencia lleva código, gravedad, etapa, identidad
estructural, dominio de offset y rango cuando existan. El texto y el error nativo se usan
para diagnóstico. Las decisiones de la CLI dependen del código y del estado tipado.

| Categoría | Códigos propuestos y respuesta |
|---|---|
| Entrada y reconocimiento | `INVALID_INPUT` para cabecera o estructura incompatible con el perfil identificado. `UNSUPPORTED_FORMAT` y `UNSUPPORTED_REVISION` para formato o revisión fuera del alcance. `COMPATIBILITY_PENDING` cuando la identidad se conoce y el soporte aún no se establece. |
| Rango y E/S | `TRUNCATED`, `OVERFLOW`, `READ_IO`, `SOURCE_CHANGED` y `SOURCE_UNSTABLE`. Detener la rama que perdió límites fiables. Si falla una cabecera que delimita toda la entrada, detener la operación dependiente. |
| Recurso sin identificar | `UNKNOWN_RESOURCE`, informativo si el recurso conserva rango verificable y se entrega en su representación almacenada. `AMBIGUOUS_LAYOUT` cuando el layout no se puede resolver y la operación lo requiere. Si la operación sólo pide bytes con rango verificado, se conserva su carácter opaco. |
| Compresión | `UNSUPPORTED_COMPRESSION` y `INVALID_LZSS` con detalle de firma, tamaño, token, consumo o salida. En representación almacenada se puede conservar un flujo no soportado claramente rotulado. Una salida derivada requerida que no pueda producirse impide la publicación. |
| Seguridad y presupuesto | `UNSAFE_PATH`, `COLLISION`, `DEST_CHANGED`, `DEST_UNSUPPORTED`, `LIMIT_EXCEEDED`, `OUT_OF_MEMORY`. Fallo explícito, sin relajar la política automáticamente. |
| Escritura y cancelación | `WRITE_IO` con detalle de espacio, permisos, sincronización o limpieza. `CANCELLED` antes de publicar, o `DURABILITY_UNCONFIRMED` si el conjunto quedó visible y falta confirmar persistencia. |
| Fallo interno | `INTERNAL_ERROR` para una invariante rota o un fallo no clasificable. Detener la operación y preservar sus diagnósticos. |

Los modos de diagnóstico pueden avanzar por ramas independientes cuyo límite permanezca
verificado. Un contenedor FSYS con un defecto estructural se rechaza completo y no se recorren sus
demás miembros ([FSYS-04](16_extractor_architecture.md#contenedores-fsys)). El lector de IO-03.4
entrega un código por apertura. La causa precisa, el miembro y el offset que pide ERR-01 deben
quedar definidos en IO-03.7-A, antes de la CLI. Los resultados parciales mantienen sus
incidencias y el alcance evaluado. Un desconocido conservado íntegro no es un dato faltante.
Omitir un recurso requerido o dejar un error de alcance sin resolver impide marcar el trabajo
como completo.
[Códigos de salida y estados](18_extractor_cli_and_manifest.md#códigos-de-salida-cli-02)

## Casos sintéticos

En IO-03.2 la revalidación de IO-03.1 cubre la interpretación de la cabecera y el
mapa, y los límites de cada lectura. Una ventana CISO compuesta solo por huecos
hace la comprobación inicial y la final aunque genere sus datos sin leer el
cuerpo físico. Las consultas y las lecturas no elevan el perfil de garantía ni
recuperan una fuente invalidada. El sufijo comienza tras los bloques presentes
completos y solo sirve como metadato de contenedor. La ventana entre comprobación
final y publicación sigue pendiente de IO-03.7-B.

Se planifican fixtures inventados, pequeños y versionables, con valores esperados calculados
independientemente. Los rangos amplios y los errores de host usan dobles de prueba o
archivos temporales sintéticos. Los ejemplos constituyen especificación de pruebas.

| ID de prueba | Preparación | Resultado esperado |
|---|---|---|
| T-ARC-01 | Compilar bibliotecas de PC y un consumidor mínimo de IO-01. Inyectar fallo tras cada adquisición de handle/buffer. | Ninguna dependencia 3DS ni Python en ejecución. Sin fuga y sin vistas vivas tras cerrar el dueño. |
| T-ARC-02 | Dos resultados ficticios, original y derivado, en un consumidor de metadatos para IO-04. | Identidades y hashes separados. El adaptador de PC no es dependencia de los perfiles de consola. |
| T-READ-01 | Ventanas alineadas y desalineadas con bytes inventados `01 02 03 04`, lectura BE/LE y copia. Probar fin y fin+1 con longitud cero, interrupciones, lecturas cortas y EOF. Añadir los casos de estabilidad detallados abajo. | Lecturas correctas en ambos órdenes. Éxito sin acceso para cero al fin, rechazo de fin+1. Reintento controlado y destino intacto si no se completa. Un fallo de estabilidad invalida el resultado y su publicación. |
| T-READ-02 | Fuente virtual con offsets cerca de `2^32`, `2^63` y `UINT64_MAX`. Intentar suma que desborda, conversión al tipo de host estrecho y producto de conteos inválido. Comparar ISO plano de bytes inventados con su vista lógica. | Offset representable conserva valor. Desbordamiento o estrechamiento produce `OVERFLOW`. ISO entrega bytes idénticos en el mismo rango y rechaza el exceso. |
| T-CISO-01 | Bloque pequeño inventado, mapa presente/omitido/presente y datos distintos por bloque. Solicitar tramos que crucen las dos fronteras y terminar exactamente en el límite. Probar marca fuera de 0/1, bloque cero, encabezado corto y último bloque físicamente incompleto. | Datos presentes correctos, ceros identificados como virtuales, ninguna lectura de omitidos. Rechazo explícito de la estructura inválida. El sufijo no aparece en la vista. |
| T-NKIT-01 | Anexar sufijo opaco, sufijo NKit inventado acotado y variante con longitud/mapa inconsistente. Usar un hash de metadatos inventado. | Vista lógica base idéntica en los tres casos. Campos y hash declarados separados, diagnóstico de discrepancia y ausencia de afirmación de reconstrucción. |
| T-FST-01 | Disco lógico sintético GameCube con raíz, directorio vacío y archivo, nombres en bytes y reserva FST distinta al tamaño. Variar firma, revisión, conteo, padre y final de ramas, NUL del nombre y cobertura de metadatos. | Árbol en preorden por índice. El rango real delimita nombres. Hijos que escapan del subárbol, ciclos implícitos y referencias inválidas se rechazan antes de exportar. |
| T-FST-02 | Dos archivos positivos parcialmente solapados, dos alias exactos con nombres variables, archivo vacío al final, positivo fuera de límites y archivo que toca bloque virtual. | Identidades y diagnósticos separados. Vacío no lee bytes. Positivo inválido o sin cobertura suficiente impide una extracción completa. |
| T-FSYS-01 | FSYS inventado con cero miembros y otro con tabla y nombres conocidos, descriptores no equidistantes y offsets válidos sin alineación observada. Alterar firma, puntero, descriptor corto, NUL, tamaño declarado y prefijo del bloque final. | Lectura guiada por punteros sin imponer alineación. Rangos incorrectos rechazan el contenedor completo. Prefijo final opaco se diagnostica como variante. |
| T-FSYS-02 | En un contenedor inventado con `S = 0x160` y datos desde `0x100`, ubicar un miembro en `0x130` con tamaño `0x10` y otro vacío en `0x140`. Probar también un byte positivo desde `0x140` y un intervalo que cruce desde `0x13f`. | Límite exclusivo `0x140`. Recuento de finales positivos 1 y recuento de vacíos en el límite 1. El vacío no intenta leer su firma. Los dos positivos invasores se rechazan. |
| T-FSYS-03 | Nombre corto repetido, alternativo ausente/vacío, palabra opaca, dos descriptores que comparten bytes positivos, miembro plano con prefijo parecido a firma y discrepancia de indicador/tamaños en un miembro comprimido. | Metadatos íntegros por índice en los contenedores válidos, con los alias exactos marcados y separación de datos planos y compresión desconocida. Un solape parcial o un LZSS inválido rechazan el contenedor completo (FSYS-04). |
| T-LZ-01 | Tokens inventados para literales, flags LSB primero, copia solapada, avance de origen y cursor por 4.095→0 y longitud exacta. Para las celdas 4.078–4.095, referenciarlas antes de cualquier sobrescritura, con pruebas separadas por celda y una referencia que cruce al índice 0. Añadir un literal no nulo al cursor y repetir la referencia. | Las 18 celdas iniciales entregan cero en el perfil autorizado. Tras escribir, se lee el valor actualizado y la copia solapada progresa por byte. Una prueba independiente con configuración sintética alternativa distingue inicialización, avance y límites. |
| T-LZ-02 | Cabecera corta o incoherente, falta de flag/literal/referencia, exceso y defecto de salida, tramo máximo válido, entrada sobrante, salida cero con y sin payload, exceso de cuota al reservar o emitir. | Resultado exacto solo con todos los tamaños y consumos válidos. Sin derivado aceptado tras fallo. Cola diagnosticable por separado bajo el modo de diagnóstico. |
| T-MSG-01 | Cuatro cabeceras inventadas con contador cero y sin marcador, con envolturas sintéticas de tipos `0x0c` y `0x06`. Añadir un marcador reconocido con índice fuera de vista y una tabla válida con terminador en su entrada única. Variar IDs repetidos, offsets impares, compartidos y no monótonos, y un offset dentro del índice. | Para reconocer la familia se requieren marcador y estructura. Los intervalos acotados conservan alias y diagnósticos. Rechazo del destino que pisa el índice. |
| T-MSG-02 | Vista con marcador desconocido, par subrogado bien formado y uno aislado, controles desconocidos y `0x59` con bytes inventados ambiguos. Situar un terminador tras el offset siguiente. | Recurso opaco íntegro donde corresponda. Resultados estructurales independientes de la gramática. Ningún mensaje consume bytes del siguiente y el modelo de diagnóstico conserva lo desconocido. |
| T-REG-01 | Dos fixtures con igual ID y distintos marcadores `UK`/`US` y variante, otro con marca `JP` en varias regiones y revisión fuera del perfil. | Identidades distintas sin equivalencia automática. Identificación disponible ante revisión fuera de alcance. |
| T-SEC-01 | Nombres inventados vacíos, reservados Win32, variantes de mayúsculas y Unicode, punto/punto doble, separadores alternativos, ADS, NUL y rutas absolutas. Probar alias y colisiones con un padre y destino temporales. | Ningún nombre de origen llega a la API de rutas. Salidas generadas estables. Destinos peligrosos o no exclusivos se rechazan. |
| T-SEC-02 | Entorno temporal de prueba con enlaces simbólicos en componentes, junctions o puntos de reanálisis y simulación de sustitución concurrente del padre o destino. Inyectar ausencia de capacidad del sistema de archivos. | Ninguna escritura sale del ancla autorizada. Identidad cambiada o capacidad insuficiente produce fallo explícito. Los destinos preexistentes se conservan. |
| T-SEC-03 | Simular escritura corta, disco lleno, permisos perdidos, cancelación antes de publicar, destino aparecido al publicar, fallo de flush, cancelación tras publicar y temporales de otra sesión. | Fallos previos sin directorio final nuevo. Un conjunto ya visible se conserva y se diagnostica cualquier durabilidad pendiente. Limpieza solo de archivos propios. |
| T-SEC-04 | Doble con millones de entradas declaradas, producción acumulada en el límite y un byte más, OOM inyectado y saturación de diagnósticos. | Cuotas previas a reservas/lecturas, errores estables y estado completo imposible si se omitió un error requerido. |
| T-CLI-01 | Probar los comandos de IO-03.7-A y recorrer con dobles cada fila de la tabla de CLI-02, incluidos error interno, layout ambiguo requerido, revisión no soportada y `identify` con identidad conocida y compatibilidad pendiente. Inyectar dos fallos recuperables y fatales para confirmar precedencia. | Comprobar código, diagnóstico y estado JSON exactos y sus diferencias con identificación compatible. Demostrar que el modo de lectura sólo emite manifiestos o diagnósticos y nunca crea payloads. |
| T-CLI-02 | Invocar `extract` sobre fixtures con y sin destino explícito y con los fallos operativos de T-SEC-02/03. Comparar el manifiesto con el contrato de IO-03.7-A y verificar los estados de publicación. | Extracción exclusiva con destino nuevo. Códigos, diagnóstico y estado coherentes al publicar, abortar, cancelar o no poder confirmar durabilidad. |
| T-MAN-01 | Dos ejecuciones con los mismos bytes y opciones en distintos hosts, rutas y TZ, incluyendo identidad desconocida, números de 64 bits, opacos y fallos. | Manifiestos deterministas idénticos. Rendimiento/tiempo/rutas locales fuera del núcleo. Perfil público excluye identificadores y datos privados. |
| T-HASH-01 | Vectores SHA-256 públicos de entrada vacía, `abc` y un millón de `a`. Repetir en una llamada y con fragmentaciones que crucen 55, 56, 63, 64 y 65 bytes, también con un tramo vacío. Comparar con el digest de referencia de cada fixture. | Los 32 bytes de digest coinciden exactamente, con el mismo hexadecimal minúsculo de 64 caracteres en Windows y Linux, y al contrastar los proveedores autorizados. Un fallo del proveedor invalida el digest. |
| T-QA-01 | Entradas inventadas generadas con semilla fija, mutaciones acotadas por parser y repetición de casos fallidos reducidos. Comparar GCC y Clang y contrastar MSVC. | Sin lecturas fuera de rango, fugas, bloqueos ni divergencias de clasificación. ASan/UBSan donde estén disponibles y códigos/semillas reproducibles. |

### Casos de concurrencia de T-READ-01

| Caso sintético | Aceptación |
|---|---|
| Lecturas por ventanas sobre el mismo objeto estable y metadata de ruta equivalente | Exactitud de bytes y tamaño. Confirmación final con identidad estable. |
| Windows, intentar escritura o renombrado incompatible mientras existe el handle, y probar apertura con un escritor preexistente | En el volumen candidato, la operación incompatible falla. Con apertura de prueba bloqueada se informa falta de garantía de fuente (`SOURCE_UNSTABLE`, exit 5). Un doble verifica el caso de volumen sin compartición fiable. |
| Cambiar la identidad que resuelve la ruta conservando el descriptor original, usando un doble en Windows y un directorio temporal sintético en Linux | No se lee el sustituto. `SOURCE_CHANGED`, exit 5, sin hash verificado ni publicación. |
| Modificar el mismo objeto con tamaño constante, truncarlo y ampliarlo antes de entregar una ventana o antes de confirmar | Registrar `SOURCE_CHANGED` por metadata o tamaño y retener el límite inicial. Ninguna ventana fallida se entrega como exacta. Un EOF sin cambio observable se clasifica como `TRUNCATED`. |
| Simular escritura transitoria entre cotejos con las mismas muestras de tamaño, timestamps y hash inicial/final; repetir con bloqueo únicamente cooperativo y sin otra garantía | Sin precondición de estabilidad, se informa `SOURCE_UNSTABLE` aunque coincidan los cotejos. No se admite verificación plena ni publicación. |
| Usar instantánea privada estable y otra copia que el doble marca como tomada de una fuente activa | Con la primera se permite el flujo exacto; con la segunda no se acredita estabilidad. Las salidas provisionales se eliminan por identidad propia. |

**QA-01 — Matriz de verificación.** Probar locales, endian explícito, x64 Windows y Linux.
Añadir un consumidor de 32 bits cuando esté disponible y un host big-endian cuando exista
un entorno verificable. Conservar evidencia de compilador, versión, configuración,
semilla y código de salida. Ningún fixture usa bytes comerciales. Las pruebas aleatorias se
ejecutan con cotas de tamaño, iteraciones y tiempo y una semilla registrada. Mantener
colección de regresiones sintéticas mínimas. Usar ASan y UBSan en las configuraciones que
los soporten. MSVC con advertencias estrictas y análisis de memoria disponible aporta
un contraste de ABI y API de host. Registrar los casos aún no cubiertos por cada matriz.
