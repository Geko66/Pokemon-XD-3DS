# 05 — Propuesta de arquitectura para Old 3DS y New 3DS

## 1. Decisión estratégica

| Opción | Descripción | Ventajas | Inconvenientes |
|---|---|---|---|
| **A. Port basado en el decomp (recomendada)** | Recompilar el código original para ARM11 y sustituir el SDK Dolphin por un *shim* sobre libctru, citro3d y NDSP (la misma estrategia que el PC Port) | Fidelidad máxima: la lógica de combate, scripts, IA y menús es la original. No hay que inventar nada del motor. Se aprovecha el trabajo del decomp y del PC Port | Depende de la calidad del decomp (~14 % del código de juego no coincide). Puede ser lento en Old 3DS. Necesita la copia del usuario para compilar |
| B. Motor nuevo con el decomp como referencia | Reescribir los sistemas usando el decomp como especificación | Libertad para optimizar | Enorme cantidad de trabajo y alto riesgo de inventar comportamiento, lo que CLAUDE.md §6 prohíbe |

**Propuesta:** opción A como base, con **reimplementaciones locales y documentadas** solo donde el hardware lo
exija: renderizador (GX→PICA), audio (MusyX→NDSP) y E/S. Cada reimplementación conserva la API original del
SDK, para que el código del juego no cambie.

## 2. Capas

```
 ┌───────────────────────────────────────────────────────────────────────────┐
 │ game/  (instantánea LOCAL del decomp, no se versiona)                     │
 │   app/ (BATTLE, POKEMON, UI, eventos)  GSAPI/ (motor GS)  maximum/ (HSD)  │
 │   musyx/ runtime                                                          │
 ├───────────────────────────────────────────────────────────────────────────┤
 │ port/xd/   pegamento de XD: parches (.patch), endianness de datos,        │
 │            tablas del disco, arranque, lista de compilación               │
 ├───────────────────────────────────────────────────────────────────────────┤
 │ sdk_shim/  API del SDK Dolphin implementada sobre interfaces propias      │
 │   os/ (arena, heaps, tiempo, hilos, mensajes)  dvd/ → STORAGE             │
 │   gx/ → GRAPHICS (gx_pica: estado GX, TEV→TexEnv, caché de texturas)      │
 │   ax/ar/dsp/ → AUDIO (voces MusyX → NDSP)  pad/ → input  card/ → saves    │
 │   vi/ → present/vsync   mtx/ (PSMTX en C/VFP)                             │
 ├───────────────────────────────────────────────────────────────────────────┤
 │ core/      propio: reloj (dt en vsync), profiler, presupuestos de         │
 │            memoria, registro, gestor de recursos           ← YA INICIADO  │
 ├───────────────────────────────────────────────────────────────────────────┤
 │ platform/  interfaces (xd_platform.h, xd_gfx.h, xd_ui.h, ...)  ← INICIADO │
 │   3ds/     única capa que incluye <3ds.h> y <citro3d.h>                   │
 └───────────────────────────────────────────────────────────────────────────┘
 tools/  (Python, en PC): identificar región y revisión, verificar la imagen, extraer FSYS, convertir
         texturas a formatos PICA, empaquetar en sdmc:/3ds/xd3ds/  — los recursos nunca entran en git
```

**Alcance regional actualizado (2026-12-07, IO-02.1-R1).** El diseño de E/S prevé una vista lógica común
para ISO y CISO con IO-01. El extractor futuro contempla `GXXP01`, `GXXE01` y `GXXJ01`. El port arranca
por `GXXP01` con un único motor y diferencias regionales gestionadas mediante datos, configuraciones o
adaptaciones justificadas. La referencia de verificación del decomp conserva su alcance por región y
revisión. [Comparación regional](../formats/03_regional_disc_comparison.md)

Correspondencia con los subsistemas de CLAUDE.md §4:

| CLAUDE.md | Implementación |
|---|---|
| CORE | `source/core/` (propio) y bucle principal del juego (original, `GSgapp`/`pokecolo`) |
| GRAPHICS | `sdk_shim/gx` + `platform/3ds/gfx_*` (citro3d); modelos y animación originales (`GSmodel`, HSD) |
| BATTLE, POKEMON | Código original del decomp, sin reimplementar |
| AUDIO | Runtime MusyX original y `sdk_shim/ax` → `platform/3ds/audio_ndsp` |
| UI | Código original de menús + capa de adaptación a 400×240 / pantalla inferior |
| STORAGE | `sdk_shim/dvd`, `sdk_shim/card`, `platform/3ds/fs_*`, gestor de recursos en `core/` |
| PLATFORM | `source/platform/3ds/` |

## 3. Reglas de la arquitectura

1. **Solo `source/platform/3ds/` incluye cabeceras de libctru y citro3d.** El prototipo ya lo cumple (comprobado
   con `grep`: `source/core` y `source/main.c` solo mencionan citro3d en comentarios).
2. **Un único `.3dsx`** para los dos perfiles. El perfil se detecta en tiempo de ejecución (`APT_CheckNew3DS`).
3. **La lógica del juego es idéntica en ambos perfiles.** Las diferencias se limitan a la capa de plataforma y a
   los ajustes de calidad gráfica.
4. **El código del decomp se modifica lo menos posible.** Los cambios necesarios se guardan como parches
   numerados en `port/xd/patches/`, con justificación. Los fallos de lógica se corrigen en el decomp (upstream).
5. **Sin asignaciones de memoria por frame** en la capa de plataforma; presupuestos por subsistema.

## 4. Perfiles de hardware

| Aspecto | Old 3DS (base obligatoria) | New 3DS (mejoras opcionales) |
|---|---|---|
| CPU | 268 MHz [V: `SYSCLOCK_ARM11`] | 804 MHz + L2 con `osSetSpeedupEnable(true)` [V: lo activa el prototipo] |
| Núcleos | Núcleo 0 para el juego; núcleo 1 limitado y compartido con el sistema [D] | Núcleo 2 adicional para trabajo auxiliar (audio, descompresión) [D] |
| Objetivo de fps | Evaluar la viabilidad de 30 fps estables como objetivo provisional (CLAUDE.md §8) | Evaluar el mismo objetivo con el margen del hardware. Considerar 60 fps donde lo respalde la cadencia original verificada para la versión y el modo de vídeo |
| 3D estereoscópico | Desactivado | Opcional: duplica el coste de dibujado |
| Calidad | Texturas reducidas si hace falta; partículas según el presupuesto | Texturas a resolución completa |
| Memoria de aplicación | La reporta el prototipo (`osGetMemRegionSize`) [M] | Ídem [M] |

## 5. Decisiones abiertas (requieren vuestro criterio)

1. ¿Se añade Pokemon-XD-Decomp como referencia oficial en CLAUDE.md?
2. Licencia de nuestro repositorio (código propio): MIT, zlib o GPL. Debe ser compatible con el MIT del PC Port.
3. Entrega de recursos: (a) extracción previa a la SD con una herramienta de PC (más simple y rápida en
   ejecución) o (b) lectura directa de la ISO desde la SD (menos pasos para el usuario, más coste de E/S).
4. Botón Z y C-stick en Old 3DS: pantalla táctil, combinaciones de botones o Circle Pad Pro.
5. Usos de la pantalla inferior: menú, mapa, información de combate o consola de depuración.
