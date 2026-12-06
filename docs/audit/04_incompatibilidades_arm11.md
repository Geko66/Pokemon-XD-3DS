# 04 — Incompatibilidades con ARM11 (y con la 3DS en general)

Niveles de confianza: **[V]** verificado en el código o en las cabeceras instaladas · **[D]** documentación o
conocimiento general de la plataforma, no verificado en esta sesión (3dbrew.org no respondía) · **[M]** hay que
medirlo en hardware.

## A. CPU, compilador y ABI

| # | Incompatibilidad | Impacto | Solución propuesta |
|---|---|---|---|
| A1 | **Endianness:** Gekko es big endian y el ARM11 de la 3DS funciona en little endian [D]. Todos los datos del disco (FSYS, REL, modelos, texturas, scripts, tablas) y del guardado están en big endian | Crítico | Intercambio de bytes al cargar, por formato, reutilizando las tablas y correcciones del PC Port (x86 tiene el mismo problema) |
| A2 | **Campos de bits** sobre datos del disco o del guardado: su disposición depende del endianness | Alto | Lectores explícitos con desplazamientos y máscaras; prohibido superponer structs a datos crudos |
| A3 | **Direcciones fijas de GameCube** (0x80000000+, globales del SO en 0x80000000–0x80003100, `PC_PTR(void*, 0x80001800)` en `main.cpp:78`) [V]. En 3DS el espacio de usuario está por debajo de 0x40000000 y no se pueden mapear direcciones arbitrarias | Alto | `PC_PTR` y similares resueltos contra una base relocalizable (bloque reservado al arrancar) |
| A4 | **Punteros en u32:** 97 sitios y 737 casillas en el decomp [V] | **Ventaja:** en 3DS los punteros son de 32 bits, así que ese código funciona sin la ventana de direcciones bajas del PC Port | Sin trabajo, salvo los casos de A3 |
| A5 | **Paired singles y PSMTX** (`ps_*`, matrices en ensamblador PPC) | Alto (rendimiento) | Versiones en C (el PC Port tiene `mtx_ps.c`), optimizadas después con VFP. El ARM11 no tiene NEON [D] |
| A6 | **Intrínsecos y ensamblador de MWCC** (`__frsqrte`, `__fsel`, `__cntlzw`, bloques `asm {}`, `#pragma`) | Medio | `ppc_intrinsics.c` del PC Port como base; `__builtin_clz` de GCC |
| A7 | **Signo de `char`:** depende de la ABI (ARM EABI: `char` sin signo; x86: con signo). Desconozco qué usaba MWCC en este proyecto | Medio (errores silenciosos) | Comprobarlo en el decomp y forzar `-fsigned-char` o `-funsigned-char` según corresponda |
| A8 | **FMA:** PPC tiene `fmadd` fusionado; VFPv2 (ARM11) no tiene FMA [D] | Bajo-medio: diferencias en el último bit de coma flotante (animación, cámara) y posible desincronización de reproducciones | La lógica de combate es mayoritariamente entera; documentar y medir con trazas |
| A9 | **Accesos no alineados:** ARMv6 los admite en LDR/STR, pero `VLDR`, `LDRD` y `LDM` fallan con direcciones no alineadas [D]. Leer floats con casts a direcciones desalineadas de datos del disco puede abortar | Medio | Lectores con `memcpy` o byte a byte |
| A10 | **Rendimiento de CPU:** Gekko a ~486 MHz [D] frente a ARM11 MPCore a 268 MHz en Old 3DS y 804 MHz en New 3DS [V: `SYSCLOCK_ARM11` y `SYSCLOCK_ARM11_NEW` en `os.h`] | **Riesgo nº 1 en Old 3DS** | Medir; ver plan de rendimiento en 06 |
| A11 | **Excepciones y RTTI de C++:** se desconoce si el juego las usa | Bajo | Compilar con `-fno-exceptions -fno-rtti` y ver qué falla |

## B. Gráficos (GX → PICA200)

| # | Incompatibilidad | Solución propuesta |
|---|---|---|
| B1 | GX TEV admite hasta 16 etapas; el combinador del PICA200 tiene 6 etapas [D] | Traducir los programas TEV usados por el juego (inventariarlos primero); simplificar o usar varias pasadas los que no quepan |
| B2 | Texturas indirectas de GX (distorsión, agua, efectos): no existen en PICA200 [D] | Alternativa por efecto (texturas procedurales, desplazamiento en el vertex shader) o simplificación documentada |
| B3 | Formatos de textura: CMPR (tipo DXT1) y CI4/CI8/CI14 (paleta) no los admite el PICA200 (que ofrece ETC1/ETC1A4, RGBA8, RGB565, RGBA4, RGBA5551, LA/L/A) [D] | Conversión offline en la herramienta de recursos del usuario: CMPR → ETC1 o RGB565; CI → expansión. Ojo: el resultado ocupa espacio en la SD |
| B4 | Copias EFB→textura (`GXCopyTex`; offscreen en `floorOffscreen` y `menuOffScreen`) y lectura del Z del EFB (`GXPeekZ`, típico del lens flare) | Render a textura con `C3D_RenderTarget` (sí existe). Leer de vuelta la profundidad obliga a sincronizar: evitarlo o aproximarlo |
| B5 | Resolución de 640×480 frente a 400×240 [V: render target de 400×240 en el prototipo] | Rellenar menos píxeles ayuda al rendimiento, pero la interfaz y el texto necesitan rediseño o escalado |
| B6 | Matrices de skinning (índices de matriz de posición de GX) frente al límite de uniforms del vertex shader del PICA200 [D: 96 uniforms vec4] | Paleta de matrices por lote de dibujado; dividir los lotes de mallas con muchos huesos |
| B7 | Memoria: GX tiene caché de texturas propia; en 3DS la VRAM es de 6 MiB [V: `OS_VRAM_SIZE 0x600000`] y las texturas pueden vivir en memoria lineal (más lenta) | Caché de texturas con presupuesto y política de expulsión |

## C. Audio

| # | Incompatibilidad | Solución propuesta |
|---|---|---|
| C1 | El PC Port interpreta el microcódigo del DSP de GameCube | No viable: implementar la síntesis y la mezcla de MusyX sobre los canales de NDSP |
| C2 | Muestras DSP-ADPCM en ARAM (16 MiB en GameCube [D]) | **Oportunidad:** NDSP reproduce DSP-ADPCM sin decodificar en CPU. `channel.h` define `NDSP_ENCODING_ADPCM` con el comentario "DSPADPCM (GameCube format)", y existe `ndspChnSetAdpcmCoefs(int id, u16 coefs[16])` [V]. Las muestras deben estar en memoria lineal; usar streaming si el presupuesto no da. Falta comprobar en hardware que las muestras del disco se reproducen tal cual |
| C3 | Número de voces: AX/MusyX gestiona más voces que los 24 canales de NDSP [D] | Asignación de voces con prioridad; medir cuántas usa el juego en el peor caso |

## D. Sistema

| # | Incompatibilidad | Solución propuesta |
|---|---|---|
| D1 | OSThread (expropiativo por prioridad) frente a los hilos de libctru (en el mismo núcleo no hay reparto de tiempo [D]) | Shim de OSThread con colas de mensajes, mutex y condiciones; la mayor parte del juego corre en un solo hilo |
| D2 | GSthread (corrutinas): no existe la variante ARM32 | Cambio de contexto ARM32 (callee-saved r4–r11, sp, lr, d8–d15) con pilas medidas |
| D3 | Núcleo 1 del Old 3DS: lo comparte el sistema y tiene un límite de tiempo de CPU (`APT_SetAppCpuTimeLimit`) [V: declarado en `apt.h`; porcentajes D] | Hilos auxiliares (audio, descompresión) en el núcleo 1 solo tras medir; en New 3DS se puede usar el núcleo 2 |
| D4 | DVD y FSYS con LZSS frente a la SD | E/S desde `sdmc:/`; descompresión con coste por medir (o descompresión previa a cambio de espacio en la SD) |
| D5 | Reloj: `OSGetTime` (`OS_TIMER_CLOCK`) | Conversión desde `svcGetSystemTick` (ya en `platform_3ds.c`). Falta comprobar en hardware que la frecuencia del tick no cambia con el modo de 804 MHz |
| D6 | Mandos: gatillos analógicos L/R, botón Z y C-stick | L/R digitales; Z en ZL/ZR (New 3DS); en Old 3DS, Z y C-stick están por diseñar (pantalla táctil o combinación de botones) |
| D7 | Tarjeta de memoria (CARD) | Guardado en la SD con escritura atómica (fichero temporal + renombrado) e importación/exportación GCI |
