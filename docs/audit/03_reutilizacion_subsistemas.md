# 03 — Evaluación de subsistemas reutilizables

Leyenda: **R** = reutilizable (compilar o adaptar con cambios menores) · **A** = adaptar (lógica válida,
backend nuevo) · **N** = no reutilizable en 3DS (reimplementar) · **X** = fuera de alcance inicial.

Antes de reutilizar código, se siguen los 6 pasos de CLAUDE.md §5. Esta tabla cubre los pasos 1 a 5 a nivel
de módulo. Se repetirán fichero a fichero cuando se integre cada uno.

## 1. Código del juego (Pokemon-XD-Decomp, CC0, se usa como instantánea local, no se copia en el repo)

| Módulo | Veredicto | Dependencias de GameCube | Notas |
|---|---|---|---|
| `app/fight*`, `waza`, `kouka`, `joutai`, `zokusei`, `tenkou`, `pokemon`, `evolution` (combate y Pokémon) | **R** | Pocas (datos big endian, RNG del juego) | Validar contra trazas: 109 funciones de combate no coinciden al 100 % |
| `app/fight/fightTrainerAi*` (IA) | **R** | Ninguna directa | Mismo riesgo de *non-matching* |
| `GSAPI/GSScript`, `app/script` (scripts y eventos) | **R** | Datos de script del disco (big endian) | `docs/port/script_cmds.md` documenta los comandos |
| `app/gamedata`, `app/memcard` (estructuras del guardado) | **R/A** | CARD API | `docs/port/save_layout.md`; el backend pasa a la SD |
| `app/menu`, `app/msgctrl`, `GSmsg` (interfaz y texto) | **A** | GX para dibujar; diseño para 640×480 | Hay que adaptarlo a 400×240 y usar la pantalla inferior |
| `app/floor`, `GScolsys`, `GScamera`, `GSbound` (escenarios, colisión, cámara) | **R/A** | GX y matrices PS | La lógica es reutilizable; el coste de CPU está por medir |
| `GSmemman`, `GSthread`, `GSfsys`, `GSdvd` (base del motor) | **A** | OS heaps, DVD, cambio de contexto | Necesitan el shim del SDK |
| `GSgfxM`, `GSmodel`, `GStexture`, `GSmaterial`, `GSlight`, `GSparticle`, `GSlensFlare` | **A/N** | GX directamente (TEV, EFB, indirectas) | Lo más costoso: pasan por el traductor GX→PICA |
| `GSsnd`, `app/sound`, `musyx` | **A** | AX/DSP/ARAM | Runtime MusyX en CPU y salida por NDSP |
| `GSmovie` (vídeo, THP) | **A/N** | Decodificador THP (JPEG por frame) | Coste en Old 3DS por medir; posible conversión previa |
| `GSnetwork`, `dbgMenu`, `effectEditor`, `toolentry` | **X** | Red/depuración del desarrollador | Excluir de la compilación inicial |
| `game/maximum` (baselib HSD) | **R** | Matemáticas PS, OS heaps | Matemáticas intensivas: posible optimización con VFP |
| `dolphin/*` (SDK) | **N** | Hardware | Sustituir por el shim del SDK (mismas firmas de API) |
| `PowerPC_EABI_Support`, `runtime_libs` | **N** | Runtime de MWCC/PPC | Usar newlib/libstdc++ de devkitARM |

## 2. PC Port (MIT: se puede reutilizar conservando el aviso de copyright y la licencia)

| Componente | Veredicto | Motivo |
|---|---|---|
| `games/xd/` correcciones de endianness y punteros, tablas del disco, lista de compilación | **R/A** (máximo valor) | Mismo problema de endianness (x86 también es little endian) |
| `engine/formats` (lectores LZSS, FSYS, REL) | **R** | C/C++ portable; hay que revisar su uso de memoria |
| `engine/gs` (GSthread con corrutinas) | **A** | Falta la variante ARM32; hay que reducir las pilas |
| `engine/memcard`, `games/xd/save` (formatos de guardado y GCI) | **R/A** | Lógica de formatos |
| `platform/compat` (`ppc_intrinsics.c`, `cw_runtime.c`) | **R/A** | Sustitutos en C de intrínsecos PPC y del runtime de CW |
| `platform/sdk` (os_threads, game_clock, vi_clock, gx_fifo, mtx_ps) | **A** | Su diseño es la referencia del shim; el código usa Win32/POSIX |
| `platform/audio/dsp` (intérprete del DSP) | **N** | Demasiado coste para el ARM11 |
| Aurora, Dawn, SDL3, Borealis, nod | **N** | Sin backend para 3DS (WebGPU, Rust y SDL3 de escritorio) |
| `engine/settings`, `mods`, `randomizer`, `net`, `launcher`, `presence`, `update` | **X** | No forman parte del juego original; se podrían reconsiderar más adelante |

## 3. libctru / citro3d / NDSP (devkitPro)

Base obligatoria de la capa PLATFORM. Versiones instaladas y usadas para compilar el prototipo: devkitARM r68
(GCC 16.1.0), libctru 2.7.0, citro3d 1.7.1, citro2d 1.7.0, picasso 2.7.2, 3dstools 1.3.1, tex3ds 2.3.0.
**Licencias por verificar** en los repositorios de devkitPro (en esta instalación no hay ficheros de licencia
de libctru/citro3d en `/opt/devkitpro/licenses`).

## 4. Riesgo legal de la reutilización

- El código del decomp (CC0) deriva de un programa con copyright. Por eso no se distribuye en nuestro
  repositorio: se obtiene igual que en el PC Port (instantánea local generada por el usuario).
- El código MIT del PC Port se puede incorporar conservando su aviso de copyright y la licencia.
- No se usará `engine/formats/n3ds` ni `tools/n3ds` (extraen modelos de otros juegos comerciales).
