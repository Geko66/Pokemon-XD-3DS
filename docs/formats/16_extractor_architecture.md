# 16 — Arquitectura y contratos del extractor de PC

IO-02.5 fija los contratos que deberá implementar IO-03. Las reglas binarias se apoyan en
[01 a 15](01_gamecube_disc.md). Las medidas observadas conservan el alcance de sus muestras.
Las decisiones de implementación se identifican como propuestas de esta especificación. La
[matriz de trazabilidad](19_extractor_implementation_plan.md#trazabilidad) vincula requisitos,
evidencias y pruebas.

## Herramienta, módulos y memoria

**ARC-01 — Separación de capas.** Se propone C11 y CMake con un ejecutable de PC para Windows
y Linux. C11 permite reutilizar IO-01 directamente y usar tipos exactos con el mismo modelo de
memoria. C++ sigue siendo una alternativa si una dependencia aprobada justifica su coste de
integración. Python queda para generar fixtures sintéticos o comparar salidas de prueba, sin
dependencia de ejecución. La compilación de PC enlazará solo los módulos que use. La parte de
formatos quedará separada de las APIs de archivos, de la CLI y de libctru, citro3d y NDSP.
Los dos perfiles de consola conservan el mismo motor y la misma lógica.

| Módulo previsto | Entrada y salida | Dependencias permitidas |
|---|---|---|
| CLI y coordinación | Opciones validadas, plan, diagnóstico y código de salida | Descriptores enumerados por FST/FSYS, serializador de PC y, para extracción, transacción |
| E/S de PC | Handle de archivo, longitud y lecturas/errores posicionados | Adaptador de host Windows o Linux |
| Vistas ISO/CISO | Fuente física → vista lógica y mapa de cobertura | Interfaz de E/S, IO-01 y aritmética comprobada |
| GameCube/FST | Vista lógica → identidad y árbol de descriptores | Vista de lectura e IO-01 |
| FSYS | Subvista FST → miembros y metadatos de contenedor | Vista acotada e IO-01 |
| LZSS | Rango de tokens → sumidero provisional y estado exacto | IO-01 para cabecera y presupuesto de ejecución |
| Mensajes e identificación | Vista validada → familia, rangos y metadatos opacos | IO-01 y descriptores de recursos |
| Plan y manifiesto | Identidades y representaciones → inventario, diagnósticos y hashes | Proveedor SHA-256 de PC aprobado antes de IO-03.7-A |
| Salida segura | Plan verificado → rutas generadas y transacción | Adaptador de destino PC y contrato de manifiesto de IO-03.7-A |

**ARC-02 — Propiedad.** La sesión posee el handle de entrada y sus presupuestos. Cada vista
hija contiene una base y longitud verificadas y toma prestada la vista padre. Ninguna vista hija
sobrevive al cierre del padre. Quien solicita una lectura posee el destino. Un contexto de
recorrido posee las ventanas temporales y sus metadatos. Un descriptor duradero contiene offsets
y longitudes o una copia acotada de metadatos, nunca punteros a una ventana reciclable. La
transacción posee sus handles y temporales hasta publicar o abortar. IO-01 toma prestado un
buffer inmutable de longitud `size_t`, exige destinos disjuntos y conserva cursor y salidas al
fallar tras inicializarse. Se usará en ventanas acotadas con sus funciones BE/LE, incluidas
lecturas desalineadas. El tamaño de una imagen o un miembro no se convierte directamente en
una reserva de memoria. El estado del descodificador y el de cada sesión se mantienen separados.
[Contrato de IO-01](../BUILDING.md#6-lector-binario-portable) · [API](../../source/core/xd_binary_reader.h)

## Fuentes posicionadas

**READ-01 — Contrato de lectura exacta.** Apertura explícita de un archivo regular local en
solo lectura. Capturar identidad de handle y tamaño físico. Cerrar explícitamente tras la última
vista. Exponer tamaño físico y límite lógico como `uint64_t`, y aceptar offset y longitud de vista
de 64 bits. Comprobar `inicio <= límite` y `longitud <= límite - inicio`, además de sumas,
productos y conversiones a tipos del host, antes de leer o reservar. La llamada de lectura acepta
un destino del llamante, acotado al tamaño de transferencia y a `SIZE_MAX`. Con longitud cero
se admite `inicio == límite`, sin acceso al medio ni al puntero de destino. Un inicio mayor
falla también con longitud cero. La operación usa una ventana provisional para que el resultado
visible se confirme solo al completar el rango. Para una copia larga se itera por ventanas y
la transacción decide cuándo es aceptable el objeto completo.

La capa de host utiliza posiciones explícitas, sin alternar `seek` y `read` sobre un cursor
compartido. Reintenta interrupciones recuperables y lecturas cortas con avance positivo
dentro de la solicitud. EOF prematuro es `TRUNCATED`, un error del sistema es `READ_IO` y
una conversión irrepresentable es `OVERFLOW`. Las lecturas que fallan carecen de resultado
exacto aceptable. La sesión retiene un único descriptor o handle para todas las lecturas,
incluidas las de hash. El sistema identifica el objeto abierto y verifica por separado que
la ruta inicial siga resolviendo a ese objeto. Sólo las comprobaciones de metadatos de ruta
pueden abrir un segundo handle, sin leer datos de él.

La apertura entrega identidad, tamaño inicial, metadatos de modificación y nivel de garantía
de estabilidad. Windows usa compartición obligatoria del sistema de archivos cuando sus
garantías están verificadas. En Linux, un bloqueo cooperativo o la coincidencia de metadatos
constituyen controles auxiliares. La validación completa, los hashes verificados y la extracción
exigen una fuente estable durante toda la operación. Bajo las condiciones definidas para cada
host se admite una instantánea privada estable. Sin esa precondición, sólo se permite diagnóstico
parcial sin acreditar identidad física. Las comprobaciones antes y durante las lecturas, al
terminar y antes de publicar invalidan el trabajo ante un cambio detectado.
[Contrato de estabilidad de la fuente y pruebas](17_extractor_validation_and_security.md#estabilidad-de-la-fuente-read-01)

### Interfaz de IO-03.1

`XdFileSource` posee la sesión sobre una ruta nativa absoluta. Se inicializa con
`XD_FILE_SOURCE_INIT` o `xd_source_init` antes de abrir. Una apertura fallida deja la
instancia cerrada. Es válido cerrar repetidamente. `xd_source_info` revalida el
objeto, la ruta y la protección activa antes de copiar la instantánea inicial.
Ante un fallo conserva la salida. El resultado refleja el estado comprobado en
la llamada, con la misma invalidación terminal que una lectura. Una consulta
exitosa carece de garantía sobre usos posteriores. Cada instancia requiere
llamadas serializadas. Se pueden usar distintas instancias en paralelo. Cerrar
antes de hacer `fork`.

`xd_source_read_some` hace una transferencia nativa con reintentos acotados de
interrupciones y puede devolver un avance menor que el solicitado. Ante un fallo,
el destino puede haber cambiado y el contador conserva su valor previo.
`xd_source_read_exact` conserva el destino ante un fallo mediante una ventana
provisional de hasta 1 MiB, independientemente del tamaño inicial. Cada petición
valida todo el rango con respecto al tamaño inicial. Longitud cero hasta el fin
inclusive admite destino nulo y evita E/S. En un archivo vacío ese caso se limita
al offset cero. Los rangos aritméticamente irrepresentables producen `OVERFLOW`,
los que exceden el archivo producen `OUT_OF_RANGE` y los que exceden la ventana
producen `LIMIT_EXCEEDED`. Un destino nulo o insuficiente para una transferencia
positiva produce `INVALID_ARGUMENT`. Un EOF prematuro con metadatos consistentes
produce `TRUNCATED`. El fallo nativo o el agotamiento de los reintentos produce `READ_IO`.

`xd_source_read_window` enlaza la lectura exacta con una vista de IO-01. El llamante
retiene el buffer y mantiene sus bytes intactos durante la vista. El límite de 1 MiB
restringe el buffer provisional de una llamada. La contabilidad de 256 MiB para
todo el extractor corresponde a la capa que gestione conjuntamente sesiones,
estructuras y destinos. [API de fuente](../../tools/extractor/include/xd_source.h) ·
[Adaptador de IO-01](../../tools/extractor/include/xd_source_window.h)

**READ-02 — ISO plano.** La vista lógica usa base cero y el mismo tamaño que el archivo físico.
La selección del backend plano es explícita y prescinde de la extensión. La cabecera, firma,
tamaño nominal y rango permitido para un perfil GameCube se validan en IO-03.3, en una capa
separada del backend.

**READ-03 — CISO de GameCube.** Cabecera física de `0x8000` bytes, firma `CISO`, tamaño de bloque
`B` u32 LE en `0x04` y `0x7ff8` marcas a partir de `0x08`. Para el perfil inicial se exigen
`B > 0` y marcas 0/1. Con `H = 0x8000`, `S` físico y `N` marcas presentes, comprobar `H <= S`
y `N <= (S - H) / B` antes de calcular el final mapeado `H + N × B`. Sea `i = L / B`,
`r = L % B` y `P(i)` la suma de marcas anteriores a `i`. Una marca presente se lee en
`H + P(i) × B + r`. Una marca omitida produce ceros virtuales con cobertura identificada
como omitida. Una solicitud que cruza fronteras se divide en tramos de hasta `B - r` y se
valida completa antes de devolverla. El índice prefijo tiene tamaño fijo y una ventana de
lectura menor que `B` es válida.

Se distinguen tamaño físico, final físico mapeado, capacidad lógica (`0x7ff8 × B`), final lógico
del último bloque presente y límite de disco efectivo. La capa comprueba la disposición CISO
contra un límite efectivo suministrado por el llamante. La cabecera GameCube se corrobora en
IO-03.3. Una marca o tamaño inválido se diagnostica sin reinterpretar el archivo como ISO.
En el contrato de producción, los metadatos y archivos requeridos deben tener cobertura física
completa. La inspección puede mostrar ceros virtuales y su procedencia sin acreditar bytes originales.
[Contenedor, guardas y resultados](02_ciso_container.md)

**READ-04 — NKit.** Examinar el sufijo únicamente tras el final físico mapeado. Admitir ausencia,
sufijo opaco o `NKIT  v2` reconocido. Validar cabecera mínima, campos BE, banderas y longitudes antes
de leer cada parte. Cotejar tamaño original declarado y mapa de relleno con la vista, marcando por
separado bloques omitidos con y sin indicio de relleno NKit. Registrar los campos desconocidos como
opacos. Un sufijo incompatible se señala y la vista base conserva sus propias cotas. El tamaño y
los hashes declarados permanecen como metadatos sin verificar. La salida CISO con ceros virtuales
carece de una garantía de reconstrucción fiel. No se reconstruye relleno ni se modifica la entrada.
[Campos NKit v2 y límites](02_ciso_container.md#metadatos-nkit-v2-observados)

### Interfaz de IO-03.2

`XdDisc` posee una fuente de IO-03.1 durante toda su vida. Inicialícese con
`XD_DISC_INIT` o `xd_disc_init`. Una apertura fallida deja la vista cerrada y
`xd_disc_close` admite llamadas repetidas. Las llamadas requieren serialización
por vista, sin cursor compartido. Se pueden usar vistas independientes en paralelo.
Ciérrese la vista antes de `fork`. `xd_disc_info` revalida la fuente y expone el
tamaño físico, lógico, perfil de garantía y metadatos de contenedor. Los errores
de IO-03.1 se conservan en `XdDiscResult.source_error` con `XD_DISC_SOURCE_ERROR`.
Los demás códigos distinguen errores propios del contenedor y del rango.

| Selección o error | Contrato |
|---|---|
| `XD_DISC_ISO` | Límite lógico igual al tamaño físico, incluido cero. Requiere `XD_DISC_SIZE_UNSPECIFIED`. Una firma completa CISO devuelve `FORMAT_MISMATCH` |
| `XD_DISC_AUTO` | Sondea exclusivamente la firma de cuatro bytes CISO. Sin coincidencia completa devuelve `UNKNOWN_FORMAT` |
| `XD_DISC_CISO` | Firma completa y estructura dentro del perfil. Sin firma devuelve `FORMAT_MISMATCH` si hay cuatro bytes. Menos de cuatro bytes, cabecera o cuerpo incompleto, bloque cero y marcas fuera de 0/1 devuelven `MALFORMED` |
| `UNSUPPORTED` | Bloque superior al límite inicial de 2 MiB. Es una política de alcance de esta implementación. Los bloques menores, incluidos los no potencias de dos, se aceptan mediante la misma traducción |
| `AMBIGUOUS_LAYOUT` | Falta el tamaño efectivo, excede la capacidad del mapa o deja un bloque presente completamente fuera de la vista |

El límite de CISO es un número de bytes indicado por el llamante mediante
`ciso_logical_size`, independiente del sufijo. Una última ranura presente puede
tener relleno físico fuera del límite lógico. Las omisiones al final siguen
dentro de la vista cuando las cubre el límite declarado. El índice prefijo ocupa
65.522 bytes y se construye en una pasada por 32.760 entradas. Cada traducción
de bloque cuesta tiempo constante. Una lectura recorre solo los tramos solicitados,
con una ventana provisional de hasta 1 MiB. La API ofrece lectura exacta, que
conserva el destino en caso de fallo. Una longitud cero admite destino nulo
hasta el final incluido y comprueba la fuente sin leer datos.

`xd_disc_coverage` distingue datos almacenados y ceros virtuales e indica cuánto
queda del bloque dentro del límite lógico. El indicio NKit se activa únicamente
para el perfil de metadatos coherente. Se reconoce la forma histórica con
bloques de 2 MiB, banderas `0x005f`, cabecera de 68 bytes y mapa de 508 bytes.
Se distinguen ausencia, sufijo opaco, perfil coherente, truncamiento,
incompatibilidad e incoherencia. Un sufijo ajeno o inconsistente deja intactas
la traducción y sus cotas. Los valores declarados permanecen sin verificar y
ningún byte del sufijo se entrega en la vista lógica.
[API de disco](../../tools/extractor/include/xd_disc.h)

## Interfaz de IO-03.3

`xd_gc_read_header` reconoce una cabecera presente en una vista prestada. Para
la validación completa, `xd_gc_open` adquiere su propia vista lógica y solo
entrega un objeto después de verificar cabecera, geometría, metadatos de
arranque y FST. El perfil nominal satisface I-01 y aporta la longitud a CISO
antes de interpretar la cabecera. La cobertura se obtiene de IO-03.2, y los
campos binarios se leen con IO-01. `xd_gc_entry` enumera por índice FST incluso
cuando hay nombres compartidos o rangos de archivo solapados. Las operaciones
comprueban el estado de la fuente y devuelven sus fallos sin aumentar sus
garantías. [Contrato detallado](20_gamecube_fst_implementation.md) ·
[API GameCube](../../tools/extractor/include/xd_gamecube.h) ·
[Tipos FST](../../tools/extractor/include/xd_fst.h)

## GameCube, FST y alcance regional

**DISC-01 — Identidad y cotas.** Interpretar cabecera de arranque, número de disco y revisión con
campos acotados. Contrastar firma GameCube `0xc2339f3d` en `0x1c` y la firma Wii en `0x18`.
El código de seis bytes, la región del identificador y, cuando está disponible, BI2 (`0x0458`)
se registran por separado. Una discrepancia se diagnostica y deja la compatibilidad pendiente.
Leer los campos BE de DOL y FST en `0x0420–0x042c`. Validar offset DOL dentro de la vista y
rango de FST con el tamaño real declarado, registrando la reserva como dato separado. El perfil
inicial usa el tamaño nominal GameCube `0x57058000` como límite de disco y exige capacidad
lógica suficiente para cubrirlo. Una vista CISO mayor, el último bloque almacenado y la eventual
declaración NKit no amplían por sí solos ese límite. La aceptación de variantes de imagen
recortada queda abierta. Las pruebas unitarias pueden usar vistas lógicas inventadas de tamaño menor.

**FST-01 — Jerarquía y nombres.** Raíz de directorio en índice 0 y preorden de entradas de
12 bytes. El primer byte distingue archivo 0 o directorio 1 en el perfil inicial. Los tres
bytes siguientes son offset de nombre u24 BE respecto de la tabla de nombres. Las dos palabras
u32 BE restantes son offset lógico/tamaño para archivos, y padre/fin exclusivo de subárbol
para directorios. Comprobar `1 <= N <= tamaño_fst / 12` antes de multiplicar, usar `N` de
la raíz y calcular la tabla de nombres en el resto del intervalo. Omitir el nombre de la raíz
al construir la jerarquía. Mantener una pila de padres activos. Exigir padre esperado y
`índice < fin <= fin_del_padre`. Un final igual a `índice + 1` permite directorios vacíos.
Cada nombre referenciado requiere NUL dentro de la tabla y del presupuesto de búsqueda.
Conservar los bytes previos al terminador y distinguir ausencia, vacío y referencia inválida.
El orden fijo de enumeración es por índice, con su padre y su cadena de nombres originales.
[Cabeceras y FST](01_gamecube_disc.md) · [Inventario](04_file_inventory.md)

**FST-02 — Rangos y duplicados.** Validar cada intervalo lógico, incluso el de longitud cero,
sin exigir alineación, contigüidad, orden de offsets de datos ni nombres únicos. Un archivo vacío
exactamente en el límite es válido y no necesita cobertura física. Registrar duplicidades y
solapamientos de rangos positivos por entidad. Los dos nombres pueden referir los mismos bytes
sin que se fusionen identidades. En la política de producción se excluyen rangos que pisan
metadatos protegidos de arranque o de la FST. Un archivo requerido que atraviese un bloque
omitido compromete la cobertura y detiene su extracción. La evidencia histórica de no solape
ni huecos en archivos no constituye una restricción general del formato.

**REG-01 — Compatibilidad e idiomas.** `GXXP01` revisión 0 es el objetivo inicial, `GXXE01`
revisión 0 la referencia prioritaria cuando se demuestre compatibilidad y `GXXJ01` revisión 0
la referencia adicional. Una revisión no autorizada puede identificarse en modo de metadatos.
La extracción inicial exige perfil reconocido. Preservar por separado edición, revisión, variante
de recurso, marcador original y clave propuesta de idioma (`es`, `en`, `fr`, `de`, `it`, `ja`).
Los marcadores `UK` y `US` se conservan distintos bajo `en`. El marcador `JP` aparece también
en tablas idénticas de las tres regiones. Coincidir en ID o marcador no acredita equivalencia
semántica ni compatibilidad de versiones. Registrar relaciones de identidad binaria, estructura
e IDs por separado. Aplicar intacta la regla 8 de `CLAUDE.md` a cualquier equivalencia futura.
[Estrategia regional](03_regional_disc_comparison.md) · [Investigación lingüística](09_regional_language_research.md) ·
[Requisitos lingüísticos](15_language_system_requirements.md) · [Procedencia](../../CLAUDE.md)

## Contenedores FSYS

**FSYS-01 — Layout reconocido.** Detectar la firma inicial `FSYS` en la vista FST y verificar el
layout observado antes de interpretar el índice. Exigir cabecera reconocida de `0x60` bytes y
longitud total declarada `S` en `0x20`, coherente con la longitud FST para el layout inicial.
Contador en `0x0c` y punteros BE a la tabla, nombres y datos en `0x40/0x44/0x48`, relativos
al contenedor. Preservar el discriminante `0x04`, el grupo `0x08`, las banderas `0x10` y
la palabra `0x1c` sin inferir versión, unicidad ni significado de sus bits. Cada entrada de
la tabla es un puntero BE de cuatro bytes. Acotar tabla y
prefijos de descriptor a `0x30` bytes, siguiendo los punteros y sin fijar un paso de `0x70`.
Acotar nombres dentro de su zona validada, cuyo límite se deriva del menor descriptor válido
cuando existe. Con cero miembros no se intenta obtener un primer descriptor ni se leen nombres.
Verificar el bloque final de `0x20` bytes con `FSYS` en los últimos cuatro. Con firma correcta y
prefijo final no nulo, registrar variante opaca y evitar interpretar el límite de datos como
verificado para producción. La alineación, los ceros y los tamaños de hueco observados son
evidencia, con excepción de las condiciones explícitas del perfil inicial documentado.
[Layout observado](06_fsys_container.md) · [Inventario estructural](08_fsys_member_inventory.md)

**FSYS-02 — Intervalo de datos.** Para el layout reconocido, usar
`[inicio_datos, S - 0x20)`. Un miembro positivo puede acabar exactamente en ese límite.
Un miembro de cero bytes puede apuntar al límite, sin leer allí una cabecera. Una longitud
positiva que lo cruce o empiece dentro del bloque final se marca como invasión. Separar
`positive_ends_at_footer` de `empty_at_footer`. Las estadísticas de finales exactos de
miembros positivos excluyen los vacíos. Los 721 finales exactos de IO-02.3-R1 correspondían
a miembros positivos. Los rangos positivos idénticos son alias admitidos y se marcan en cada
miembro. Cualquier otro solape positivo es un defecto estructural para el lector (FSYS-04).
Separar relleno confirmado, huecos, bytes desconocidos e intersecciones con metadatos. Las pruebas
de ambos casos límite están en [T-FSYS-02](17_extractor_validation_and_security.md#casos-sintéticos).

**FSYS-03 — Descriptor y compresión.** Preservar el índice, la palabra BE `+0x00` y sus partes
(ID u16, tipo u8 y byte residual), offset relativo `+0x04`, salida declarada `+0x08`,
banderas `+0x0c`, almacenado `+0x14`, nombre alternativo `+0x1c`, índice de tipo `+0x20` y
nombre corto `+0x24`. Guardar campos opacos e identificar las franjas desconocidas por rango
en el original intacto. Los nombres se guardan como bytes. Conservar puntero ausente, cadena
vacía y duplicidad como estados distintos. Una referencia de nombre inválida es un defecto
estructural (FSYS-04). Nunca usar un offset FSYS como offset físico CISO.

Clasificar con tres evidencias separadas: bit `0x80000000`, firma en rango y coherencia de tamaños.
Con indicador activo, exigir cabecera LZSS completa y tamaños concordantes antes de despachar.
Un miembro sin indicador y con tamaños coherentes para datos planos se conserva tal cual. Un
prefijo que parezca una firma en un miembro plano se registra como indicio para inspección, sin
activar un descodificador. Con indicador y formato de compresión desconocido, preservar el flujo
en representación almacenada y marcar `UNSUPPORTED_COMPRESSION` al pedir la salida. Un
encuadre LZSS reconocible pero incongruente y un miembro sin indicador con tamaños distintos son
defectos estructurales (FSYS-04). La clasificación de formato separa la estructura verificada, el
indicio por tipo/nombre y lo desconocido.
[Cabeceras de miembro](07_fsys_compression_research.md) · [Clasificación y confianza](05_resource_classification.md)

**FSYS-04 — Rechazo completo.** Un defecto estructural en cualquier miembro rechaza el contenedor
entero, sin recuperación parcial. El director aprobó esta política tras la auditoría funcional de
IO-03.4 para dar prioridad a la integridad de los recursos. Son defectos las referencias y rangos
inválidos, los descriptores solapados, los solapes parciales de datos y las declaraciones de
compresión incoherentes. Los nombres o identificadores duplicados, los tipos desconocidos, los
alias exactos, los miembros vacíos válidos y la compresión desconocida no son motivo de rechazo.
La variante de bloque final de FSYS-01 también impide la apertura, con un diagnóstico propio. El
contenedor rechazado se conserva íntegro a través de su entrada FST. Es una política del
extractor y no describe una propiedad universal del formato. El lector FST mantiene su criterio
propio y conserva, con una marca, los solapes parciales entre archivos.
[Implementación](21_fsys_reader_implementation.md)

## LZSS y tablas de mensajes

**LZ-01 — Dialecto de IO-02.4-B/C.** La cabecera dentro del intervalo almacenado tiene 16 bytes.
Firma `LZSS`, salida u32 BE en `+0x04`, almacenado total u32 BE en `+0x08` y palabra opaca en
`+0x0c`. Ambos tamaños deben concordar con el descriptor. Usar la configuración autorizada
provisional de anillo de 4.096 bytes a cero y cursor `0xfee`. No está confirmado que el ejecutable
original lo haga así. Los flags se consumen del bit menos significativo al más significativo.
El bit 1 consume un literal de un byte. El bit 0 consume `a,b` y referencia la celda absoluta
`a + 256 × ⌊b/16⌋` con longitud `3 + (b mod 16)`. Leer y escribir por byte con avance
circular independiente, permitiendo que una copia solapada reutilice bytes que acaba de escribir.
Las 4.096 celdas están disponibles al inicio, incluidas las últimas 18. El límite de salida se
comprueba antes de cada token.
[Dialecto y evidencia](11_lzss_algorithm_specification.md) · [Validación](12_lzss_experimental_validation.md)

**LZ-02 — Resultado estricto.** Exigir emisión exacta del tamaño declarado y consumo exacto del
payload. Los bits aún sin usar del último flag no constituyen bytes sobrantes. Salida cero
solo se acepta con payload vacío. Diagnosticar por separado falta de flag/literal/referencia,
exceso de salida, salida insuficiente, discrepancia de cabecera y bytes sobrantes. Imponer cotas
independientes de memoria, salida y trabajo. El anillo, el búfer acotado de lectura y el sumidero
provisional permiten contar y calcular hashes sin reservar el tamaño anunciado. Un fallo invalida
toda salida derivada de ese miembro. El diagnóstico puede contabilizar una salida exacta con
cola o evaluar hipótesis de historial de forma aislada y explícita. Esa ejecución nunca publica
derivados válidos ni cambia la configuración de producción. Las 23 muestras exactas respaldan
esta política dentro de la selección. Los ceros no quedan acreditados como rutina nativa ni
las últimas 18 celdas como ensayadas con material real.
[Comparación de rellenos](14_character_encoding_and_controls.md#contraste-del-historial-lzss)

**MSG-01 — Reconocimiento estructural.** Sobre una vista ya verificada, combinar marcador
`IT/FR/GE/UK/SP/US/JP` en `0x06`, cabecera de `0x10` bytes, contador u16 BE en `0x04`,
pares (ID u32 BE, offset u32 BE) desde `0x10` y rangos válidos. Asegurar que el índice cabe
antes de multiplicar y que cada destino queda fuera del índice, dentro de la vista y deja espacio
para la unidad mínima. Validar identificadores y registrar repetidos, orden o destinos compartidos.
Cero entradas sin marcador reconocido no identifica la familia. En la muestra H03, H08, H13 y
H05 pasaron la comprobación estructural por vacuidad. Un marcador conocido sin estructura válida
requiere diagnóstico, y uno desconocido conserva el recurso completo como opaco. La familia
observada tiene palabras opacas a cero y ejemplos de offsets impares y orden no monótono. Esas
observaciones no se transforman en prohibiciones universales. Agrupar destinos iguales y acotar
cada intervalo por el menor offset estrictamente mayor o por el final de la vista.
[Cabecera, falsos positivos y comparación](13_message_resource_specification.md)

**MSG-02 — Representación opaca.** UTF-16BE es la interpretación de trabajo para unidades
ordinarias. Distinguir terminador `0000`, escape `ffff` seguido de código, parámetros cuando
estén documentados y bytes desconocidos. Leer dentro de un intervalo fijado por offsets, sin
buscar terminación fuera de su cota ni forzar alineación par absoluta. Preservar unidades y
bytes originales cuando aparezcan controles desconocidos, subrogados aislados u otras
interpretaciones dudosas. La ausencia de pares subrogados en la selección no demuestra que
el formato los prohíba. La anchura de `0x59` permanece abierta. El modelo de cero bytes de
parámetro hizo cerrar 136 intervalos de la selección, pero solo 12 cerraron con las anchuras
documentadas. El modelo de diagnóstico es parametrizable y no autoriza partir o descartar
bytes de un control desconocido. El reconocimiento por cabecera e índice es independiente
de la interpretación del contenido y sus glifos. Un diagnóstico de intervalo sin terminador
según la gramática aplicada se registra en la interpretación y preserva los bytes del intervalo.
El estado `invalid_candidate` se reserva para los fallos de reconocimiento estructural.
[Codificación y controles](14_character_encoding_and_controls.md)

## Frontera con IO-04 y 3DS

**ARC-03 — Extracción frente a conversión.** IO-03 conserva archivos y miembros almacenados
localmente y, cuando se solicite y sea válido, bytes LZSS descodificados con identidad separada.
Produce inventario y metadatos para IO-04. IO-04 investigará conversiones, fuentes, glifos,
traducciones y formatos de ejecución para modelos, texturas, animaciones y audio. Las decisiones
de representación de esta fase son de intercambio de PC, sin fijar aquellos formatos.
El núcleo de consola solo incorporará componentes justificados por su uso y presupuesto.
ORIGINAL y ENHANCED comparten lógica y separan sus opciones de presentación. Memoria y
rendimiento deben verificarse en Old 3DS y New 3DS físicas. Las herramientas de PC que no
cambian el ejecutable 3DS se validan en PC.
[Alcance de la emulación](../audit/08_emulator_validation.md) · [Política de recursos](../ASSETS_POLICY.md) ·
[Procedencia y licencias](../legal/LICENSING_ANALYSIS.md)
