# 07 — Plantilla de evidencias de hardware (M2-P2 / M2-P3)

> **No rellenar con estimaciones. Si no se mide, dejar ‘—’ y marcar como pendiente.**
>
> - Registra las comprobaciones de M2-P2 y las mediciones y evidencias de M2-P3 en una copia **por consola y
>   por sesión de prueba**. Guarda cada copia en un archivo aparte (por ejemplo
>   `docs/evidence/M2/<fecha>_<modelo>.md`) y deja esta plantilla vacía.
> - Los resultados de un emulador **no** se registran como hardware. Si se usa uno, indícalo en "Entorno" y
>   marca todas las métricas como "emulador, no válido para M2-P3".
> - Un modelo no se da por bueno por lo que haga el otro: Old 3DS y New 3DS se registran por separado.
> - Procedimiento de despliegue y lectura del HUD: [docs/M2_DEPLOYMENT.md](../M2_DEPLOYMENT.md).

Estado de esta copia: **plantilla vacía (sin datos)**.

---

## 1. Identificación del build

| Campo | Valor |
|---|---|
| Commit (`git rev-parse HEAD`) | — |
| Árbol limpio al compilar (`git status --porcelain` vacío) | — |
| SHA-256 de `xd3ds.3dsx` (PC, tras compilar) | — |
| SHA-256 de `xd3ds.3dsx` (copia en la SD) | — |
| ¿Coinciden los dos hashes? | — |
| Tamaño de `xd3ds.3dsx` (bytes) | — |
| Fecha y hora de compilación (con zona horaria) | — |
| Toolchain (devkitARM / libctru / citro3d) | — |
| Origen del binario (build local / artefacto de CI con nombre y run) | — |

## 2. Entorno de ejecución

| Campo | Valor |
|---|---|
| Modelo exacto (3DS, 3DS XL, 2DS, New 3DS, New 3DS XL, New 2DS XL) | — |
| Perfil (Old / New) | — |
| Perfil que muestra el HUD (línea `Hardware`) | — |
| Región de la consola | — |
| Versión del firmware del sistema | — |
| CFW y versión (p. ej. Luma3DS vX.Y) | — |
| Launcher y versión (p. ej. Homebrew Launcher vX.Y) | — |
| Método de carga (desde la SD / 3dslink) | — |
| Ruta del `.3dsx` en la SD | — |
| Tarjeta SD: capacidad, clase/velocidad y sistema de ficheros | — |
| Espacio libre en la SD | — |
| ¿Emulador? (si lo es: nombre y versión; las métricas no cuentan para M2-P3) | — |

## 3. Condiciones de prueba

| Campo | Valor |
|---|---|
| Perfil gráfico | N/A en el prototipo M0 (no tiene perfiles gráficos) |
| Escena | Escena de prueba del prototipo |
| Número de cubos (línea `Cubes`) | — |
| Auto-rotación (on / off) | — |
| 3D estereoscópico (deslizador) | — (el prototipo dibuja en mono; anotar la posición del deslizador) |
| Duración de la prueba (min) | — |
| Alimentación (batería / cargador) y nivel de batería | — |
| Temperatura ambiente (si se conoce) | — |
| Fecha y hora de la prueba | — |

## 4. Métricas del profiler (HUD de la pantalla inferior)

Lo que el HUD muestra realmente (`source/platform/3ds/ui_3ds.c`), para no registrar datos que no existen:

- **Frame:** media, mínimo y máximo en ms sobre los últimos 120 frames, y FPS calculados a partir de la media.
- **`Elapsed update` / `Elapsed render`:** media del tiempo transcurrido en la última ventana completa de
  30 frames. `render` incluye las esperas de sincronización. El HUD solo da la media.
- **`GPU`:** tiempo transcurrido de la última cola de comandos completada (`C3D_GetDrawingTime`). Incluye
  limpieza del framebuffer, comandos gráficos 3D, transferencia a pantalla y latencia hasta la notificación
  de fin. El tiempo de dibujo 3D por separado y la ocupación efectiva de la GPU requieren medidas específicas.
- **`Cmd build`:** última lectura del intervalo de preparación de comandos (`C3D_GetProcessingTime`).
- Las lecturas puntuales `GPU` y `Cmd build` pueden corresponder a frames distintos entre sí y respecto a
  la ventana de `Elapsed render`.
- **Memoria:** región APPLICATION usada/total, memoria lineal libre, VRAM libre y heap en uso, en KiB.
- **CPU nom.:** frecuencia **nominal** (constante de libctru según el perfil), **no medida**.
- El texto se refresca cada 10 frames.

Usa «Lectura puntual» para las métricas que se muestran sin estadísticas. «N/A» indica que el HUD carece de
ese campo y «—» identifica una lectura pendiente. Anota en «Observaciones» las variaciones entre fotos.

### 4.1 Con 1 cubo

| Métrica | Mín | Media | Máx | Lectura puntual | Nº de fotos o lecturas |
|---|---|---|---|---|---|
| Frame (ms) | — | — | — | N/A | — |
| FPS (según el HUD, a partir de la media) | N/A | — | N/A | N/A | — |
| `Elapsed update` (ms) | N/A | — | N/A | N/A | — |
| `Elapsed render` (ms) | N/A | — | N/A | N/A | — |
| `GPU` (ms transcurridos de la última cola completada) | N/A | N/A | N/A | — | — |
| `Cmd build` (ms, última lectura) | N/A | N/A | N/A | — | — |
| Cmdbuf (%) | N/A | N/A | N/A | — | — |

### 4.2 Con 64 cubos (Arriba hasta el máximo)

| Métrica | Mín | Media | Máx | Lectura puntual | Nº de fotos o lecturas |
|---|---|---|---|---|---|
| Frame (ms) | — | — | — | N/A | — |
| FPS (según el HUD, a partir de la media) | N/A | — | N/A | N/A | — |
| `Elapsed update` (ms) | N/A | — | N/A | N/A | — |
| `Elapsed render` (ms) | N/A | — | N/A | N/A | — |
| `GPU` (ms transcurridos de la última cola completada) | N/A | N/A | N/A | — | — |
| `Cmd build` (ms, última lectura) | N/A | N/A | N/A | — | — |
| Cmdbuf (%) / triángulos / lotes | N/A | N/A | N/A | — | — |

### 4.3 Memoria (lectura al arrancar y tras la prueba)

| Métrica | Al arrancar | Tras la prueba |
|---|---|---|
| App mem usada (KiB) | — | — |
| App mem total, región APPLICATION (KiB) | — | — |
| Lineal libre (KiB) | — | — |
| VRAM libre (KiB) | — | — |
| Heap en uso (KiB) | — | — |

### 4.4 Frecuencia de CPU (New 3DS)

| Campo | Valor |
|---|---|
| Línea `Hardware` (¿muestra "804MHz+L2 on"?) | — |
| Línea `CPU nom.` (Hz) | — |
| ¿Frecuencia **medida** de forma independiente? | No disponible en M0 (el HUD solo muestra el valor nominal) |
| Old 3DS | N/A |

## 5. Entrada probada

Estados: PASS / FAIL / N/A (el modelo no tiene ese control) / sin probar.

| Control | Esperado en el HUD | Estado | Notas |
|---|---|---|---|
| A, B, X, Y | Aparecen en `Pad` | — | |
| L, R | Aparecen en `Pad`; zoom | — | |
| START / SELECT | `ST` / `SEL` en `Pad` | — | |
| D-pad (4 direcciones) | `Up`, `Dn`, `Lt` y `Rt` en `Pad`; Arriba y Abajo cambian `Cubes` | — | |
| Circle Pad | `Stick` cambia entre −1,00 y +1,00 y la escena rota | — | |
| C-stick | `C-stick` cambia (New 3DS); "n/a (Old 3DS)" en Old 3DS | — | Old 3DS: N/A |
| Z (ZL / ZR) | `Z` en `Pad` (New 3DS) | — | Old 3DS: N/A (sin ZL/ZR) |
| Pantalla táctil | `Touch` muestra coordenadas | — | |
| START+SELECT | La app se cierra limpiamente | — | |

## 6. Incidencias

| # | Tipo (cuelgue / artifact / cierre / anomalía) | Cuándo (min:s, acción) | ¿Reproducible? | Evidencia |
|---|---|---|---|---|
| 1 | — | — | — | — |

## 7. Evidencias

| # | Tipo (foto / vídeo / captura de Rosalina) | Ruta del fichero (fuera del repo o en una carpeta ignorada) | Qué muestra |
|---|---|---|---|
| 1 | — | — | — |

Las fotos y los vídeos **no se versionan** (`*.png`, `*.jpg`, … están en `.gitignore`). Si hay que compartirlos,
se usa un enlace externo acordado.

## 8. Observaciones libres

—

---

## 9. Resumen por modelo

Estados: **PASS / FAIL / BLOCKED / N/A** (y "sin probar" mientras no haya sesión).

| Prueba | Old 3DS | New 3DS |
|---|---|---|
| Arranque | sin probar | sin probar |
| UI (HUD legible en la pantalla inferior) | sin probar | sin probar |
| Entrada | sin probar | sin probar |
| Escena 3D (pantalla superior) | sin probar | sin probar |
| Estabilidad (duración sin incidencias) | sin probar | sin probar |
| Memoria (lectura registrada) | sin probar | sin probar |
| VRAM (lectura registrada) | sin probar | sin probar |
| CPU/GPU (lecturas registradas) | sin probar | sin probar |
| Frecuencia (nominal mostrada) | N/A | sin probar |
| Cierre limpio (START+SELECT) | sin probar | sin probar |
