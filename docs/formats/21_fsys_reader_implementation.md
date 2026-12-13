# 21 — Lector FSYS del extractor PC

IO-03.4 incorpora la biblioteca C11 `xd_extractor_fsys`. IO-03.3 enumera
la FST y entrega a su consumidor el offset y tamaño de cada archivo. El
lector recibe dicha extensión sobre una vista `XdDisc` de la misma fuente
y perfil. También acepta regiones explícitas de un disco lógico para
diagnóstico y pruebas. IO-03.2 realiza el mapeo ISO o CISO, IO-03.1
controla la fuente y el lector de IO-01 interpreta las palabras BE de
buffers ya acotados. El módulo inspecciona metadatos y cabeceras, sin
escritura ni descodificación de datos.

## API y vigencia

```c
void xd_fsys_init(XdFsys *fsys);
void xd_fsys_close(XdFsys *fsys);
XdFsysResult xd_fsys_open(XdFsys *fsys, XdDisc *disc, uint64_t offset,
                          uint64_t length, const XdFsysLimits *limits);
XdFsysResult xd_fsys_check(XdFsys *fsys, bool require_stable);
XdFsysResult xd_fsys_info(XdFsys *fsys, XdFsysInfo *out);
XdFsysResult xd_fsys_member(XdFsys *fsys, uint32_t index, XdFsysMember *out);
```

Inicializa almacenamiento nuevo con `XD_FSYS_INIT` o `xd_fsys_init`.
`open` toma prestado el disco abierto, valida la región completa y
publica el estado al terminar. El llamante serializa las llamadas de ambas
vistas, mantiene abierto el disco durante su uso y cierra antes de copiar
el proceso con `fork`. Los handles tienen identidad propia. Una apertura
fallida conserva cerrada una vista previamente cerrada. Una apertura
sobre una vista activa devuelve `BAD_STATE` y la conserva. `close`
libera la memoria FSYS, admite `NULL` y repetición, y deja el disco al
llamante.

`XdFsysInfo` entrega la ubicación lógica, extensión declarada, cantidad,
límites, recuentos del bloque final y buffers crudos de cabecera y bloque
final. `XdFsysMember` copia los metadatos de un índice de base cero en el
orden original de la tabla. Expone offsets del descriptor, datos y
nombres, offset lógico absoluto del miembro, tamaños almacenado y
declarado, identidad, banderas, índice de tipo, cobertura, alias y
observaciones de compresión, además del prefijo de descriptor intacto.
`XdFsysName` presta bytes hasta el cierre. Offset cero produce puntero
nulo. Un nombre presente y vacío conserva un puntero no nulo y longitud
cero. La longitud excluye el terminador. Las referencias precedentes
representan una instantánea histórica después de un cambio de fuente.
[Cabecera pública](../../tools/extractor/include/xd_fsys.h)

Las consultas revalidan la fuente y preservan el parámetro de salida ante
error. `check` pasa la solicitud de estabilidad al disco, incluida la
distinción `UNVERIFIED`, compartición protegida en Windows y lease
candidata en Linux. Una invalidación de origen es terminal. La copia de
metadatos y la comprobación puntual no elevan garantías ni prueban vigencia
futura. Una lectura incompleta o un error se devuelve por
`XD_FSYS_DISC_ERROR` con los códigos originales de disco y fuente.
[Contrato de disco](../../tools/extractor/include/xd_disc.h)

## Perfil y cotas estructurales

La firma de arranque es `FSYS`. El prefijo mide `0x60` bytes y el
bloque final `0x20`. La longitud BE en `0x20` debe coincidir con la región
entregada. El mínimo estructural del perfil es `0x80`. Los campos `0x0c`,
`0x40`, `0x44` y `0x48` dan cantidad e inicios de tabla, nombres y
datos. Se conserva íntegro el prefijo, incluidos discriminante, grupo,
banderas, `0x1c` y demás palabras opacas. El prefijo del bloque final
verificado consta de 28 bytes cero y la firma `FSYS`. Firma incorrecta
es estructura inválida. Firma correcta con relleno distinto da
`UNSUPPORTED_FOOTER`.

El orden requerido es cabecera, tabla, nombres, prefijos de descriptor,
datos y bloque final. Se permiten huecos. La entrada de cuatro bytes de
cada índice apunta a un prefijo de `0x30` bytes. Se rechazan prefijos
duplicados, truncados, entrelazados o fuera de su zona. La zona de nombres
termina en el menor offset de descriptor. Con cero miembros se omite
su lectura. La separación observada de `0x70` y la alineación observada
de 32 bytes se conservaron como evidencia del corpus. El perfil admite
offsets válidos sin esas propiedades.

Un nombre con offset distinto de cero necesita NUL dentro de la zona y
del límite de búsqueda. Se admiten repetidos, vacíos, bytes no ASCII,
UTF-8 inválido, puntos, separadores y nombres reservados de Windows. Los
nombres se conservan como metadatos, sin usarlos como rutas. La futura
extracción planificará destinos generados por índices. El offset corto
cero se conserva como ausencia por política de compatibilidad. El prefijo
crudo de cada descriptor incluye su palabra de identidad, las cuatro
palabras opacas y los campos desconocidos. El ID, el tipo, el byte
residual y el índice de tipo preservan los valores originales. Su
interpretación semántica y los bytes entre prefijos quedan pendientes.

Cada rango positivo debe caber en `[datos, S - 0x20)`. Puede terminar
exactamente antes del bloque final. Un rango vacío puede apuntar al límite
y queda excluido del cómputo de solapes. Los dos recuentos de finales se
mantienen separados. Los rangos positivos idénticos son alias y se
identifican en todos sus miembros. Cualquier otro solape positivo se
rechaza por política defensiva. Un defecto estructural en un solo miembro
rechaza el contenedor entero, sin recuperación parcial, según
[FSYS-04](16_extractor_architecture.md#contenedores-fsys). IDs y nombres
repetidos son independientes de los rangos compartidos. Las sumas
absolutas se acotan de antemano con el intervalo lógico verificado. Las
cotas internas se comprueban por resta antes de sumar y las reservas
verifican sus productos.

La cobertura de cada rango es vacío, almacenado, virtual cero o mixto.
Cabecera, tabla, zona de nombres y prefijos de descriptor y bloque final
requieren bytes almacenados. Las ventanas de metadatos se leen a través
de IO-03.2 en bloques de hasta 1 MiB. El estado preparado por una apertura
fallida se libera. Las zonas opacas fuera de las lecturas declaradas
pueden seguir siendo investigadas desde la extensión FST original.

## Reconocimiento de compresión

El bit `0x80000000` del descriptor indica compresión. Con el bit limpio,
se requieren tamaños iguales. Un prefijo literal `LZSS` en ese caso se
registra solo como observación. Con el bit activo, se exigen cuatro bytes
de capacidad dentro del rango almacenado. Una firma física diferente, o
una firma cuya cobertura física no se pudo muestrear, deja el estado
`UNKNOWN_COMPRESSION`. Con firma física `LZSS`, se requieren 16 bytes
almacenados, incluido espacio físico para la cabecera. Los tamaños BE de
salida y almacenado total deben concordar con el descriptor. El cuarto
campo de la cabecera se conserva opaco. Tamaños discordantes o una
cabecera reconocible demasiado corta devuelven
`COMPRESSION_INCONSISTENT`. Una zona virtual dentro de la cabecera
reconocida da `MISSING_METADATA`. `prefix_sampled` distingue evidencia
física de ausencia de muestreo. El estado `LZSS` valida el encuadre y sus
declaraciones. El flujo, la salida, los tokens y la inicialización de
ventana corresponden a IO-03.5.

## Presupuestos y diagnósticos

`XdFsysLimits` permite reducir límites de 65.536 miembros, 8 MiB en la
zona de nombres y 1.024 bytes por búsqueda de terminador, incluido el
NUL. Los dos límites de cantidad y búsqueda proceden de las sondas. El
límite de memoria de nombres es una política del extractor. La memoria
persistente es el estado, el vector de miembros y la instantánea acotada
de nombres. Al abrir se añaden `4N + 2N * sizeof(Interval)` bytes más las
ventanas temporales de disco/fuente. No hay reserva según el tamaño de
salida declarado. Una ordenación iterativa por mezcla limita las dos
validaciones de intervalos a `O(N log N)`, con `O(N)` auxiliar.
El resto del análisis cuesta `O(B + N * L + C)`, con `B` bytes de
nombres, `L` de presupuesto por búsqueda y `C` tramos de cobertura
inspeccionados. Los alias reutilizan la cobertura consolidada.

Los diagnósticos distinguen argumentos, estado, firma inicial,
truncamiento, estructura, variante de final, rango, desbordamiento,
presupuesto, falta de memoria, metadatos virtuales, incoherencia de
compresión y error delegado. Las búsquedas de nombres que agotan un
presupuesto menor que el rango devuelven `LIMIT_EXCEEDED`. Una zona
completa sin terminador devuelve `MALFORMED`.

## Verificación y límites

Los seis grupos `fsys.*` comprueban la estructura (incluidos 2.080
truncamientos y 31 mutaciones), siete etapas con cuatro modalidades de
fallo de lectura, invalidación posterior y una zona de nombres de más
de 1 MiB. Los fixtures nativos cubren CISO con huecos y metadatos
ausentes, pasos FST → FSYS en ISO y CISO, y un offset superior a 4 GiB
en un ISO plano disperso genérico. El fixture GameCube conserva el
tamaño convencional.

El oráculo diferencial marca individualmente cada byte ocupado y compara
bitmaps de pertenencia. No ordena rangos. Con semilla `0x93f1c52b`
ejecutó 4.096 casos, con 1.428 aceptados, 1.366 rechazos por solape
parcial y 1.302 por rango. Las vistas aceptadas registraron 1.492 entradas
marcadas como alias. La permutación de descriptores valida la
enumeración y se comprueban ambas cuentas del límite final. La matriz
obligatoria completó 13 configuraciones con 229 ejecuciones CTest
satisfactorias y cero omisiones, incluidos ASan y UBSan combinados
en Debug y Release para GCC y Clang. Clang-cl superó la variante UBSan.
La regresión del núcleo registró 273 comprobaciones y cero fallos.
[Pruebas del extractor](../BUILDING.md#11-lector-fsys-io-034)

Los totales de investigación de 7.654 contenedores, 25.780 miembros,
22.501 marcados LZSS, 3.279 planos y 721 finales exactos son históricos.
El patrón de relleno, el paso de descriptor y la alineación se documentan
como observaciones en esas muestras. La ejecución IO-03.4 fue únicamente
sintética. La auditoría aplicó además estas políticas, solo por cálculo, a
los metadatos históricos y no previó rechazos. Es una predicción que no
abrió imágenes ni valida los contenedores reales. Quedan pendientes las
variantes desconocidas, la evaluación de AF_VSOCK y la validación
multirregional, que corresponde a IO-03.8 y requiere autorización. Se
conserva la distinción entre tipos observados, inferidos y opacos.
[FSYS histórico](06_fsys_container.md) · [Inventario](08_fsys_member_inventory.md) ·
[Diseño y guardas](17_extractor_validation_and_security.md)

## Auditoría y deuda técnica

La auditoría funcional independiente obtuvo **PASS** con datos sintéticos.
Comparó la API con un oráculo propio, inyectó fallos de lectura, de fuente y
de memoria, y repitió las matrices de Windows y de Linux aislado. Registró
tres hallazgos LOW y siete informativos, ninguno bloqueante. Sus decisiones
y fases están en el [plan](19_extractor_implementation_plan.md#condiciones-de-entrada-y-sha-256).

- **LOW-01.** El director aceptó el rechazo completo del contenedor.
- **LOW-02.** `XD_FSYS_MALFORMED` agrupa varias causas y la API no indica el
  miembro ni el offset. Es deuda técnica hasta IO-03.7-A.
- **LOW-03.** De 21 defectos introducidos en copias privadas, las pruebas
  FSYS del proyecto detectaron 18 con MSVC Release. Los otros tres se
  repitieron en las ocho configuraciones del lanzador Linux. Es deuda
  técnica no bloqueante:

| Defecto introducido | Resultado | Regresión futura |
|---|---|---|
| Suprimir la revalidación final de la fuente en `xd_fsys_open` | Sin detectar con MSVC Release ni en Linux | Cambio de fuente tras la última lectura de un contenedor también inválido. Debe prevalecer el cambio |
| No liberar el estado de una apertura fallida | Sin detectar con MSVC Release. En Linux lo detecta LeakSanitizer, con ASan en GCC y Clang | Contar reservas y liberaciones sin depender de un sanitizador |
| Admitir un nombre que empieza justo al final de su zona | Sin efecto observable, porque la búsqueda de cero bytes también falla | Ninguna imprescindible. Conviene fijar el límite exacto |

También faltan pruebas versionadas de fallo de reserva de memoria y de un
contenedor válido con el máximo de miembros. La auditoría las cubrió con
herramientas privadas.

El coste de apertura y consulta es lineal. En NTFS fue de unos 0,6 ms por
miembro, debido a las revalidaciones heredadas. Es una medida de PC en un
solo equipo. Si el llamante cierra el disco y lo reabre con otro archivo
mientras la vista sigue activa, el lector no puede detectarlo. El contrato
lo prohíbe. Los metadatos en huecos virtuales de CISO y los bloques finales
con relleno no nulo se rechazan y deben contrastarse en IO-03.8.
