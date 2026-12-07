# M2 — Despliegue en hardware y matriz de pruebas (M2-P2 / M2-P3)

Procedimiento para ejecutar el prototipo `xd3ds.3dsx` en una Nintendo 3DS real y registrar evidencias con
[docs/audit/07_plantilla_evidencias_M2.md](audit/07_plantilla_evidencias_M2.md).

**Marcas de confianza:** **[V]** verificado (código del proyecto, herramientas instaladas o documentación
oficial consultada) · **[D]** conocimiento general de la plataforma, no verificado por el proyecto. Si un paso
[D] no coincide con lo que ves en tu consola, **anota lo que veas** y avisa para corregir este documento.

Este proyecto **no** explica cómo instalar un CFW ni distribuye software de terceros.

---

## 1. Requisitos previos

| Requisito | Detalle |
|---|---|
| Consola | Old 3DS (3DS, 3DS XL, 2DS) y/o New 3DS (New 3DS, New 3DS XL, New 2DS XL). Cada modelo se prueba por separado |
| CFW | Una consola con CFW instalado siguiendo una guía reconocida por la comunidad (normalmente Luma3DS) [D]. Anota la versión: aparece en el menú de configuración de Luma3DS, que se abre pulsando **Select al arrancar** [V: README de Luma3DS] |
| Homebrew Launcher | Necesario para lanzar `.3dsx` [D]. En las instalaciones habituales con Luma3DS se abre desde la propia consola (por ejemplo `boot.3dsx` en la raíz de la SD) [D] |
| FBI u otro instalador de CIA | **No hace falta en M2:** el prototipo se distribuye como `.3dsx`, no como `.cia` [V: el Makefile solo genera `.3dsx`] |
| Tarjeta SD | Con espacio libre para `xd3ds.3dsx` (unos 155 KiB en los builds de referencia). Anota la capacidad, la clase y el espacio libre |
| PC | Para compilar o descargar el `.3dsx`, calcular su SHA-256 y, opcionalmente, enviarlo por red con `3dslink` |

### Binarios de referencia

| Hito | Artefacto | Tamaño (bytes) | SHA-256 | Compilador |
|---|---|---:|---|---|
| M2-P0 (histórico) | `xd3ds.3dsx` | 158.324 | `d9700f9f2f302bfae3f4f2eb0aa3e68d45a36542011fa53d22cc0e4033c0c40c` | devkitARM r68 (GCC 16.1.0) |
| M2-P1.1 (referencia actual) | `xd3ds.3dsx` | 158.324 | `4b4bd2115469453b4f1b2f434d6b977e8ae30cb4646314a10177159558d2b01b` | devkitARM r68 (GCC 16.1.0) |

En M2-P1.1 pasaron las 40 comprobaciones del core tanto en ejecución normal como con ASan y UBSan. La
compilación terminó sin avisos ni errores. La segunda auditoría independiente obtuvo **PASS** y el director
técnico aprobó M2-P1.1 y ratificó el cambio N-01 de [los objetivos de fps](audit/05_arquitectura.md#4-perfiles-de-hardware).
Las pruebas físicas en Old 3DS y New 3DS siguen pendientes.

Registra en la plantilla el commit y el hash del binario que vas a ejecutar.

## 2. Obtener el binario y su hash en el PC

```sh
bash tools/build_wsl.sh            # o: make
sha256sum xd3ds.3dsx               # Linux/WSL
shasum -a 256 xd3ds.3dsx           # macOS
```

```powershell
Get-FileHash -Algorithm SHA256 .\xd3ds.3dsx
```

Anota en la plantilla (§1) el commit (`git rev-parse HEAD`), el hash, el tamaño y la fecha y hora de compilación.

## 3. Copiar a la SD

Ruta propuesta: **`/3ds/xd3ds/xd3ds.3dsx`**.

1. Apaga la consola y saca la SD (o usa un lector o un método de transferencia por red de tu CFW).
2. Crea la carpeta `/3ds/xd3ds/` y copia `xd3ds.3dsx` dentro.
3. Expulsa la SD de forma segura antes de retirarla del PC.

Alternativas válidas:

- **`/3ds/xd3ds.3dsx`** directamente en `/3ds/`. El Homebrew Launcher muestra los `.3dsx` de `/3ds/` y de
  sus subcarpetas [D].
- **`3dslink` (sin copiar a la SD):** en el Homebrew Launcher abre el modo de recepción por red (botón **Y**)
  [D] y, desde el PC, ejecuta `3dslink -a <IP de la consola> xd3ds.3dsx`. `3dslink` viene con devkitPro
  [V: `/opt/devkitpro/tools/bin/3dslink`]. En este caso no hay copia en la SD: registra «3dslink» como método de
  carga y el hash del fichero enviado.

Registra en la plantilla la ruta realmente usada.

## 4. Verificar el hash de la copia en la SD

Con la SD montada en el PC (sustituye la letra o el punto de montaje):

```powershell
Get-FileHash -Algorithm SHA256 E:\3ds\xd3ds\xd3ds.3dsx
```

```sh
sha256sum /media/<usuario>/<SD>/3ds/xd3ds/xd3ds.3dsx
```

El hash debe coincidir **exactamente** con el del §2. Si no coincide, **no pruebes**: vuelve a copiar el fichero.
Anota los dos hashes en la plantilla.

## 5. Lanzar

1. Abre el Homebrew Launcher [D].
2. Selecciona **"XD-3DS Prototype"**. Es el título del SMDH [V: `APP_TITLE` en el Makefile], con la descripción
   "Native port foundation - milestone 0".
3. Pulsa A para lanzarlo [D].

Esperado [V: código]: la pantalla superior muestra el cubo de colores girando y la inferior, el HUD de texto.
Si la pantalla queda negra, se cuelga o vuelve al launcher, anótalo como incidencia con la hora.

## 6. Leer el HUD de la pantalla inferior [V: `source/platform/3ds/ui_3ds.c`]

| Línea | Significado |
|---|---|
| `Hardware : Old 3DS` / `New 3DS (804MHz+L2 on)` | Perfil detectado con `APT_CheckNew3DS`. En New 3DS indica que se ha **pedido** el modo 804 MHz + L2 |
| `CPU nom. : … Hz` | Frecuencia **nominal** (constante de libctru), **no medida** |
| `Frame : avg … ms (… fps)` | Media de los últimos 120 frames; FPS calculados a partir de esa media |
| `min … max … ms` | Mínimo y máximo de los últimos 120 frames |
| `dt vsync` | Delta del bucle en unidades de la referencia nominal de 60 Hz. Un delta de 1,00 equivale a un intervalo de aproximadamente 16,67 ms |
| `Elapsed update` / `Elapsed render` | Tiempo transcurrido medio de la última ventana completa de 30 frames. `update` abarca la lectura de entrada y la actualización de la escena. `render` abarca toda la llamada de renderizado, incluidas las esperas y el envío de comandos |
| `GPU` | Tiempo transcurrido de la última cola de comandos completada, hasta la notificación de fin (`C3D_GetDrawingTime`) |
| `Cmd build` | Intervalo de preparación de comandos de citro3d (`C3D_GetProcessingTime`), desde después de las esperas de inicio hasta el cierre de la lista de comandos |
| `Cmdbuf : …% … tris … calls` | Uso del command buffer, triángulos y lotes del último frame |
| `App mem : usada / total KiB` | Región APPLICATION (`osGetMemRegionUsed` / `osGetMemRegionSize`) |
| `Linear` / `VRAM` | KiB libres de memoria lineal y de VRAM |
| `Heap use` | Heap de newlib en uso |
| `Pad`, `Stick`, `C-stick`, `Touch` | Entrada actual (ver la plantilla §5) |
| `Cubes`, `auto-rot` | Estado de la escena |

En citro3d 1.7.1, `C3D_FrameBegin(C3D_FRAME_SYNCDRAW)` espera a la sincronización vertical y a que termine
la cola anterior antes de arrancar el contador de preparación. `C3D_FrameEnd(0)` cierra ese contador antes
del vaciado de caché, la preparación de la transferencia de pantalla y el lanzamiento de la cola.
[Inicio del frame](https://github.com/devkitPro/citro3d/blob/9f21cf7b380ce6f9e01a0420f19f0763e5443ca7/source/renderqueue.c#L163-L177) ·
[Cierre y envío](https://github.com/devkitPro/citro3d/blob/9f21cf7b380ce6f9e01a0420f19f0763e5443ca7/source/renderqueue.c#L197-L240)

El contador `GPU` arranca justo antes de ejecutar la cola y termina en el callback de finalización. Abarca
la limpieza del framebuffer, los comandos gráficos 3D, la transferencia al framebuffer de pantalla y la
latencia hasta que se atiende la notificación de fin. El tiempo de dibujo 3D por separado y la ocupación
efectiva de la GPU requieren medidas específicas.
[Fin de la cola](https://github.com/devkitPro/citro3d/blob/9f21cf7b380ce6f9e01a0420f19f0763e5443ca7/source/renderqueue.c#L44-L50) ·
[Limpieza y transferencia](https://github.com/devkitPro/citro3d/blob/9f21cf7b380ce6f9e01a0420f19f0763e5443ca7/source/framebuffer.c#L71-L100)

`Elapsed render` es una media de 30 frames. `Cmd build` y `GPU` son lecturas puntuales que pueden
corresponder a frames distintos entre sí y respecto a esa ventana.

Controles [V]: **A** activa o desactiva la rotación · **B** reinicia la vista · **Circle Pad** rota ·
**L/R** acercan y alejan · **Arriba/Abajo** duplican o reducen los cubos (de 1 a 64) · **START+SELECT** cierra la app.

Detalles que afectan a la lectura [V]:

- El HUD se redibuja cada 10 frames. Espera **al menos 3 segundos** sin tocar nada antes de fotografiar, para
  que la ventana de 120 frames se llene con la condición actual.
- Un frame de más de 0,5 s (por ejemplo al volver del menú HOME o de Rosalina) no entra en las estadísticas y
  reinicia el reloj del juego.

### Cómo fotografiar (método principal)

1. Usa una cámara o un móvil externo, en vertical y estable, con toda la pantalla inferior en el encuadre y el
   texto legible. Evita reflejos (sin flash, con luz lateral).
2. Haz una foto de la pantalla superior y otra de la inferior por cada condición (1 cubo, 64 cubos).
3. Haz **varias fotos** separadas unos segundos: la media del HUD es el dato, y la variación entre fotos va a
   "Observaciones".
4. Nombra los ficheros con fecha, modelo y condición, guárdalos **fuera del repositorio** y anota la ruta en la
   plantilla §7.

## 7. Capturas desde el CFW (opcional)

Según el README de Luma3DS [V], el menú **Rosalina** se abre por defecto con **L + Abajo + Select** y permite
hacer capturas de pantalla durante el juego. No he verificado ni el nombre exacto de la opción ni la carpeta
donde se guardan: depende de la versión, así que compruébalo en tu consola.

- Este atajo **no** es «L+Select+R»: anota el que funcione en tu versión.
- Advertencia [V: código + README de Luma3DS]: Rosalina lee los botones por sondeo, así que la app puede recibir
  la combinación antes de pausarse. En este prototipo, **L** aleja la cámara y **Abajo** reduce los cubos.
  Comprueba `Cubes` y el zoom tras volver de Rosalina.
- Mientras Rosalina está abierta, la app está en pausa. Al volver, ese frame largo se descarta de las
  estadísticas [V].
- **La foto externa sigue siendo el método principal**: la captura de Rosalina es un complemento.

## 8. Cerrar y recuperar

- **Cierre limpio:** mantener **START+SELECT**. La app sale del bucle y libera la GPU y los buffers [V: código]
  y se espera que vuelva al launcher [D]. Regístralo en la plantilla §5.
- **Botón HOME:** el prototipo usa el bucle de APT de libctru, pero el comportamiento del botón HOME **no se ha
  probado**. Anota qué ocurre.
- **Si se cuelga:** primero prueba las opciones de reinicio de Rosalina, si el menú responde [D]. Si no,
  mantén pulsado **POWER** hasta que la consola se apague (unos segundos) y vuelve a encenderla [D]. Anota la
  incidencia antes de reintentar.

## 9. Secuencias de prueba

**M2-P2 — Smoke test (por modelo):**

1. Verifica el hash en la SD (§4).
2. Lanza la app (§5). Comprueba el cubo y el HUD.
3. Recorre la tabla de entrada de la plantilla §5, control a control.
4. Pulsa Arriba hasta llegar a 64 cubos y Abajo hasta volver a 1. Pulsa A y B.
5. Deja la app 10 minutos con auto-rotación y anota cualquier incidencia.
6. Cierra con START+SELECT.

**M2-P3 — Registro de mediciones y evidencias (por consola y sesión):**

1. Arranca y fotografía el HUD de inmediato (memoria "al arrancar").
2. Con 1 cubo, espera 3 s y haz al menos 3 fotos separadas unos 10 s.
3. Con 64 cubos, igual.
4. Tras unos 10 minutos, fotografía la memoria ("tras la prueba").
5. Transcribe las lecturas de las fotos a una copia de la plantilla 07 y registra allí las condiciones y las
   referencias a las evidencias. La consolidación en el documento 06 corresponde a M2-P4.

### Prueba futura del lector binario (IO-01)

Cuando el lector tenga un punto de ejecución en consola, probar en Old 3DS y New 3DS con buffers sintéticos.
Ejercitar posiciones pares e impares, enteros de 8, 16, 32 y 64 bits y ambos órdenes de bytes en los enteros
multibyte. Para buffers truncados, comprobar el retorno de error y que el cursor, el valor de salida y el
destino de copia conservan sus valores. Registrar el resultado por consola. Prueba pendiente.

## 10. Matriz de pruebas

Estados: **PASS / FAIL / BLOCKED / N/A / sin probar**.

| Modelo | Arranque | UI | Input | 3D | Estabilidad | Memoria | VRAM | CPU/GPU | Frecuencia | Notas |
|---|---|---|---|---|---|---|---|---|---|---|
| Old 3DS | sin probar | sin probar | sin probar | sin probar | sin probar | sin probar | sin probar | sin probar | N/A | C-stick y Z: N/A |
| New 3DS | sin probar | sin probar | sin probar | sin probar | sin probar | sin probar | sin probar | sin probar | sin probar | Frecuencia: solo la nominal |

Criterios orientativos:

- **Arranque:** PASS si aparecen el cubo y el HUD.
- **UI:** PASS si el HUD es legible y se actualiza.
- **Input:** PASS si todos los controles aplicables pasan en la plantilla §5.
- **3D:** PASS si el cubo se dibuja sin artifacts con 1 y con 64 cubos.
- **Estabilidad:** PASS si pasa 10 minutos sin incidencias.
- **Memoria, VRAM y CPU/GPU:** PASS si la lectura está **registrada** con foto. Esto mide la disponibilidad
  del dato, no el rendimiento.
- **Frecuencia:** en New 3DS, PASS si el HUD muestra el modo pedido. No es una medida real de frecuencia.

## 11. Qué NO hacer

- **No inventar medidas** ni rellenar huecos con valores "típicos" o recordados. Si no se mide: «—» y pendiente.
- **No extrapolar de un emulador** (Azahar, Lime3DS u otros): sus resultados no cuentan como hardware para
  rendimiento, memoria ni estabilidad.
- **No dar por bueno un modelo por lo que haga el otro:** Old 3DS y New 3DS tienen CPU, memoria y controles
  distintos.
- No dar por medidas la frecuencia nominal (`CPU nom.`) ni el texto "804MHz+L2 on".
- No probar un `.3dsx` cuyo hash no coincida con el build registrado.
- No subir fotos, vídeos, capturas ni partidas al repositorio (ver [docs/ASSETS_POLICY.md](ASSETS_POLICY.md)).
