# ROADMAP — Pokémon XD: Gale of Darkness, port nativo para Nintendo 3DS

Estado: ✅ hecho y verificado · 🟡 hecho, pero falta verificarlo · 🔵 en curso · ⛔ bloqueado · ⬜ pendiente.
Regla: un hito solo se cierra con evidencias (compilación, pruebas y mediciones), según CLAUDE.md §9.

## M0 — Prototipo homebrew mínimo (completado localmente; hardware pendiente de M2-P2)

| Tarea | Estado | Evidencia |
|---|---|---|
| Auditoría técnica inicial | ✅ | `docs/audit/` |
| Compilar con devkitPro y generar `.3dsx` | ✅ | `xd3ds.3dsx` (158.324 bytes) compilado con devkitARM r68, libctru 2.7.0 y citro3d 1.7.1 vía `tools/build_wsl.sh`; sin errores ni warnings con `-Wall -Wextra` |
| Core portable con pruebas (reloj en unidades de vsync, entrada abstracta, profiler, escena de prueba) | ✅ | M0 registró 40 comprobaciones y 0 fallos con GCC en WSL. El total actual es de 273 comprobaciones y 0 fallos |
| Separación del core y la plataforma | ✅ | Solo `source/platform/3ds/` incluye `<3ds.h>` y `<citro3d.h>` |
| Arrancar en Nintendo 3DS | 🟡 | Pendiente en consola física |
| Interfaz básica (consola de depuración en la pantalla inferior) | 🟡 | Observada en Lime3DS |
| Detección de controles (botones, Circle Pad, C-stick y táctil) | 🟡 | Probada en Lime3DS con el perfil New 3DS emulado |
| Escena 3D de prueba (cubo con citro3d y prueba de carga de 1 a 64 cubos) | 🟡 | Observada en Lime3DS |
| Funcionar en Old 3DS y en New 3DS | 🟡 | Compatibilidad física pendiente |
| Rellenar la tabla de mediciones (`docs/audit/06`, §5) | ⬜ | Requiere hardware |

**Pendiente de hardware (M2-P2):** ejecutar `xd3ds.3dsx` en consolas Old 3DS y New 3DS.
Las observaciones en Lime3DS se registran en M2-EMU.1. Las tareas 🟡 de esta tabla siguen
sin verificar en hardware.

## M1 — Git, integración continua y preparación comunitaria (completado localmente)

> La CI se ejecutó correctamente sobre el commit público `48b19fa`. La sincronización posterior y
> la validación del nuevo mecanismo DCO se registran en M1-PUB.1.

| Tarea | Estado | Evidencia |
|---|---|---|
| Repositorio git y commit inicial de M0 | ✅ | Rama `main`, commit `920e2db`: 32 ficheros de texto revisados, sin binarios, recursos ni credenciales |
| `.gitignore` y `.gitattributes` completos (imágenes de disco, extraídos, partidas, secretos, salidas; LF) | ✅ | Ficheros en la raíz |
| Comprobación del aislamiento del core | ✅ | `tools/check_core_isolation.sh`: pasa en el código actual y detecta 2 violaciones inyectadas en una copia temporal (salida 1, anotaciones `::error`) |
| Workflow de GitHub Actions (aislamiento, pruebas en PC, compilación devkitARM, artefacto) | ✅ | En el push del commit público `48b19fa`, GitHub Actions completó el aislamiento, las pruebas del núcleo y la compilación 3DS con `devkitpro/devkitarm:20260610`. El job DCO se omitió en ese push |
| CONTRIBUTING.md, README, docs/BUILDING.md, docs/ASSETS_POLICY.md y plantilla de PR | ✅ | Ficheros creados o actualizados |
| Análisis de licencias | ✅ | `docs/legal/LICENSING_ANALYSIS.md` |
| Licencia MIT del código propio | ✅ | `LICENSE` y cabeceras SPDX en los ficheros propios. Las partes derivadas de devkitPro 3ds-examples (sin licencia explícita) quedan fuera de MIT y están registradas en `THIRD_PARTY_NOTICES.md` |
| Referencias de CLAUDE.md §5 | ✅ | Pokemon-XD-Decomp como principal y TeamOrre como secundaria, con las reglas 7 a 10 (no copiar, verificar el matching, documentar la procedencia, no atribuir MIT a código ajeno). **El riesgo de procedencia sigue abierto** |
| DCO | ✅ | `DCO` (texto literal 1.1), `CONTRIBUTING.md` §8, `tools/check_dco.sh` (probado en un repositorio desechable con Git Bash y Linux) y job `dco` en la CI para pull requests |
| Commit de M1 | ✅ | `93d79a1`, firmado con DCO (`Signed-off-by`) |
| Saneamiento de estado documental y `.gitignore` para M2 (M1.1) | ✅ | Commit M1.1 |
| Primer run en verde de la CI en GitHub | ✅ | [Run 48066233133](https://github.com/Geko66/Pokemon-XD-3DS/actions/runs/48066233133) del estado público anterior a M1-PUB.1 |
| devkitPro 3ds-examples sin licencia explícita | ⬜ | Pedir confirmación a devkitPro o reescribir esas partes |

- ✅ **M1-PUB.1 — Sincronización pública y DCO.** Cerrado formalmente tras la verificación final
  independiente **PASS** del commit `3c696b262bc15e7feb1dc60c085881399f26040d`.
  L-M1-01 resuelto con la guía de corrección de firmas en
  [CONTRIBUTING.md §8](CONTRIBUTING.md#8-firma-de-origen-dco). `main` se sincronizó por fast-forward
  con el commit público `48b19fa800c5de8f4a60f88841e783c11d814f79`, con el mismo árbol que el último
  commit técnico. El nuevo control DCO, validado en local, comprueba los merges y registra la excepción
  histórica individual de `b54359a54c4b4faab36d5a962864b7c2720836ea`. Su ejecución real en GitHub
  Actions sigue pendiente.

## M2 — En curso

| Sub-fase | Estado | Alcance / evidencia |
|---|---|---|
| M2-P0 — Verificación documental y build reproducible | ✅ Cerrado localmente | Build desde cero reproducible: dos compilaciones limpias dan el mismo `xd3ds.3dsx` (158.324 bytes, SHA-256 `d9700f9f2f302bfae3f4f2eb0aa3e68d45a36542011fa53d22cc0e4033c0c40c`). Tests 40/40. Cabecera 3DSX verificada. Aislamiento del core verificado. CI configurada, no ejecutada |
| M2-P1 — Preparación de despliegue y plantilla de evidencias | ✅ Cerrado técnicamente | Cierre formal por decisión del director técnico. [Procedimiento de despliegue](docs/M2_DEPLOYMENT.md) y [plantilla de captura](docs/audit/07_plantilla_evidencias_M2.md) preparadas. La ejecución en hardware queda en M2-P2 |
| M2-P1.1 — Saneamiento técnico del profiler y documentación | ✅ Completado técnicamente | devkitARM r68. Core 40/40 en ejecución normal y con ASan/UBSan. Segunda auditoría y verificación final independientes PASS. Aprobación del director técnico con N-01 ratificado. Validación física pendiente. [Binario de referencia](docs/M2_DEPLOYMENT.md#binarios-de-referencia) |
| M2-EMU.1 — Validación funcional en Lime3DS | ✅ Cerrado formalmente | Verificación final independiente **PASS** del commit `f41d701b63bcd378bf086d9448cac2f1060113b3` y cierre autorizado por el director técnico. Codex y Claude completaron 12/12 casos en New 3DS emulado. Arranque y cierre comprobados también en Old 3DS emulado. L-EMU-01 resuelto documentalmente con una comprobación de memoria pendiente en hardware. [Evidencia funcional](docs/audit/08_emulator_validation.md) |
| M2-P2 — Validación del prototipo en hardware | ⛔ Bloqueado por hardware | Ejecutar el prototipo en Old 3DS y New 3DS y comprobar arranque, interfaz, controles, escena 3D, estabilidad, cierre y coherencia de las consultas de memoria de la región de aplicación. [L-EMU-01](docs/audit/08_emulator_validation.md#memoria-de-aplicación-l-emu-01) |
| M2-P3 — Registro de mediciones y evidencias | ⛔ Bloqueado por hardware | Registrar las lecturas, condiciones y evidencias por consola y sesión en copias de `docs/audit/07_plantilla_evidencias_M2.md` |
| M2-P4 — Cierre documental de M2 | ⬜ Pendiente | Consolidar los resultados de M2-P3 en `docs/audit/06_presupuesto_memoria_grafico.md` §5, actualizar los riesgos y decidir el siguiente hito |

Trabajo de implementación de M2 que puede avanzar en paralelo a las pruebas físicas. La validación final
en consola sigue pendiente donde corresponda.

- ✅ **IO-01 — Lector binario portable en memoria.** Completado técnicamente y aprobado por el director
  técnico. Auditoría técnica y documental **PASS**, con 273 comprobaciones del proyecto y 2.336.042
  comprobaciones independientes sin fallos. El lector está compilado y probado en PC. La compilación para
  Nintendo 3DS genera el objeto del lector, cuyas funciones se descartan del ejecutable hasta que tenga
  un consumidor. La validación en un host big-endian sigue pendiente.
  Prueba física pendiente en Old 3DS y New 3DS con posiciones pares e impares, ambos órdenes de bytes,
  enteros de 8, 16, 32 y 64 bits, buffers truncados y conservación del cursor y de las salidas ante fallos.
  [Contrato y compilación](docs/BUILDING.md#6-lector-binario-portable) ·
  [Prueba futura en consola](docs/M2_DEPLOYMENT.md#prueba-futura-del-lector-binario-io-01)
- ✅ **IO-02.1 — Disco GameCube, CISO y metadatos NKit.** Cerrado formalmente por el director técnico
  tras la verificación final independiente **PASS** del commit `1f139b5`. L-R1-01 quedó corregido en
  la regla 8 de `CLAUDE.md`.
  Incluye la investigación de la cabecera GameCube, las especificaciones FST y CISO, la
  identificación de NKit v2 y la comparación preliminar de Europa, Estados Unidos y Japón.
  [Disco y FST](docs/formats/01_gamecube_disc.md) · [CISO](docs/formats/02_ciso_container.md) ·
  [Comparación regional](docs/formats/03_regional_disc_comparison.md)
  La revisión 122714 de WiiBrew fue inaccesible al auditor y no se localizó ficha oficial de Redump.
  Siguen pendientes la restauración NKit y la comprobación de sus hashes declarados, la integridad
  completa de los recursos, el matching del decomp, los idiomas efectivos (IO-02.4) y las pruebas
  físicas en Old 3DS y New 3DS (M2-P2).
- ✅ **IO-02.2 — Inventario y clasificación de archivos.** Cerrado formalmente por el director técnico
  tras la verificación final independiente **PASS** del commit `115b7f4`. Inventario FST, cotejo por ruta y
  contenido y clasificación preliminar de 7.710 archivos de `GXXP01`, `GXXE01` y `GXXJ01`. Auditoría
  independiente **PASS** con reproducción de todos los SHA-256 individuales. L-01 y L-02 corregidos.
  Los manifiestos quedan en coordinación privada. FSYS supera el 99 % del volumen agregado de archivos
  en cada región y tiene prioridad en IO-02.3. Su estructura interna, la compresión, los formatos de
  sus miembros y sus costes en 3DS siguen por estudiar. Los formatos desconocidos, la clasificación
  funcional inferida y los idiomas efectivos requieren más evidencia.
  [Inventario comparado](docs/formats/04_file_inventory.md) ·
  [Clasificación y prioridades](docs/formats/05_resource_classification.md)
- ✅ **IO-02.3 — Estructura de FSYS y metadatos de compresión.** Cerrado formalmente por el director
  técnico tras la verificación final independiente PASS del commit `3c99c9d`. Auditoría inicial
  PASS y reauditoría R1 PASS. El inventario estructural cubre 7.654 contenedores y 25.780
  miembros de las tres regiones. R1 resolvió L-01 y L-02 al validar el bloque final de `0x20` bytes
  y reclasificar 749 miembros como Inferido. Se documentó la alineación observada de 32 bytes y el
  campo `0x1c` sigue identificado como desconocido. Se validaron las cabeceras LZSS.
  Quedan pendientes la validación del flujo por descompresión, la interpretación de recursos y las
  pruebas físicas. Los nombres y manifiestos completos permanecen en coordinación privada.
  [Estructura FSYS](docs/formats/06_fsys_container.md) ·
  [Compresión](docs/formats/07_fsys_compression_research.md) ·
  [Inventario de miembros](docs/formats/08_fsys_member_inventory.md)
- ✅ **IO-02.4-A — Investigación regional y candidatos lingüísticos.** Cerrado formalmente por el
  director técnico tras la verificación final independiente PASS del commit técnico
  `78d99211cd1ad1722912355035bc8844748b43a1`. Auditoría inicial PASS y reauditoría R1 PASS.
  L-01 y L-02 resueltos.
  Se completó el cotejo regional de FST y FSYS dentro del alcance autorizado, con 2.449
  candidatos lingüísticos y una selección experimental de 17 muestras. En ese cierre quedaron
  por verificar el número exacto de flujos LZSS distintos, los recursos lingüísticos internos
  y la selección en ejecución.
  [Regiones e idiomas](docs/formats/09_regional_language_research.md) ·
  [Candidatos y plan de validación](docs/formats/10_language_resource_candidates.md)
- ✅ **IO-02.4-B — Validación experimental de LZSS.** Cerrado formalmente tras la verificación
  final independiente **PASS** del commit `fccdb7fdcbe0d50c5b69cdad103fdfd792334f6f`.
  La consolidación recoge tres mejoras documentales sobre historial inicial, acceso a la fuente
  de StarsMmd e identidad de flujos.
  Las 17 muestras produjeron la longitud declarada, con consumo completo y cero sobrantes.
  El cotejo byte a byte determinó 11 flujos comprimidos distintos y 11 salidas distintas.
  Se mantiene provisionalmente la hipótesis de historial inicial a cero. 35 fixtures sintéticos
  y 2.048 entradas malformadas verificados en PC. [Especificación](docs/formats/11_lzss_algorithm_specification.md) ·
  [Validación](docs/formats/12_lzss_experimental_validation.md)
- ✅ **IO-02.4-C — Recursos lingüísticos y codificaciones.** Cerrado formalmente por el director
  técnico tras la verificación final independiente **PASS** del commit `1f4950227d381e8f042ca82241b81081b3412b55`.
  La auditoría independiente incluyó EXT1, autorizado y ejecutado.
  Las 23 descompresiones fueron exactas. La selección inicial de 17 muestras aportó ocho tablas,
  tres con texto, y EXT1 añadió seis tablas con texto. En total se identificaron 14 tablas,
  nueve con texto, con 11 contenidos de tabla distintos y 136 entradas. En un mismo contenedor
  nominal, siete tablas de las tres regiones comparten la misma secuencia de 15 IDs con marcadores
  distintos. El relleno con espacios desborda el índice de las 14 tablas. Se autorizó el relleno
  a cero como configuración provisional. Quedan por verificar el historial del cargador original,
  la anchura de `0x59`, la semántica y la selección de idioma en ejecución.
  [Mensajes](docs/formats/13_message_resource_specification.md) ·
  [Codificación](docs/formats/14_character_encoding_and_controls.md) ·
  [Requisitos lingüísticos](docs/formats/15_language_system_requirements.md)
- ✅ **IO-02.5 — Especificación del extractor de PC.** Cerrado formalmente por el director
  tras la verificación final independiente **PASS**. L-01 a L-04 resueltos mediante el
  contrato de estabilidad de la fuente, los códigos de salida, la aprobación previa del esquema
  v1 y la división de IO-03.7. El plan de IO-03 tiene nueve subhitos. La aprobación del
  proveedor SHA-256 queda como condición de IO-03.7-A.
  [Arquitectura](docs/formats/16_extractor_architecture.md) ·
  [Validación y seguridad](docs/formats/17_extractor_validation_and_security.md) ·
  [CLI y manifiesto](docs/formats/18_extractor_cli_and_manifest.md) ·
  [Plan de IO-03](docs/formats/19_extractor_implementation_plan.md)
  Los cinco commits aprobados se publicaron por fast-forward desde `48b19fa` hasta
  `5f5ec42`. La CI pública registró **PASS** en aislamiento, pruebas de PC y compilación
  3DS. El DCO en GitHub quedó **SKIPPED** por ejecutarse solo en pull requests. El
  control local fue conforme. [CI pública](https://github.com/Geko66/Pokemon-XD-3DS/actions/runs/48168544221)
- ✅ **IO-03.1 — Lectura posicionada para PC.** Cerrado formalmente tras
  verificación final independiente **PASS**. Commit `02ba561d98b52e629287b414851155194ee56784`.
  Preparación del entorno cerrada.
  Se corrigió L-01 mediante revalidación en `xd_source_info`.
  Para L-02, el director ratificó `xd3ds-test` y fijó el lanzador aislado como
  obligatorio en las pruebas Linux de seguridad. L-03 queda cubierto por el
  contrato y las pruebas de las limitaciones del diagnóstico. L-F-01 queda
  documentado como limitación residual de `AF_VSOCK`. La lease Linux sigue
  siendo candidata. La garantía hasta la publicación queda pendiente de
  IO-03.7-B. [Lanzador de pruebas](docs/BUILDING.md#7-lector-posicionado-de-pc-io-031)
- ✅ **IO-03.2 — Disco lógico ISO/CISO.** Cerrado formalmente tras verificación
  final independiente **PASS**. Commit `99c84dc54a94cdc5c07afc77fecd742109d65bab`.
  La auditoría de implementación dio **PASS**
  con cero hallazgos CRITICAL, HIGH, MEDIUM o LOW y ocho informativos. La
  validación fue exclusivamente sintética. Incluye lectura directa, mapa de
  bloques, ceros virtuales y metadatos NKit declarados. Conserva el diagnóstico
  `UNVERIFIED`, la lease Linux como candidata y la limitación residual de
  `AF_VSOCK` documentada en la guía de compilación. Queda pendiente evaluar
  una restricción de `AF_VSOCK` antes de probar entradas comerciales o
  potencialmente hostiles.
  [Contrato de disco lógico](docs/formats/16_extractor_architecture.md#interfaz-de-io-032)
- ✅ **Publicación conjunta de IO-03.1 e IO-03.2.** Completada y verificada
  independientemente. La punta publicada es `99c84dc54a94cdc5c07afc77fecd742109d65bab`.
  Aislamiento, pruebas históricas de PC y compilación Nintendo 3DS **PASS**.
  DCO público **SKIPPED** por evento `push`, con comprobación local conforme.
  Esa ejecución no incluyó las matrices CMake/CTest del extractor.
  [Ejecución 48413453877](https://github.com/Geko66/Pokemon-XD-3DS/actions/runs/48413453877)
- ✅ **IO-03.3 — Identificación GameCube, cabecera y FST.** Cerrado formalmente
  tras verificación final independiente **PASS** del commit
  `e0c3c816e3515b5048a7597d46b67ba285be029f`, publicado en `main`.
  La publicación conjunta con M1-CI.2 se cerró con verificación **PASS**.
  Se verificaron 16 archivos,
  13 idénticos a la instantánea auditada y tres con ajustes documentales
  autorizados. La auditoría registró cero hallazgos CRITICAL, HIGH, MEDIUM
  o LOW y siete informativos. La validación fue exclusivamente sintética.
  I-01 aplica el tamaño nominal de 1.459.978.240 bytes (`0x57058000`) al
  perfil convencional GameCube, con comprobaciones independientes de NKit.
  INFO-1 traslada a IO-03.8 la validación comercial de las políticas de
  metadatos protegidos y última ranura CISO, sujeta a autorización específica.
  INFO-2 pasa a IO-03.7-B para conservar nombres, resolver colisiones y
  planificar destinos por índice sin sobrescritura. INFO-3 acepta el coste
  de cobertura y exige medirlo antes de optimizar. INFO-4 conserva los
  perfiles de estabilidad heredados, incluida la lease como candidata.
  INFO-5 acepta la identificación actual y pasa a IO-03.8 la comprobación
  y documentación del número de disco de las tres ediciones. INFO-6 acepta
  la ubicación en `src/io`. INFO-7 mantiene pendiente evaluar una restricción
  de `AF_VSOCK` antes de usar entradas comerciales o potencialmente hostiles.
  [Implementación](docs/formats/20_gamecube_fst_implementation.md)
- ✅ **M1-CI.2 — Integración continua del extractor PC.** Aprobado y cerrado.
  Auditoría local
  independiente y verificación final local **PASS**.
  Validación YAML local y 10/10 configuraciones CMake/CTest reproducidas.
  Pasaron 44 pruebas en Windows y 66 en Linux. Las seis omisiones Linux de
  `source.linux_foreign` quedaron registradas. El lanzador aprobado ejecutó
  96 pruebas sin omisiones en su propia matriz. Las 39 pruebas negativas
  independientes dieron el resultado esperado.
  La primera ejecución remota terminó **FAIL** con 8/10 configuraciones
  satisfactorias. H-1 afectó a clang-cl Debug y Release en Windows. El
  resolver devolvió dos rutas de Ninja y PowerShell las convirtió en una
  sola cadena al invocar el ejecutable, antes de configurar CMake.
  H-1 se resolvió localmente en M1-CI.2-R1 al seleccionar el Ninja incluido
  en la instancia estable de Visual Studio 2022. La auditoría independiente
  de R1 obtuvo **PASS**. M1-CI.2-R1.1 resolvió localmente LOW-1 al admitir
  formatos de versión documentados y LOW-2 al seleccionar el `rc.exe` x64
  del SDK de `vcvars64`. La auditoría independiente de R1.1 obtuvo **PASS**.
  La publicación correctiva y la segunda validación remota obtuvieron
  **PASS**. La matriz del extractor completó 10/10 configuraciones y 110
  ejecuciones satisfactorias, con seis omisiones justificadas de
  `source.linux_foreign`. La CI histórica superó las 273 comprobaciones y
  compiló para 3DS. El DCO en GitHub quedó **SKIPPED** por evento `push` y el
  DCO local obtuvo **PASS**. H-1 se resolvió en remoto. LOW-1 y LOW-2 se
  resolvieron localmente y se validaron preventivamente en remoto con Ninja
  1.12.1 y SDK 10.0.26100.0. El token efectivo de Windows y la versión exacta
  de PowerShell quedaron sin observar.
  [Extractor 48629319977](https://github.com/Geko66/Pokemon-XD-3DS/actions/runs/48629319977) ·
  [CI histórica 48629320004](https://github.com/Geko66/Pokemon-XD-3DS/actions/runs/48629320004)
  [Validación de CI del extractor](docs/BUILDING.md#10-ci-del-extractor-pc-m1-ci2)
- ✅ **IO-03.4 — Cerrado por decisión del director técnico, tras auditoría funcional, verificación cruzada, publicación y auditoría independiente de CI satisfactorias.**
  El lector FSYS se publicó en `main` con el commit
  `244848dc6b81a77ee25eac87804ee885f2021dcb`. La auditoría comparó 11.019
  contenedores sintéticos con un oráculo independiente, con cero
  discrepancias, y verificó 946 escenarios de fallo. Pasaron cinco
  configuraciones locales de Windows y 16 ejecuciones en Linux aislado.
  La CI pública del extractor aprobó diez configuraciones. De 176 pruebas
  CTest contabilizadas, 170 pasaron, cero fallaron y seis se omitieron
  justificadamente (`source.linux_foreign`). Pasaron las 60 ejecuciones
  de pruebas FSYS. Los sanitizadores no detectaron errores.
  La CI histórica superó las 273 comprobaciones del núcleo y compiló para
  Nintendo 3DS. La validación física sigue pendiente. El DCO histórico
  obtuvo 22/21/1/0 y el job DCO de GitHub quedó **SKIPPED** por evento `push`.
  LOW-02 y la regresión de LOW-03 se resolverán antes de IO-03.7-A.
  El director ratificó el seguimiento de los siete INFO. La aceptación
  de los 7.654 contenedores conocidos es una predicción pendiente de
  validación real en IO-03.8. Las condiciones de AF_VSOCK y de estabilidad
  de la fuente deben resolverse antes de procesar entradas comerciales
  o potencialmente hostiles.
  [Implementación](docs/formats/21_fsys_reader_implementation.md) ·
  [Decisiones y fases](docs/formats/19_extractor_implementation_plan.md#condiciones-de-entrada-y-sha-256) ·
  [Extractor 49096478755](https://github.com/Geko66/Pokemon-XD-3DS/actions/runs/49096478755) ·
  [CI histórica 49096478612](https://github.com/Geko66/Pokemon-XD-3DS/actions/runs/49096478612)
- ✅ **IO-03.5 — Cerrado por decisión del director técnico, tras auditoría funcional independiente, resolución de los cuatro hallazgos LOW, verificación cruzada, publicación y auditoría independiente de CI satisfactorias.**
  El descompresor C11 y su integración con FSYS se publicaron en `main` en
  `4ffe1ae2ee81c969288c17a665889d92b6061e9a`. La CI del extractor aprobó
  las diez configuraciones, con 220 pruebas superadas, 0 fallidas y 6 omisiones
  de `source.linux_foreign`. La CI histórica superó las 273 comprobaciones
  del núcleo y compiló el port. La compatibilidad comercial queda para
  IO-03.8 y las pruebas físicas de Old y New Nintendo 3DS siguen pendientes.
  [Implementación](docs/formats/22_lzss_decoder_implementation.md) ·
  [Auditoría y seguimiento](docs/formats/19_extractor_implementation_plan.md#condiciones-de-entrada-y-sha-256) ·
  [Extractor 50499796809](https://github.com/Geko66/Pokemon-XD-3DS/actions/runs/50499796809) ·
  [CI histórica 50499796830](https://github.com/Geko66/Pokemon-XD-3DS/actions/runs/50499796830)
- ⬜ **IO-03.6 a IO-03.8 e IO-04.** Pendientes. La validación comercial
  requiere autorización específica.
- ⬜ `tools/` (Python, PC): identificar y verificar la imagen local por región, revisión y hash. Compatibilidad
  futura del extractor con `GXXP01`, `GXXE01` y `GXXJ01`. El port comienza por `GXXP01`. `GXXE01` es la
  referencia prioritaria del decomp con revisión compatible, y `GXXJ01` aporta contraste regional. Extraer
  FSYS y LZSS solo a una carpeta local. [Política de recursos](docs/ASSETS_POLICY.md)
- ⬜ Inventario: modelos (vértices, huesos y lotes), texturas por formato GX, etapas TEV y tamaños de audio.
  **Este inventario sustituye las estimaciones del presupuesto por datos reales.**
- ⬜ Conversión de texturas a formatos PICA (CMPR→ETC1/RGB565, CI→expansión), con pruebas de ida y vuelta.

## M3 — Compilar el código del juego para ARM11 (sin ejecutarlo)

- ⬜ `tools/sync_decomp.py`: instantánea local del decomp (no se versiona).
- ⬜ Compilar `game/` con arm-none-eabi-gcc y SDK sustituido por *stubs* declarados como tales. Métrica:
  objetos que compilan y símbolos sin resolver.
- ⬜ Resolver el signo de `char`, los intrínsecos PPC, `asm {}` y `PC_PTR`.
- ⬜ Mapa del enlazador: tamaño real del código ARM (sustituye la estimación de 6–9 MiB).

## M4 — Shim del SDK: sistema

- ⬜ OS: arena (19 MiB), heaps, `OSGetTime`, hilos, mutex, colas de mensajes y alarmas.
- ⬜ GSthread: cambio de contexto ARM32 con pruebas y medición de pilas.
- ⬜ DVD → `sdmc:/3ds/xd3ds/`; PAD → HID (ya existe la abstracción `XdPadState`).
- ⬜ Objetivo: arrancar el bucle principal del juego sin gráficos, con registro en la SD.

## M5 — Datos y lógica verificables

- ⬜ Correcciones de endianness de las tablas (basadas en las del PC Port y en `data_tables.json`).
- ⬜ Arnés de combate: calcular combates en el PC y en 3DS y compararlos con trazas de referencia.
- ⬜ Guardado: CARD → SD con escritura atómica; importar y exportar GCI.

## M6 — Gráficos: traductor GX → citro3d

- ⬜ Formatos de vértice, matrices y skinning con paletas.
- ⬜ Subconjunto de TEV → TexEnv (6 etapas) guiado por el inventario de M2; simplificaciones documentadas.
- ⬜ Caché de texturas con presupuesto; render a textura para las escenas offscreen.
- ⬜ Primer escenario renderizado y benchmark en Old 3DS y New 3DS.

## M7 — Audio

- ⬜ Voces de MusyX → canales NDSP; DSP-ADPCM nativo; streaming.

## M8 — Interfaz para 400×240 y pantalla inferior

## M9 — Rendimiento en Old 3DS (objetivo: 30 fps estables en el campo) y mejoras para New 3DS

## M10 — Partida completa: historia de principio a fin, en ambos perfiles
