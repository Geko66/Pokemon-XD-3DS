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
| Cadencia de presentación | La referencia describe límites de presentación en el campo, el mapa del mundo, las demos de movimientos y los menús de script. La cadencia efectiva queda por comprobar | [D] `docs/port/time_reads_summary.md` del decomp |

Si se presenta una imagen nueva cada dos VSync, un modo de vídeo con VSync a 60 Hz da 30 fps y uno con VSync
a 50 Hz da 25 fps. Esas cifras se deducen de esa condición. Para caracterizar la temporización original hay
que identificar la versión, la región y el modo de vídeo, y comprobar por escena la frecuencia de VSync, la
frecuencia de presentación y la frecuencia de actualización de la lógica. Los 30 fps de CLAUDE.md son un
objetivo técnico provisional para el port. [Criterios de verificación](01_analisis_decompilacion.md#3-datos-técnicos-extraídos-del-código-con-evidencia)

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
- Presupuesto por imagen presentada a cadencia uniforme: **40,0 ms a 25 fps**, **33,3 ms a 30 fps** y
  **16,7 ms a 60 fps**.
- VRAM: 6 MiB [V]. Tras los render targets (≈ 750 KiB) quedan unos 5 MiB para texturas calientes; el resto va a
  memoria lineal.

Lo que **no** se sabe y no voy a inventar:
- Rendimiento real del PICA200 (triángulos/s y relleno) con nuestro pipeline.
- Complejidad de las escenas del juego (vértices, lotes de dibujado y etapas TEV por escena).

**Plan de medición:**
1. **Prototipo M0 (ya disponible):** muestra el tiempo de la última cola de GPU completada, el tiempo de
   preparación de comandos, el uso del command buffer, los triángulos y lotes, el tiempo de frame
   (mínimo, medio y máximo), los fps derivados de la media, los tiempos transcurridos por sección y la memoria.
   Con Arriba/Abajo se varía la carga entre 1 y 64 cubos. Durante M2-P3, las lecturas de Old 3DS y New 3DS
   se registran en copias de [la plantilla 07](07_plantilla_evidencias_M2.md) por consola y sesión.
2. **M2 (inventario de recursos):** contar vértices, texturas por formato y etapas TEV de cada modelo del disco
   del usuario, con una herramienta de PC.
3. **M6:** benchmark con una sala real del juego renderizada con el traductor GX→PICA.

**Investigación pendiente**

- **I-01 (M6).** Medir el coste del vaciado completo de la caché del heap lineal que `C3D_FrameEnd(0)`
  solicita por frame. [Vaciado de caché en citro3d 1.7.1](https://github.com/devkitPro/citro3d/blob/9f21cf7b380ce6f9e01a0420f19f0763e5443ca7/source/renderqueue.c#L207-L216)
- **I-03.** Comprobar en ARM11 si la lectura del contador `u64` puede coincidir con una escritura del
  callback y observar un valor parcial. Investigar también la correspondencia por frame entre el
  tiempo de cola, el intervalo de preparación de comandos y la media de render. [Actualización en el callback](https://github.com/devkitPro/citro3d/blob/9f21cf7b380ce6f9e01a0420f19f0763e5443ca7/source/renderqueue.c#L44-L50) · [Contador en libctru 2.7.0](https://github.com/devkitPro/libctru/blob/v2.7.0/libctru/include/3ds/os.h#L134-L139)

## 5. Consolidación de mediciones (M2-P4, pendiente)

La tabla se rellenará en M2-P4 con los resultados de hardware registrados en M2-P3.

| Medida | Old 3DS | New 3DS | Fecha / quién | Lanzador |
|---|---|---|---|---|
| Región APPLICATION (KiB) | — | — | | |
| Uso de la aplicación al arrancar el prototipo (KiB) | — | — | | |
| Lineal libre (KiB) | — | — | | |
| VRAM libre (KiB) | — | — | | |
| Frame medio con 1 cubo (ms) | — | — | | |
| Tiempo de cola de GPU con 64 cubos (ms) | — | — | | |
