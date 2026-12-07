# 02 — Código original de GameCube frente a la arquitectura del PC Port

Referencia: imyourhuckleberryponcho/Pokemon-XD-PC-Port (licencia MIT, versión 0.8.16 "public beta",
clonado el 2026-12-06). Según su README, se puede jugar desde *New Game* hasta entrar en la historia, con
errores conocidos.

## 1. Estrategia del PC Port

No es un emulador ni una reimplementación. **Recompila el código del juego** (instantánea del decomp) para
x86-64 y **sustituye el hardware de GameCube** por una capa de plataforma. Su README describe la validación:
grabaciones de partidas reproducidas frame a frame y combates y gráficos comparados valor a valor con Dolphin.

```
┌──────────────────────────────────────────────────────────────┐
│ Código del juego (instantánea del decomp, sin modificar o    │  game/pxdvs, game/maximum
│ con parches pequeños)                                        │
├──────────────────────────────────────────────────────────────┤
│ games/xd/  (pegamento de XD: lista de compilación, parches,  │  ~111k líneas
│            correcciones de endianness y punteros en datos,   │
│            tablas del disco, arranque)                       │
├──────────────────────────────────────────────────────────────┤
│ engine/    (ajustes, controles, formatos LZSS/FSYS/REL,      │  ~78k líneas
│            mods con Luau, guardado, GSthread en corrutinas,  │
│            aleatorizador, online, ...)                       │
├──────────────────────────────────────────────────────────────┤
│ platform/  (sustituto del SDK Dolphin: sdk/ os, gx_fifo,     │  ~40k líneas
│            memoria; audio/ con intérprete del DSP; disc/;    │
│            input/; video/)                                   │
├──────────────────────────────────────────────────────────────┤
│ third_party: Aurora (GX → WebGPU/Dawn → D3D12/Vulkan/Metal), │
│ SDL3, Borealis, nod (imágenes de disco), Luau, ...           │
└──────────────────────────────────────────────────────────────┘
```

## 2. Comparación por subsistema

| Subsistema | GameCube original (decomp) | PC Port | Qué significa para 3DS |
|---|---|---|---|
| CPU / compilador | PowerPC Gekko (big endian), MWCC, *paired singles*, intrínsecos PPC | x86-64 little endian, MSVC/Clang; `platform/compat/ppc_intrinsics.c`, `cw_runtime.c`, `sdk/mtx_ps.c` | ARM11 es little endian y de 32 bits: las sustituciones en C de intrínsecos y PSMTX se pueden aprovechar |
| Memoria | MEM1 24 MiB en direcciones 0x80000000+, ARAM 16 MiB | Reserva una "ventana" en direcciones bajas que imita la de GameCube (`gc_memory.cpp`, `low_arena.c`) para que los punteros quepan en u32 | En 3DS los punteros ya son de 32 bits (el problema desaparece), pero **no podemos mapear 0x80000000** (espacio del kernel): todo acceso a direcciones fijas debe pasar por una base relocalizable |
| Gráficos | GX: TEV de hasta 16 etapas, texturas indirectas, copias EFB→textura, formatos CMPR/CI | Aurora traduce GX a WebGPU (Dawn) | **No reutilizable** (WebGPU/Dawn no existe en 3DS). Hay que escribir un traductor GX→citro3d con las limitaciones del PICA200 |
| Audio | DSP + AX + MusyX; muestras DSP-ADPCM en ARAM | **Ejecuta el microcódigo real del DSP** en un intérprete (`platform/audio/dsp/dsp_core.cpp`) | Un intérprete de DSP es demasiado caro para el ARM11. Hay que reimplementar la salida de MusyX sobre NDSP (que admite DSP-ADPCM de forma nativa) |
| Hilos | OSThread (expropiativo por prioridad) + GSthread (tareas cooperativas) | Hilos del SO + corrutinas propias (`gsthread_coro_posix.cpp`: x86-64 y AArch64) | Falta una versión de cambio de contexto para ARM32 (pequeña). El tamaño de las pilas debe medirse: 24 × 512 KiB no cabe en el presupuesto |
| Disco | DVD + archivos FSYS comprimidos con LZSS | Lee la ISO en tiempo de ejecución con nod; parcheo de mods | En 3DS: extracción previa a la SD con una herramienta de PC, o lectura de la ISO desde la SD (coste de E/S y descompresión a medir) |
| Tarjeta de memoria | CARD API | Emulación de tarjeta y conversores GCI/Dolphin | La lógica de formato es reutilizable; el backend se sustituye por ficheros en la SD |
| Entrada | PAD (stick, C-stick, gatillos analógicos) | SDL3 + reasignación | HID de 3DS: sin gatillos analógicos y sin C-stick en Old 3DS |
| Vídeo | 640×480 (VI/XFB) | Resolución libre, panorámico, 60 fps | 400×240 en la pantalla superior + 320×240 en la inferior; la interfaz necesita adaptación |
| Temporización | El decomp describe un delta referido a `vsyncRate` y límites de presentación en algunas escenas. Los 30 fps que cita la referencia quedan por verificar según versión, región y modo de vídeo | Referencia configurable (`game_clock.cpp`, `vi_clock.cpp`) | El core convierte el tiempo transcurrido en unidades de una referencia nominal. El prototipo usa 60 Hz. La temporización de cada versión del juego requiere la verificación descrita en [el análisis de la decompilación](01_analisis_decompilacion.md#3-datos-técnicos-extraídos-del-código-con-evidencia) |

## 3. Lo que el PC Port demuestra (evidencia útil para 3DS)

1. **El código del decomp funciona fuera de GameCube** y en little endian (x86-64, y también AArch64: hay
   código para Android en `platform/os/android*` y desplazamientos de pila para `__aarch64__`).
2. **Las correcciones de endianness de los datos del disco ya están localizadas** (`games/xd/`, tablas
   `disc_table_*.tsv`, `data_tables.json` en el decomp). Es el trabajo más reutilizable para nosotros.
3. **Hubo un experimento de 32 bits** (`third_party/patches/aurora-32bit-experiment.patch`, x86 de 32 bits).
   No he encontrado resultados documentados de ese experimento.
4. `engine/formats/n3ds` y `tools/n3ds` **no son un port a 3DS**: importan modelos de juegos de 3DS al PC
   Port. No son relevantes para nosotros y además plantean problemas de propiedad intelectual.

## 4. Diferencias de requisitos

El PC Port tiene memoria y CPU prácticamente ilimitadas en comparación con la 3DS: puede emular el DSP,
reservar 4 GiB de espacio de direcciones y compilar shaders de WebGPU sobre la marcha. Nuestra arquitectura
debe heredar su **estrategia** (recompilar el juego y sustituir el SDK) y sus **datos** (formatos, tablas,
correcciones de endianness), pero no sus **backends**.
