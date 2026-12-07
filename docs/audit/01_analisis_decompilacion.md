# 01 — Análisis de la decompilación disponible

Fecha de la auditoría: 2026-12-06. Las cifras salen de clones superficiales (`git clone --depth 1`) hechos
ese día. Los conteos son reproducibles con los comandos del apéndice.

**Nota de alcance (2026-12-07, IO-02.1-R1).** Los resultados de esta auditoría conservan el alcance de
las configuraciones indicadas, principalmente `GXXE01`. La demo `NXXJ01` y la edición japonesa comercial
`GXXJ01` tienen identificadores distintos. `GXXP01` es el objetivo inicial del port. `GXXE01` es la
referencia prioritaria para contrastar el decomp con un ejecutable de revisión compatible. Las cabeceras
verificadas en R1 acreditan la región y revisión declaradas de cada disco. El matching y la equivalencia
de ejecutables siguen pendientes. [Comparación regional](../formats/03_regional_disc_comparison.md)

## 1. Hallazgo principal: hay dos decompilaciones, y el PC Port usa la otra

| | TeamOrre/xd-decomp (citada en CLAUDE.md) | imyourhuckleberryponcho/Pokemon-XD-Decomp |
|---|---|---|
| Licencia | CC0 1.0 | CC0 1.0 |
| Versiones objetivo | `GXXE01` (USA), `NXXJ01` (demo JP) | `GXXE01` (USA) |
| Ficheros C/C++ de juego | 8 ficheros, **3.517 líneas** (`src/app/hero`, `kaisuu`, `pokemon`) | **~254.000 líneas** de juego (`src/game/pxdvs` 225.980, `src/game/maximum` 27.928) |
| Total C/C++ en `src/` | 3.517 de juego (más el SDK en `libs/`) | 431.769 (incluye SDK Dolphin 66.746, MusyX 7.644, GBA 282) |
| Estado declarado | `configure.py`: 186 objetos *Matching*, 3 *Equivalent*, 551 *NonMatching* | README (actualizado el 2026-12-03): 85,9 % del código coincide, 53,2 % enlazado, **83,6 % del código de juego coincide**, 100 % SDK/runtime |
| Juego (por librería) | `xd_app`: 3/235 objetos coinciden (solo `kaisuu`); `xd_GSAPI`: 0/116; `xd_app_pokemon`: 0/57; `menu`: 0/76 | Ver `docs/port/match_status.tsv` (13.183 filas) |
| Documentación para ports | No | Sí: `docs/port/` (punteros en u32, lecturas de reloj, guardado, comandos de script, flags, tablas de datos) |
| Usado por el PC Port | No | **Sí** (`tools/sync_decomp.py` toma una instantánea de este repositorio) |

**Conclusión:** TeamOrre/xd-decomp está en una fase temprana. Sirve para nombres de símbolos (21.539 líneas en
`symbols.txt`) y particiones (3.756 líneas en `splits.txt`), pero no aporta código de juego portable. La base
de código real para un port es **Pokemon-XD-Decomp**. Propongo añadirla como tercera referencia en CLAUDE.md
(no lo he cambiado: es decisión vuestra).

## 2. Estructura de Pokemon-XD-Decomp

```
src/
  game/pxdvs/app/     lógica del juego (fight, waza, pokemon, floor, menu, script, item, people, ...)
  game/pxdvs/GSAPI/   motor de Genius Sonority: GSgfxM, GSmodel, GStexture, GSparticle, GSsnd,
                      GSfsys, GSthread, GSmemman, GSScript, GScolsys, GSmath, GSdvd, ...
  game/maximum/       baselib "sysdolphin" (HSD, la biblioteca de HAL Laboratory): heaps, objetos, animación
  dolphin/            SDK de Nintendo GameCube (os, gx, ax, ar, dsp, dvd, card, pad, vi, mtx, ...)
  musyx/              runtime de audio MusyX
  PowerPC_EABI_Support/, runtime_libs/   MSL C y runtime de CodeWarrior
```

Módulos de juego relevantes (`src/game/pxdvs/app/`): `fight` (combate), `fight/fightTrainerAi` (IA), `waza`
(movimientos), `pokemon`, `kouka` (efectos), `joutai` (estados), `zokusei` (tipos), `tenkou` (clima),
`floor` (escenarios y eventos), `script`, `menu`, `item`, `gamedata` y `memcard` (guardado), `hero`,
`people`, `evolution`, `reliveHall`, `wazaSequence` (animaciones de movimientos), `battleGrid`, `sound`.

## 3. Datos técnicos extraídos del código (con evidencia)

| Dato | Valor | Fuente |
|---|---|---|
| Tamaño de las secciones de `main.dol` | `.text` 2.962 KiB, `.data` 1.170 KiB, `.bss` 798 KiB, `.rodata` 72 KiB; **total 4,92 MiB** | Calculado sobre `config/GXXE01/symbols.txt` (máximo de dirección + tamaño por sección) |
| Arena de memoria del juego en retail | Desde el final de `.sbss2` (0x804EFD84) hasta `OSSetArenaHi(0x817ED780)`: **≈ 19,0 MiB** | `src/game/main.cpp:81-85` |
| Memoria principal emulada en el PC Port | MEM1 = 0x01800000 (24 MiB) | PC Port `platform/sdk/gc_memory.cpp:247` |
| ARAM | Se inicializa con `ARInit(aramMemArray, 2)` y `ARQSetChunkSize(0x8000)`; se usa sobre todo para audio | `src/game/main.cpp:125-128` |
| Temporización | Según la lectura del decomp, el delta expresa el tiempo transcurrido entre lecturas del reloj en múltiplos de un periodo nominal. Con una referencia de 60 Hz, intervalos de 1/60 s y 1/30 s dan 1,0 y 2,0 | `GSgfxM/video.cpp:298, 800-802`; `docs/port/time_reads_summary.md` (359 lecturas de reloj revisadas) |
| Punteros en enteros de 32 bits | 97 sitios donde un puntero pasa por un `u32`/`s32`, y 737 filas en `u32ptr_slots.tsv` | `docs/port/ptr_in_u32.md`, `docs/port/u32ptr_slots.tsv` |
| Hilos | `GSthread`: cambio cooperativo de tareas (el PC Port usa corrutinas con 24 tareas y pilas de 512 KiB, más una principal de 4 MiB) | PC Port `engine/gs/gsthread_coro_posix.cpp` |
| Adaptaciones para ports ya incluidas en el decomp | Macro `PC_PTR(...)` para direcciones fijas de GameCube | `src/game/main.cpp:78` |

**Verificación pendiente para la integración.** Identificar la versión, la región y el modo de vídeo activo
de la copia original. Contrastar la lectura del código con el comportamiento observado y registrar por
separado la frecuencia de presentación (imágenes nuevas por segundo), la sincronización del render con el
refresco vertical de la salida de vídeo y la cadencia de actualización de la lógica. Para determinar la
frecuencia de simulación hacen falta evidencias del comportamiento, además de la región. La referencia de
60 Hz del prototipo escala el delta de la escena de prueba, que se actualiza una vez por vuelta del bucle.

## 4. Calidad y riesgos de la decompilación

1. **Funciones que no coinciden byte a byte (~14 % del código de juego).** Pueden comportarse distinto del
   original. `docs/port/nonmatching_by_area.md` las ordena por área; en "Battle logic" hay 109 funciones por
   debajo del 100 % (por ejemplo `fightTrainerAi_SelComboPartner` al 90,7 %). Para un port fiel es un riesgo
   real: hay que validar el combate con trazas de referencia.
2. **"Matching" significa idéntico compilado con MWCC para PowerPC**, no que sea portable. El código asume big
   endian, punteros de 32 bits, la ABI de CodeWarrior y direcciones de memoria fijas de GameCube.
3. **Licencia:** los dos decomps se declaran CC0. Eso no elimina los derechos de Nintendo, The Pokémon Company y
   Genius Sonority sobre el programa original del que deriva el código. **Recomendación:** igual que hace el PC
   Port, no copiar el código del decomp en nuestro repositorio. Que cada usuario lo descargue y genere una
   instantánea local con una herramienta (`tools/sync_decomp.py`, pendiente).
4. **Requiere una copia del juego.** Para compilar el decomp hace falta el `main.dol` del usuario. Los recursos
   (modelos, texturas, audio, textos) están en el disco y nunca deben entrar en el repositorio.

## Apéndice: comandos usados

```sh
git clone --depth 1 https://github.com/TeamOrre/xd-decomp.git
git clone --depth 1 https://github.com/imyourhuckleberryponcho/Pokemon-XD-Decomp.git
grep -oE 'Object\((Matching|NonMatching|Equivalent)' xd-decomp/configure.py | sort | uniq -c
find Pokemon-XD-Decomp/src \( -name '*.c' -o -name '*.cpp' \) | xargs cat | wc -l
# Tamaños de sección: script Python sobre config/GXXE01/symbols.txt (patrón "= .sec:0xADDR; ... size:0xSZ")
```
