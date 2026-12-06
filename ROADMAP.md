# ROADMAP — Pokémon XD: Gale of Darkness, port nativo para Nintendo 3DS

Estado: ✅ hecho y verificado · 🟡 hecho, pero falta verificarlo · ⬜ pendiente.
Regla: un hito solo se cierra con evidencias (compilación, pruebas y mediciones), según CLAUDE.md §9.

## M0 — Prototipo homebrew mínimo (en curso)

| Tarea | Estado | Evidencia |
|---|---|---|
| Auditoría técnica inicial | ✅ | `docs/audit/` |
| Compilar con devkitPro y generar `.3dsx` | ✅ | `xd3ds.3dsx` (158.324 bytes) compilado con devkitARM r68, libctru 2.7.0 y citro3d 1.7.1 vía `tools/build_wsl.sh`; sin errores ni warnings con `-Wall -Wextra` |
| Core portable con pruebas (reloj en unidades de vsync, entrada abstracta, profiler, escena de prueba) | ✅ | `make test`: 40 comprobaciones, 0 fallos (gcc del PC en WSL) |
| Separación del core y la plataforma | ✅ | Solo `source/platform/3ds/` incluye `<3ds.h>` y `<citro3d.h>` |
| Arrancar en Nintendo 3DS | 🟡 | **No ejecutado:** no hay consola ni emulador en el entorno |
| Interfaz básica (consola de depuración en la pantalla inferior) | 🟡 | Compilado, no visto en pantalla |
| Detección de controles (botones, Circle Pad, C-stick y táctil) | 🟡 | Compilado, no probado |
| Escena 3D de prueba (cubo con citro3d y prueba de carga de 1 a 64 cubos) | 🟡 | Compilado, no visto en pantalla |
| Funcionar en Old 3DS y en New 3DS | 🟡 | Detección del perfil en tiempo de ejecución implementada; sin probar |
| Rellenar la tabla de mediciones (`docs/audit/06`, §5) | ⬜ | Requiere hardware |

**Para cerrar M0:** ejecutar `xd3ds.3dsx` en un Old 3DS y un New 3DS (o, como paso previo, en un emulador como
Azahar/Lime3DS, que no sustituye al hardware para medir rendimiento) y anotar las mediciones.

## M1 — Infraestructura del repositorio

- ⬜ Inicializar git y decidir la licencia del código propio (compatible con MIT).
- ⬜ CI con la imagen Docker oficial `devkitpro/devkitarm`: compilación y pruebas del core en cada cambio.
- ⬜ CONTRIBUTING.md: estilo de código, regla de las capas y política de recursos.
- ⬜ Decidir si se añade Pokemon-XD-Decomp como referencia en CLAUDE.md.

## M2 — Recursos aportados por el usuario e inventario

- ⬜ `tools/` (Python): verificar la ISO del usuario (`GXXE01`, hash) y extraer FSYS y LZSS a una carpeta local,
  nunca al repositorio.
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
