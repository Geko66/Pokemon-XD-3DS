# 06 — Estimación de memoria disponible y presupuesto gráfico

> **Estado de las mediciones:** a fecha de 2026-12-06 **no hay ninguna medición en hardware real ni en
> emulador.** El prototipo compila, pero no se ha ejecutado (no hay consola ni emulador disponibles en esta
> sesión). Las cifras de 3DS de este documento vienen de las cabeceras de libctru 2.7.0 [V] o de
> documentación no verificada en esta sesión [D] (3dbrew.org no respondía). El prototipo incluye la
> instrumentación necesaria para sustituir cada [D] y [M] por un valor medido.

## 1. Lo que usa el juego original (GameCube)

| Recurso | Valor | Fuente |
|---|---|---|
| Memoria principal (MEM1) | 24 MiB (0x01800000) | [V] PC Port `platform/sdk/gc_memory.cpp:247` |
| `main.dol` cargado (`.init`..`.sbss2`) | 4,92 MiB (`.text` 2,96 MiB, `.data` 1,17 MiB, `.bss` 0,80 MiB) | [V] calculado sobre `config/GXXE01/symbols.txt` |
| Arena de heaps del juego | ≈ 19,0 MiB (0x804EFD84 → 0x817ED780) | [V] `src/game/main.cpp:81-85` |
| ARAM (sobre todo audio) | 16 MiB | [D] |
| EFB / caché de texturas en la GPU | 2 MiB / 1 MiB | [D] |
| Resolución | 640×480 | [D] |
| Ritmo de frames | El campo, el mapa del mundo, las demos de movimientos y los menús de script se fijan a 30 fps; dt en unidades de vsync | [V] `docs/port/time_reads_summary.md` del decomp |

**Consecuencia importante:** el objetivo de 30 fps de CLAUDE.md coincide con el ritmo original de las escenas de
campo. Es un objetivo de fidelidad, no una rebaja.

## 2. Lo que ofrece la 3DS

| Recurso | Old 3DS | New 3DS | Fuente |
|---|---|---|---|
| Reloj del ARM11 | 268.111.856 Hz | 804.335.568 Hz (con `osSetSpeedupEnable`) | [V] `SYSCLOCK_ARM11` y `SYSCLOCK_ARM11_NEW` en `3ds/os.h` |
| VRAM | 6 MiB | 6 MiB (más memoria QTM adicional) | [V] `OS_VRAM_SIZE 0x600000`; `OS_QTMRAM_*` en `os.h` |
| FCRAM física | 128 MiB | 256 MiB | [D] (`os.h` define mapeos de 128 y 256 MiB) |
| Región APPLICATION | 64 MiB por defecto; modos de 72/80/96 MiB | 124 MiB (178 MiB en modo de desarrollo) | [D]; con `.3dsx` depende del título desde el que se lanza el Homebrew Launcher. **[M] La mide el prototipo con `osGetMemRegionSize(MEMREGION_APPLICATION)`** |
| Pantalla superior | 400×240 (800×240 en modo ancho o 3D) | Igual | [V] render target de 400×240 en el prototipo |
| Pantalla inferior | 320×240 | Igual | [V] consola del prototipo |
| Canales de audio NDSP | 24 | 24 | [D] |

## 3. Presupuesto de memoria propuesto (Old 3DS, suponiendo 64 MiB de aplicación)

| Partida | Estimación | Base de la estimación | Cómo se medirá |
|---|---|---|---|
| Código y datos estáticos del juego (ARM) | 6–9 MiB | 4,92 MiB en PPC; ARM32 y PPC tienen instrucciones de 32 bits y densidad parecida; además, SDK shim, newlib y libctru | Mapa del enlazador en el hito M3 |
| Arena de heaps del juego | 19 MiB | Mismo tamaño que en retail, así la lógica de los heaps del juego no cambia | Contadores de `GSmemman` |
| Muestras de audio (equivalente a ARAM) | ≤ 16 MiB (objetivo ≤ 8 MiB con streaming) | El juego reserva ARAM para audio | Contadores del backend NDSP |
| Recursos de GPU en memoria lineal (texturas convertidas, vértices, command buffers) | 8–12 MiB | **Desconocido:** depende del inventario de recursos (M2) | `linearSpaceFree()` (ya en el prototipo) |
| Framebuffers y render targets | ≈ 1,3 MiB | Color de la superior 400×240×4 = 375 KiB y profundidad 24S8 375 KiB (VRAM), más los framebuffers de libctru | `vramSpaceFree()` y `linearSpaceFree()` (ya en el prototipo) |
| Sobrecoste del port (pilas de GSthread, buffers de descompresión, cachés) | 4–6 MiB | PC Port: 24 tareas × 512 KiB más 4 MiB de pila principal = 16 MiB, **inasumible**: hay que medir la pila real de cada tarea | Marcas de agua en las pilas |
| **Total** | **≈ 55–70 MiB** | | |

**Riesgo:** en la franja alta se superan los 64 MiB. Mitigaciones, por orden de preferencia:
1. **No duplicar recursos:** si el juego carga una textura en formato GX en su heap y el backend crea una copia
   PICA, la memoria se duplica. Opciones: convertir offline y que el loader entregue al juego cabeceras
   compatibles con datos PICA, o liberar la copia GX tras subirla (hay que analizar `GStexture` y HSD).
2. Streaming de audio en lugar de residencia completa.
3. Usar un modo de memoria mayor (72/80/96 MiB en Old 3DS) si el lanzamiento lo permite (distribución en CIA
   con *exheader* propio; por investigar).

En New 3DS (124 MiB [D]) hay margen holgado.

## 4. Presupuesto gráfico

Lo que se sabe sin medir:
- La pantalla superior tiene **96.000 píxeles** frente a **307.200** de 640×480: unas 3,2 veces menos relleno.
- Presupuesto de frame: **33,3 ms a 30 fps** (escenas de campo) y **16,7 ms a 60 fps**.
- VRAM: 6 MiB [V]. Tras los render targets (≈ 750 KiB) quedan unos 5 MiB para texturas calientes; el resto va a
  memoria lineal.

Lo que **no** se sabe y no voy a inventar:
- Rendimiento real del PICA200 (triángulos/s y relleno) con nuestro pipeline.
- Complejidad de las escenas del juego (vértices, lotes de dibujado y etapas TEV por escena).

**Plan de medición:**
1. **Prototipo M0 (ya disponible):** muestra en la pantalla inferior el tiempo de GPU (`C3D_GetDrawingTime`), el
   tiempo de CPU construyendo el frame (`C3D_GetProcessingTime`), el uso del command buffer, los triángulos y
   lotes, los fps mínimos/medios/máximos, la CPU por sección y la memoria (aplicación, lineal, VRAM y heap).
   Prueba de carga: Arriba/Abajo duplica o reduce los cubos (1→64). Ejecutarlo en Old 3DS y New 3DS y
   anotar los resultados en la tabla del apartado 5.
2. **M2 (inventario de recursos):** contar vértices, texturas por formato y etapas TEV de cada modelo del disco
   del usuario, con una herramienta de PC.
3. **M6:** benchmark con una sala real del juego renderizada con el traductor GX→PICA.

## 5. Tabla de mediciones (pendiente de rellenar con hardware real)

| Medida | Old 3DS | New 3DS | Fecha / quién | Lanzador |
|---|---|---|---|---|
| Región APPLICATION (KiB) | — | — | | |
| Uso de la aplicación al arrancar el prototipo (KiB) | — | — | | |
| Lineal libre (KiB) | — | — | | |
| VRAM libre (KiB) | — | — | | |
| Frame medio con 1 cubo (ms) | — | — | | |
| GPU con 64 cubos (ms) | — | — | | |
