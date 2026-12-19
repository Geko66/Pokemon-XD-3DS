# 19 — Plan de implementación de IO-03 y trazabilidad

IO-02.5 entrega la especificación. La aprobación de cada subhito y de los ensayos con
material comercial corresponde al director y al propietario en su alcance respectivo.
Los archivos de este plan son previsiones. Los contratos dependen de la
[arquitectura](16_extractor_architecture.md), [seguridad y pruebas](17_extractor_validation_and_security.md)
y [CLI y manifiesto](18_extractor_cli_and_manifest.md).

## División propuesta

La secuencia consta de nueve subhitos. IO-03.7-A integra la CLI de lectura y el manifiesto.
IO-03.7-B habilita la extracción local después de verificar las garantías de escritura en
ambos hosts. Cada subhito entrega una interfaz utilizable por el siguiente y pruebas sintéticas
propias. Los módulos de lectura se prueban con vistas inventadas antes de integrarlos con la CLI.

| Subhito | Objetivo, dependencias y alcance | Interfaz, archivos previstos y entregables | Aceptación y pruebas | Riesgos, bloqueo y exclusiones |
|---|---|---|---|---|
| IO-03.1 | Preparar PC, compilación C11/CMake, presupuesto, fuente posicionada y adaptador IO-01. Depende de IO-01, autorización específica y comprobación previa del entorno de ambos hosts. | `tools/extractor/CMakeLists.txt`, `src/io`, `src/session`, `tests/io`. Contratos de apertura, estabilidad, tamaño y lectura exacta, más dobles de pruebas. | T-ARC-01, T-READ-01 y T-READ-02. Offset de 64 bits, destino intacto en fallo, concurrencia de fuente con los estados definidos y compilación Windows/Linux. | Bloquean incompatibilidades de IO-01, la cadena de herramientas incompleta o una garantía de lectura insuficiente para el alcance prometido. Quedan fuera formatos, escritura y cambios al núcleo de consola. |
| IO-03.2 | Entregar vistas lógicas ISO y CISO, con cobertura y metadatos NKit. Depende de IO-03.1. | `tools/extractor/src/io/xd_disc*.c` y `tools/extractor/tests/io/test_disc*.c`. Vista lógica, traducción física y reporte de sufijo. Las rutas permiten usar el lanzador aislado aprobado sin cambios. | T-READ-02, T-CISO-01 y T-NKIT-01. Cruces de bloque, omitidos, truncamientos, capacidad distinta del disco efectivo y sufijo opaco sin interferencias. | El llamante aporta el tamaño efectivo de CISO. Quedan fuera restauración NKit, Wii y otras variantes CISO. |
| IO-03.3 | Identificar GameCube y enumerar la FST por índice y padre. Depende de IO-03.2 e IO-01. | `src/io/xd_gamecube.c`, `src/io/xd_fst.c`, `tests/io/test_gamecube*.c`. Las rutas de código y pruebas están incluidas en la lista del lanzador aislado. | T-FST-01, T-FST-02 y T-REG-01. Padres y finales válidos, nombres en bytes, rangos, solapes y revisiones distinguidas. | Bloquean cotas dudosas o asignación de región/revisión ambigua para extracción. La enumeración no escribe rutas y el DOL no se usa para matching en este subhito. [Implementación](20_gamecube_fst_implementation.md) |
| IO-03.4 | Reconocer FSYS, descriptores, bloque final, cobertura y estado de compresión. Depende del cierre de IO-03.3 y M1-CI.2. | `include/xd_fsys.h`, `src/io/xd_fsys.c` y `tests/io`. Rutas incluidas en el lanzador aislado. Enumeración de miembros y vistas con metadatos preservados. | T-FSYS-01 a T-FSYS-03. 0 miembros válido, nombres repetidos preservados, conteos separados de positivos y vacíos en el límite. Alineación observada sin uso como rechazo general. | Bloquea confundir metadatos con miembros o una definición ambigua del límite de datos. Quedan fuera descompresión y clasificación semántica. Variantes opacas y contenedores rechazados se pueden conservar por FST. [Implementación](21_fsys_reader_implementation.md) |
| IO-03.5 | Implementar el dialecto experimental LZSS con validación estricta. Depende de IO-03.4 para el rango y los tamaños. | `xd_extractor_lzss` en `tools/extractor`. Estado de descodificación, contadores y sumidero provisional independiente del sistema de archivos. [Implementación](22_lzss_decoder_implementation.md). | T-LZ-01 y T-LZ-02. Toda la cola inicial de 18 celdas cubierta, solapes, avances circulares, truncamientos, exactitud de consumo y salida, y cuotas. | Bloquean discrepancias del contrato estricto o salida aceptada en fallo. La equivalencia con la inicialización nativa permanece abierta. Se excluyen encoder y modos de producción tolerantes. |
| IO-03.6 | Reconocer tablas en vistas válidas, delimitar mensajes y conservar control y datos opacos. Depende de IO-03.4 y de IO-03.5 para miembros comprimidos. | `src/messages` y `tests/messages`. Resultado estructural, marcadores, IDs, offsets, rangos y diagnósticos. | T-MSG-01, T-MSG-02 y T-REG-01. Los cuatro patrones de falso positivo quedan no identificados, se preservan marcadores desconocidos y el contenido permanece reversible. | Bloquean pérdida de bytes o dependencia de la semántica para delimitar. La anchura de 0x59 y los glifos siguen abiertos. Quedan fuera traducciones, renderer y lectura de glifos. |
| IO-03.7-A | Integrar CLI, inspección, listado, validación y manifiestos de solo lectura. Depende de IO-03.1–IO-03.6, del esquema normativo aprobado y de la aprobación del proveedor SHA-256. | `src/cli`, `src/manifest`, adaptador de hash de PC, `tests/cli_read`. Entrada posicional, sumidero de descarte, manifiesto y diagnósticos solicitados por stdout/stderr. | T-CLI-01, T-HASH-01 y T-MAN-01. Códigos exhaustivos, identidad y compatibilidad separadas, salida canónica byte a byte y ausencia de escrituras de payloads. | Bloquean falta de contrato normativo, proveedor sin verificar o divergencia de salida. Se excluyen destino de extracción, transacción y operaciones de escritura de recursos. |
| IO-03.7-B | Habilitar extracción segura, escritura, confinamiento y publicación local. Depende de IO-03.7-A y reutiliza su esquema, proveedor y validaciones. | `src/extract`, adaptadores de destino `src/host` y `tests/cli_extract`. Plan, escritor por handle, transacción y recuperación, y manifiesto final integrado. | T-SEC-01 a T-SEC-04 y T-CLI-02. Crear únicamente en destinos autorizados, sin reemplazo, con abortos y recuperación controlada y resultados coherentes ante fallos de publicación. | Bloquean primitivas inseguras, cambios concurrentes mal manejados o salida incompleta publicada. Quedan fuera red, conversión y empaquetado para consola. |
| IO-03.8 | Validar la integración multirregional. Depende de IO-03.7-A y IO-03.7-B. | `tests/regional` con perfiles sintéticos y guías de auditoría local. Matriz de resultados, versiones, hashes de pruebas sintéticas e incidencias. Evidencia con imágenes autorizadas solo en coordinación privada. | T-INTEGRAL-01 y T-QA-01. Equivalencia de vistas sintéticas y compatibilidad diferenciada por edición. Contrastar, si se autoriza, resultados con los registros históricos sin confundir coincidencia de IDs con equivalencia semántica. | Bloquean discrepancias estructurales entre implementaciones o ejecutar ensayos comerciales fuera de alcance. Toda comprobación comercial requiere autorización específica previa. La parte sintética puede avanzar sola. Quedan fuera la equivalencia del juego y las pruebas físicas de 3DS. |

## Condiciones de entrada y SHA-256

**IO-03.1.** El director cerró la preparación del entorno tras la reauditoría
independiente PASS. Windows usa CMake y CTest de Kitware, la instancia estable de
VS 2022 con MSVC o clang-cl y Ninja para clang-cl. Linux usa CMake, CTest y Unix
Makefiles con GCC o Clang. Se verifican Debug y Release, UBSan con clang-cl, y ASan
y UBSan con GCC y Clang. Las pruebas de permisos y leases en Linux se ejecutan sin
privilegios sobre ext4.

La implementación incluye el adaptador a IO-01, las ventanas acotadas y las pruebas
sintéticas aplicables de T-ARC-01 y T-READ-01. T-READ-02 se cubre en sus rangos de
representación y la lectura física de archivos dispersos. El director cerró
IO-03.1 tras su verificación final. IO-03.2 aporta la equivalencia de las vistas
sintéticas ISO y CISO. La lease de lectura conserva su
clasificación candidata. [Compilación y pruebas de PC](../BUILDING.md#7-lector-posicionado-de-pc-io-031) ·
[Perfiles de IO-03.1](17_extractor_validation_and_security.md#perfiles-de-io-031-read-01)

**IO-03.3 e informativo I-01.** Justificar el tamaño lógico efectivo que la capa
GameCube entrega a CISO, con evidencia de identidad y extensión independiente
de los metadatos declarados por NKit. La referencia nominal para una imagen
GameCube convencional completa es 1.459.978.240 bytes (`0x57058000`). Con
bloques de 2 MiB, son 696 bloques completos y un último bloque parcial de
360.448 bytes, que requieren 697 posiciones lógicas del mapa. Esta referencia
se aplica al perfil convencional completo. El backend CISO sigue usando el
tamaño efectivo que proporciona el llamante. La implementación de IO-03.3
exige el último bloque almacenado y metadatos cubiertos, y comprueba la firma
GameCube y los rangos estructurales. La cola física de 1.736.704 bytes del
último bloque redondeado queda fuera de la vista.
[Disco GameCube](01_gamecube_disc.md) · [Contenedor CISO](02_ciso_container.md) ·
[Comparación regional](03_regional_disc_comparison.md)

**IO-03.4 — Cerrado por decisión del director técnico, tras auditoría funcional, verificación cruzada, publicación y auditoría independiente de CI satisfactorias.**
El commit definitivo del lector FSYS es `244848dc6b81a77ee25eac87804ee885f2021dcb`,
publicado en `main`. La auditoría obtuvo cero discrepancias con su oráculo independiente
en 11.019 contenedores sintéticos y verificó 946 escenarios de fallo. Pasaron cinco
configuraciones locales de Windows y 16 ejecuciones en Linux aislado. Los sanitizadores
no detectaron errores.

La CI pública del extractor aprobó diez configuraciones y contabilizó 176 pruebas
CTest. Hubo 170 superadas, cero fallidas y seis omisiones justificadas de
`source.linux_foreign`. Las 60 ejecuciones de pruebas FSYS pasaron. La CI histórica
superó las 273 comprobaciones del núcleo y compiló para Nintendo 3DS. La validación
física sigue pendiente. El DCO histórico comprobó 22 commits, con 21 conformes,
una excepción autorizada y cero incumplimientos. El job DCO remoto quedó **SKIPPED**
por evento `push`.
[Extractor 49096478755](https://github.com/Geko66/Pokemon-XD-3DS/actions/runs/49096478755) ·
[CI histórica 49096478612](https://github.com/Geko66/Pokemon-XD-3DS/actions/runs/49096478612)

| Hallazgo | Decisión y seguimiento |
|---|---|
| LOW-01, rechazo completo | Resuelto documentalmente con la política estricta [FSYS-04](16_extractor_architecture.md#contenedores-fsys). |
| LOW-02, diagnóstico poco preciso | Antes de implementar IO-03.7-A se definirán diagnósticos detallados de causa, miembro y offset cuando sean aplicables. |
| LOW-03, cobertura de regresión | Antes de IO-03.7-A se incorporará una [regresión específica de la comprobación final de la fuente](21_fsys_reader_implementation.md#auditoría-y-deuda-técnica). Se mantienen las pruebas con sanitizadores. ASan con LeakSanitizer detectó la fuga sembrada. La mutación del límite de nombres carece de efecto observable. |

El director ratificó las fases y condiciones de los siete hallazgos informativos
de IO-03.4. Las entradas de IO-03.3 citadas más abajo conservan su numeración propia.

| Hallazgo | Fase o condición |
|---|---|
| INFO-1, coste lineal por miembro de las revalidaciones heredadas | Medir el rendimiento en IO-03.7-A antes de optimizar. Preservar las garantías de revalidación. |
| INFO-2, vida útil de la vista | Desde IO-03.5, cada consumidor debe respetar el contrato de vida útil y mantener el disco asociado a la misma fuente. |
| INFO-3, rechazo de metadatos en huecos virtuales de CISO | Validar en IO-03.8 con imágenes autorizadas. Se conserva la política defensiva hasta entonces. |
| INFO-4, bloque final con relleno no nulo sin acceso a metadatos | Validar en IO-03.8 con imágenes autorizadas. Se conserva la política defensiva hasta entonces. |
| INFO-5, fallo y corrección durante el desarrollo inicial | Cerrado, con evidencias conservadas. |
| INFO-6, errores de las herramientas de la auditoría | Cerrado, con evidencias conservadas. |
| INFO-7, aislamiento y estabilidad | Evaluar y resolver por separado `AF_VSOCK` y la estabilidad de la fuente antes de procesar entradas comerciales o potencialmente hostiles. La lease conserva carácter de candidata. La inmutabilidad exige garantías adicionales. |

La aceptación de los 7.654 contenedores conocidos es una predicción calculada
sobre metadatos históricos. Su validación real corresponde a IO-03.8 con
autorización específica.

**IO-03.5 — Cerrado por decisión del director técnico, tras auditoría funcional independiente, resolución de los cuatro hallazgos LOW, verificación cruzada, publicación y auditoría independiente de CI satisfactorias.**
La implementación del extractor para PC se publicó por fast-forward en `main`
en el commit `4ffe1ae2ee81c969288c17a665889d92b6061e9a`, cuyo padre único es
`7e16b394c04f530afa2959aa9f9d267a9178f51c`. La auditoría funcional, la
verificación independiente de R1 y la auditoría independiente de publicación y CI
obtuvieron PASS. L35-1 a L35-4 quedaron resueltos mediante el contrato de
descarte lógico, el contrato de identidad del disco, la regresión de múltiples
ventanas y la corrección del indicador del ROADMAP. El alcance se conserva en
[la implementación y su evidencia de pruebas](22_lzss_decoder_implementation.md#auditoría-y-seguimiento).

Para ese commit, la CI del extractor aprobó 10 de 10 configuraciones. De 226 pruebas
CTest, 220 se superaron, 0 fallaron y 6 de `source.linux_foreign` se omitieron
porque el runner no proporciona un archivo sintético legible con otro propietario.
Se superaron las 50 ejecuciones de los cinco objetivos LZSS. Los diez jobs ejecutaron
los dos recorridos de R1 y los jobs combinados de GCC y Clang ejecutaron ASan y UBSan
sin diagnósticos. La CI histórica superó el aislamiento, las 273 comprobaciones
del núcleo y la compilación del port 3DS. El DCO local e independiente dio 24
comprobados, 23 conformes, 1 excepción histórica y 0 incumplimientos. El job DCO
remoto quedó **SKIPPED** por evento `push`, pues se ejecuta en `pull_request`.
[Extractor 50499796809](https://github.com/Geko66/Pokemon-XD-3DS/actions/runs/50499796809) ·
[CI histórica 50499796830](https://github.com/Geko66/Pokemon-XD-3DS/actions/runs/50499796830)

| Hallazgo | Estado y obligación |
|---|---|
| I35-1, historial inicial a cero, incluidas las últimas 18 celdas | Abierto. Confirmar con entradas autorizadas en IO-03.8. |
| I35-2, coste de revalidar la fuente por ventana de 4 KiB | Abierto. Medir en IO-03.7-A junto con INFO-1 de IO-03.4 y mantener las garantías de revalidación. |
| I35-3, rechazo de miembros con huecos virtuales | Abierto. Contrastar la política defensiva en IO-03.8 junto con INFO-3 de IO-03.4. |
| I35-4, límite de salida por miembro superior al presupuesto global propuesto | Abierto y asignado a IO-03.6 por el director. Definir y verificar el pico acumulado de las operaciones integradas. |
| I35-5, hashes de los insumos ausentes en los primeros logs de Codex | Práctica aplicada desde R1. Registrar los hashes de los insumos de las pruebas en entregas futuras. |
| I35-6, productos de compilación en `build/`, ignorado por Git | Abierto, sin efecto en la entrega. Cualquier limpieza requiere autorización. |
| I35-7, cinco errores en el arnés de la auditoría funcional | Corregidos y documentados por Claude Code. Se conserva la propuesta de cierre, pendiente de confirmación del director. |

Para I35-4, IO-03.6 deberá definir y verificar el presupuesto global de memoria
y el pico acumulado, considerando los búferes de lectura, el historial LZSS,
la salida descomprimida, los metadatos FSYS, las estructuras del lector de
mensajes y las asignaciones temporales. La comprobación abarcará las operaciones
simultáneas, la vida útil de los búferes y la liberación de recursos ante errores.
[Presupuestos y cuotas](17_extractor_validation_and_security.md)

LOW-02 y LOW-03 de IO-03.4 conservan el plazo anterior a IO-03.7-A. La regresión
de múltiples ventanas cubre la capa LZSS. La comprobación final de fuente al
abrir el lector FSYS sigue pendiente de su propia regresión. INFO-7 mantiene
por separado la evaluación de `AF_VSOCK` y la de estabilidad de la fuente
antes de entradas comerciales u hostiles. ENV-02 sigue pendiente y no bloquea.
La validación de los recursos reales y de la compatibilidad comercial completa
corresponde a IO-03.8. La ejecución en Old y New Nintendo 3DS queda pendiente
de pruebas físicas.

**IO-03.7-B e INFO-2.** Conservar los bytes de los nombres originales y la
identidad y correspondencia de cada entrada. Generar los destinos por índice,
resolver sus colisiones según las reglas del host y evitar sobrescrituras.
La FST mantiene los duplicados exactos y deja para esta fase las equivalencias
por mayúsculas, normalización, puntos finales y demás reglas del destino.

**IO-03.8 e INFO-1.** Con autorización específica del director, validar en
GXXP01, GXXE01 y GXXJ01 que los rangos positivos de archivos respetan los
metadatos protegidos y que la última ranura CISO está almacenada en el perfil
GameCube soportado. Son políticas defensivas aceptadas provisionalmente.
Investigar cualquier rechazo de una imagen legítima antes de flexibilizarlas.
Antes de usar entradas comerciales o potencialmente hostiles en el entorno
aislado, sigue pendiente evaluar una restricción de `AF_VSOCK`. Comprobar
también en las tres ediciones las políticas estrictas del lector FSYS.
[Políticas del lector](20_gamecube_fst_implementation.md#perfil-convencional-e-i-01) ·
[Políticas FSYS](16_extractor_architecture.md#contenedores-fsys)

**IO-03.7-A.** Además de aprobar el proveedor, cerrar el esquema normativo privado y público
antes de empezar el serializador, con vectores y verificación byte a byte. Antes de implementar
el subhito, resolver los diagnósticos FSYS de LOW-02 e incorporar la regresión de LOW-03.
[Condición del esquema](18_extractor_cli_and_manifest.md#borrador-de-esquema-privado-v1-man-01)

**HASH-01 — Proveedor de SHA-256.** Evaluación documental de dos bibliotecas mantenidas para
Windows y Linux. Ambas permiten alimentar buffers sucesivos y finalizar en 32 bytes. Su licencia
debe verificarse para la versión distribuida y conservarse en los avisos correspondientes.

| Alternativa | Licencia, integración y coste |
|---|---|
| Recomendada: OpenSSL 3.x, rama LTS con soporte vigente, API EVP y sólo `libcrypto` | Licencia Apache-2.0 en OpenSSL 3.x. Interfaz incremental estable y detección en CMake mediante `OpenSSL::Crypto`. Se necesita un paquete de desarrollo de la arquitectura y ABI elegidas en ambos hosts y decidir su distribución. La CLI enlazará sólo el componente criptográfico y usará SHA-256 sobre buffers locales. |
| Alternativa: módulo SHA-256 de una rama LTS de Mbed TLS con soporte vigente | La edición 3.6 evaluada ofrece API incremental y licencia dual por defecto, con opción Apache-2.0. Puede limitar la configuración al componente criptográfico, a cambio de mantener su configuración, origen y paquetes para ambos hosts. Verificar API y licencia de la rama elegida al aprobarla. |

Se recomienda EVP por su integración estándar en CMake y por separar el proveedor de los lectores
binarios. Antes del primer subhito que calcule SHA-256, previsto en IO-03.7-A, es obligatorio aprobar
versión, mantenimiento, procedencia, licencia, modalidad de enlace y disponibilidad en Windows y Linux.
Registrar la decisión y los avisos de terceros que procedan. Validar T-HASH-01 con vectores conocidos
y alimentaciones incrementales. La misma entrada debe producir el mismo digest y serialización en
ambos hosts. Un fallo del proveedor invalida el hash y bloquea la operación requerida. Este hito
documental no incorpora bibliotecas ni código externo. Una implementación criptográfica propia
requeriría justificación técnica y autorización.
[OpenSSL EVP](https://docs.openssl.org/3.5/man3/EVP_DigestInit/) ·
[Licencia OpenSSL](https://www.openssl-library.org/source/license/) ·
[Soporte OpenSSL](https://www.openssl-library.org/policies/releasestrat/) ·
[CMake FindOpenSSL](https://cmake.org/cmake/help/latest/module/FindOpenSSL.html) ·
[API SHA-256 de Mbed TLS 3.6](https://github.com/Mbed-TLS/mbedtls/blob/mbedtls-3.6.7/include/mbedtls/sha256.h) ·
[Licencia de Mbed TLS](https://github.com/Mbed-TLS/mbedtls#licensing) ·
[Versiones de Mbed TLS](https://github.com/Mbed-TLS/mbedtls/releases) ·
[Vectores SHA de NIST](https://csrc.nist.gov/projects/cryptographic-algorithm-validation-program/secure-hashing) ·
[RFC 6234](https://datatracker.ietf.org/doc/html/rfc6234)

**PLAN-01 — Validación integral.** Antes de autorizar una ejecución con una imagen real,
registrar edición y revisión, origen autorizado, alcance (imagen, miembros, lecturas y outputs),
herramienta, límites, privacidad y criterio de aceptación. Comparar únicamente magnitudes de
alcance equivalente con las evidencias de IO-02.1–C. Conservar clase de identidad, validación
y resultado, sin convertir un hash coincidente en prueba de semántica. Ausencia de una copia
autorizada aplaza esa parte. Ningún fixture comercial entra en Git. La validación en PC
cubre este extractor. M2-EMU.1 describe el prototipo en Lime3DS y no aporta una medida física.
[Verificación del prototipo](../audit/08_emulator_validation.md) · [Política de recursos](../ASSETS_POLICY.md)

**T-INTEGRAL-01.** Construir tres discos inventados con identidades regionales diferenciadas,
FST, FSYS y mensajes sintéticos. Empaquetar cada vista en ISO y en una CISO sintética con
omisiones solo fuera de los rangos requeridos. Mantener un caso de revisión no admitida y
un caso de bloque omitido dentro del rango de un miembro. El exportado de representaciones
almacenadas y derivadas de la misma vista debe coincidir entre backends en rangos y hashes de
recursos verificables. Identidad de contenedor físico, mapa de cobertura y metadatos de
empaquetado permanecen distintos. Los casos no compatibles no se publican como completos.
Comparar esto en Windows y Linux con los perfiles de compilador de QA-01.

## Trazabilidad

Los IDs de las pruebas están definidos en [17](17_extractor_validation_and_security.md#casos-sintéticos)
y en el caso integral anterior. Las evidencias de formato son documentación de estudios ya
cerrados. Las decisiones propuestas de seguridad, CLI y reproducibilidad llevan como evidencia
sus restricciones de procedencia o las garantías del host y se verifican por pruebas futuras.

| Requisito | Evidencia histórica o fundamento | Módulo responsable | Prueba prevista |
|---|---|---|---|
| ARC-01 | IO-01, [compilación y núcleo portable](../BUILDING.md#6-lector-binario-portable) y separación del core | CMake y bibliotecas de PC | T-ARC-01 |
| ARC-02 | [Contrato de vida, tamaños y copia de IO-01](../../source/core/xd_binary_reader.h) | Sesión, I/O y vistas | T-ARC-01, T-READ-01 |
| ARC-03 | [Política de recursos](../ASSETS_POLICY.md) y [alcance de emulación](../audit/08_emulator_validation.md) | Salida, manifiesto y frontera IO-04 | T-ARC-02 |
| READ-01 | [E/S acotada de IO-02.1](02_ciso_container.md#traducción-y-guardas) y [contrato de estabilidad de fuente](17_extractor_validation_and_security.md#estabilidad-de-la-fuente-read-01) | Apertura, lectura y cotejo de identidad Windows/Linux en IO-03.1 | T-READ-01, incluidos sustitución, modificación, garantía insuficiente y revalidación; T-READ-02 |
| READ-02 | [Imagen lógica GameCube](01_gamecube_disc.md) | Vista ISO | T-READ-02, T-INTEGRAL-01 |
| READ-03 | [Mapa CISO y fronteras](02_ciso_container.md#traducción-y-guardas) | Vista CISO | T-CISO-01 |
| READ-04 | [Sufijo NKit observado](02_ciso_container.md#metadatos-nkit-v2-observados) | Metadatos de vista CISO | T-NKIT-01 |
| DISC-01 | [Cabecera GameCube](01_gamecube_disc.md#estructura-y-cabecera) y [comparación regional](03_regional_disc_comparison.md) | Identidad GameCube | T-FST-01, T-REG-01 |
| FST-01 | [Jerarquía preorden](01_gamecube_disc.md#fst) y [manifiestos IO-02.2](04_file_inventory.md) | Recorrido FST | T-FST-01 |
| FST-02 | [Rangos y observaciones de FST](01_gamecube_disc.md#validación-conceptual) | Validación FST y cobertura | T-FST-02 |
| REG-01 | [Regiones y evidencia lingüística](09_regional_language_research.md), [requisitos de idiomas](15_language_system_requirements.md), [regla 8](../../CLAUDE.md) | Identidad regional, catálogo y manifiesto | T-REG-01, T-INTEGRAL-01 |
| FSYS-01 | [Cabecera, tabla y descriptores](06_fsys_container.md) | Lector FSYS | T-FSYS-01 |
| FSYS-02 | IO-02.3-FINAL, I-R1-01, [rangos y bloque final](06_fsys_container.md#validación-y-límites) y [recuentos R1](08_fsys_member_inventory.md#clasificación-y-anomalías) | Rango de datos FSYS y estadísticas | T-FSYS-02 |
| FSYS-03 | [Cabecera de miembro y banderas](07_fsys_compression_research.md), [confianza de clasificación](05_resource_classification.md) | Descriptores y detección de compresión | T-FSYS-03 |
| FSYS-04 | Decisión del director sobre LOW-01 de la auditoría de IO-03.4 | Lector FSYS | T-FSYS-01, T-FSYS-02, T-FSYS-03 |
| LZ-01 | [Tokens de IO-02.4-B](11_lzss_algorithm_specification.md) y [contraste de historial de IO-02.4-C](14_character_encoding_and_controls.md#contraste-del-historial-lzss) | Descodificador LZSS | T-LZ-01 |
| LZ-02 | [Resultados exactos y límites](12_lzss_experimental_validation.md) y [terminación](11_lzss_algorithm_specification.md#terminación-y-políticas-defensivas) | Descodificador y sumidero provisional | T-LZ-02 |
| MSG-01 | [Índice y cuatro falsos positivos](13_message_resource_specification.md#cabecera-e-índice-de-la-selección-inicial) | Reconocimiento estructural | T-MSG-01 |
| MSG-02 | [Controles, UTF-16BE e incertidumbre de 0x59](14_character_encoding_and_controls.md) | Metadatos de mensajes y campos opacos | T-MSG-02 |
| SEC-01 | [Guardas de nombres FST](01_gamecube_disc.md#validación-conceptual) | Plan y nombres de salida | T-SEC-01 |
| SEC-02 | [Garantías de host](17_extractor_validation_and_security.md#nombres-y-destinos) | Adaptadores de destino Windows/Linux | T-SEC-02 |
| SEC-03 | [Política local de recursos](../ASSETS_POLICY.md) y operación de host sin reemplazo | Transacción y recuperación | T-SEC-03 |
| SEC-04 | [Límites de FST](01_gamecube_disc.md#validación-conceptual) y de [ensayo LZSS](12_lzss_experimental_validation.md) | Presupuesto de sesión y de salida | T-SEC-04 |
| ERR-01 | [Guardas experimentales](11_lzss_algorithm_specification.md#terminación-y-políticas-defensivas) y [distinción de desconocidos](15_language_system_requirements.md) | Diagnósticos tipados por módulo | T-CISO-01, T-LZ-02, T-SEC-03, T-CLI-01 |
| QA-01 | [Pruebas actuales de IO-01](../../tests/test_core.c) y [pruebas experimentales independientes](12_lzss_experimental_validation.md#pruebas-y-auditoría) | Infraestructura y CI futura de PC | T-QA-01 |
| CLI-01 | [Extracción local y reglas de distribución](../ASSETS_POLICY.md) | CLI de lectura IO-03.7-A y escritor IO-03.7-B | T-CLI-01, T-CLI-02 |
| CLI-02 | [Correspondencia de diagnósticos y resultados](18_extractor_cli_and_manifest.md#códigos-de-salida-cli-02) | Salida CLI en IO-03.7-A y IO-03.7-B | T-CLI-01, T-CLI-02 |
| MAN-01 | [Inventario multirregional](04_file_inventory.md), [metadatos FSYS](08_fsys_member_inventory.md) y [esquema previo obligatorio](18_extractor_cli_and_manifest.md#borrador-de-esquema-privado-v1-man-01) | Serializador e identidad de artefactos en IO-03.7-A | T-MAN-01 |
| MAN-02 | [Identidad frente a hipótesis regionales](09_regional_language_research.md) y cotejos históricos de manifiestos | Serializador canónico | T-MAN-01, T-INTEGRAL-01 |
| MAN-03 | [Política de recursos y artefactos](../ASSETS_POLICY.md) | Proyección de informe público | T-MAN-01 |
| HASH-01 | [Evaluación de proveedor y vectores](#condiciones-de-entrada-y-sha-256) | Adaptador de hash en IO-03.7-A, reutilizado en IO-03.7-B | T-HASH-01 |
| PLAN-01 | [Límites de las muestras](12_lzss_experimental_validation.md#límites-y-trabajo-posterior), [procedencia](../../CLAUDE.md) y [alcance de M2-EMU.1](../audit/08_emulator_validation.md) | Validación integral y auditoría | T-INTEGRAL-01, T-QA-01 |

## Incertidumbres conservadas

La cabecera NKit no acredita el disco restaurado. La semántica de campos FSYS, rellenos y
variantes fuera de la muestra permanece abierta. Ceros es la configuración LZSS provisional
autorizada. Se preservan los controles de mensajes desconocidos y la incertidumbre de 0x59
sin retrasar el lector por offsets. Se conservan variantes regionales y los límites de las
inferencias, incluida la procedencia de las descripciones comunitarias. IO-04 queda a cargo de
las decisiones de conversión. Ninguna de estas incertidumbres requiere abrir imágenes en
IO-02.5.
