# 08 — Validación funcional del prototipo en Lime3DS

**M2-EMU.1 · 8 de diciembre de 2026 · Completado técnicamente, pendiente de verificación final.**
Codex y Claude obtuvieron 12 PASS cada uno en New 3DS emulado. La auditoría independiente obtuvo
**PASS** y el director técnico autorizó la consolidación. Old 3DS emulado tuvo una comprobación parcial.

| Elemento | Identidad verificada |
|---|---|
| Commit probado | `1f4950227d381e8f042ca82241b81081b3412b55` |
| Emulador | Lime3DS 2119.1, `HEAD-1f7247c`, Windows x86-64, ejecutable GUI `lime3ds.exe` |
| Compilación | WSL, devkitARM r68 (GCC 16.1.0), libctru 2.7.0, citro3d 1.7.1, picasso 2.7.2 y 3dstools 1.3.1 |
| Formato | `xd3ds.3dsx`, 158.324 bytes. Firma `3DSX`, cabecera de 44 bytes, revisión 0 y metadatos `SMDH` dentro del archivo |
| SHA-256 | `4b4bd2115469453b4f1b2f434d6b977e8ae30cb4646314a10177159558d2b01b` |
| Verificación previa | Compilación y enlace sin diagnósticos. 273 comprobaciones del core, 0 fallos. Aislamiento correcto y DCO conforme con 1 excepción histórica |

Codex y Claude compilaron por separado desde copias temporales del mismo commit, sin errores ni
advertencias. Los binarios probados son idénticos byte a byte y coinciden en tamaño y SHA-256 con
la referencia de M2-P1.1.
[Binarios de referencia](../M2_DEPLOYMENT.md#binarios-de-referencia)

## Método y controles

Cada sesión usó una copia idéntica del ejecutable instalado, sus dependencias locales y un
directorio de usuario aislado. La instalación y la configuración global de Lime3DS quedaron
intactas según las verificaciones antes y después. La configuración de prueba
mostró ambas pantallas en vertical y empleó OpenGL. El uso incorporado en el ejecutable documenta
un archivo posicional y la opción `--windowed`. La apertura efectiva del homebrew confirmó el
soporte de `.3dsx` en esa compilación de Lime3DS. Las capturas y los logs de la sesión se
conservan en la coordinación privada.
[Notas de Lime3DS empaquetadas en Flathub](https://github.com/flathub/io.github.lime3ds.Lime3DS/blob/master/io.github.lime3ds.Lime3DS.metainfo.xml) ·
[Integración de Lime3DS en RetroBat](https://github.com/RetroBat-Official/emulatorlauncher/blob/master/emulatorLauncher/Generators/Lime3ds.Generator.cs)

```text
lime3ds.exe --windowed "<ruta-de-xd3ds.3dsx>"
```

Los controles del prototipo son **A** para conmutar la rotación automática, **B** para
reiniciar la escena, **Circle Pad** para rotar, **L** para alejar y **R** para acercar.
**Arriba** duplica y **Abajo** reduce el número de cubos, dentro del rango de 1 a 64.
**START+SELECT** cierra el prototipo. Codex y Claude verificaron X/Y, izquierda/derecha,
START por separado, ZL, C-stick y pantalla táctil en el HUD. Codex verificó también ZR y
SELECT por separado. Ambos probaron la combinación de cierre. C-stick y táctil se
verificaron como entradas de diagnóstico. Cada uno leyó el mapa de teclado de su perfil aislado.
[Entrada 3DS](../../source/platform/3ds/platform_3ds.c) ·
[Escena de prueba](../../source/core/xd_test_scene.c) · [Bucle principal](../../source/main.c)

## Matriz funcional de Codex en New 3DS emulado

| Caso | Procedimiento | Resultado esperado | Observación | Evidencia | Estado |
|---|---|---|---|---|---|
| EMU-01 | Abrir el ejecutable GUI de la instalación portátil. | Ventana operativa de Lime3DS. | Apareció la ventana 2119.1 y el registro mostró el backend OpenGL. | Captura y registro del primer inicio. | PASS |
| EMU-02 | Pasar `xd3ds.3dsx` como archivo posicional. | El cargador acepta el homebrew. | Cargó el archivo y mostró ambas pantallas de la aplicación. | Comando, hash y captura de inicio. | PASS |
| EMU-03 | Esperar a que aparezca el HUD y observar fotogramas sucesivos. | El bucle actualiza la escena y la consola. | El cubo cambió de orientación y el HUD se actualizó. | Capturas de inicio y continuidad. | PASS |
| EMU-04 | Inspeccionar la pantalla superior con 1 y 64 cubos. | Escena de prueba visible. | Aparecieron el cubo inicial y la cuadrícula de 64 cubos sobre fondo azul. | Capturas de ambas cargas. | PASS |
| EMU-05 | Revisar la pantalla inferior. | Consola y HUD legibles. | Aparecieron el modelo, la entrada, los cubos y los campos de diagnóstico. | Captura de ambas pantallas. | PASS |
| EMU-06 | Probar botones, Circle Pad, C-stick y táctil con el mapa del perfil aislado. | El HUD refleja las entradas y A/B controlan la escena. | Se vieron los botones y cambios en ambos sticks, coordenadas táctiles, conmutación por A y reinicio por B. | Capturas de botones, ejes, táctil y reinicio. | PASS |
| EMU-07 | Con rotación automática desactivada, mover el Circle Pad y mantener L y R por separado. | Los ejes giran la vista. L aleja y R acerca. | El cubo cambió de orientación en ambos ejes y de tamaño en las dos direcciones. | Capturas de ejes y de acercamiento y alejamiento. | PASS |
| EMU-08 | Pulsar Arriba hasta el máximo y Abajo hasta el mínimo. | El número de cubos cambia entre 1 y 64 por factores de dos. | El HUD mostró 1, 64, 32 y 1 en los puntos comprobados, con cambios en la escena. | Capturas de la progresión y el retorno. | PASS |
| EMU-09 | Comparar el HUD durante la ejecución y al cambiar la carga. | Métricas visibles y actualización del HUD. | Se mostraron `Elapsed update`, `Elapsed render`, `GPU` y `Cmd build`. Cambiaron `Cmd build`, los triángulos y las llamadas de dibujo. En el contraste capturado, `GPU` se mantuvo en el mismo valor mostrado. | Capturas de 1, 32 y 64 cubos. | PASS |
| EMU-10 | Mantener el primer arranque y muestrear su progreso. | Cinco minutos sin fallos observados. | El mismo proceso siguió operativo 301 s desde la primera captura verificada. La escena continuó girando en las últimas muestras. | Serie de capturas y registro temporal. | PASS |
| EMU-11 | Mantener START+SELECT. | El homebrew sale del bucle y devuelve el control a Lime3DS. | Se observó el regreso al menú del emulador. La ventana siguió respondiendo y se cerró después con código 0. | Capturas anterior y posterior y registro de cierre. | PASS |
| EMU-12 | Abrir el mismo `.3dsx` en un nuevo proceso. | La escena y el HUD vuelven a estar operativos. | El segundo arranque New 3DS emulado reprodujo la escena y el HUD. | Captura y registro del segundo arranque. | PASS |

Claude reprodujo EMU-01 a EMU-12 con sus propias entradas, capturas y registros. Comprobó los
límites de 1 y 64 cubos, los giros y el zoom, el cierre con START+SELECT y un segundo arranque
con respuesta a A. Después de volver al menú, cerró las ventanas del emulador sin obtener sus
códigos de salida. En la primera sesión, su proceso estuvo activo unos 20 minutos en total.
Claude observó el emulador mediante muestreo durante aproximadamente 7,5 minutos. Los 301 segundos
de la matriz corresponden a la sesión separada de Codex.

## Comparación de perfiles

| Perfil seleccionado en Lime3DS | Perfil que mostró el homebrew | Observación |
|---|---|---|
| New 3DS (`is_new_3ds=true`) | `New 3DS (804MHz+L2 on)` | Dos arranques con escena y HUD. Se completó la matriz, incluida la lectura del C-stick. |
| Old 3DS (`is_new_3ds=false`) | `Old 3DS` | Codex y Claude comprobaron arranque con escena y HUD, `C-stick: n/a (Old 3DS)` y regreso al menú con START+SELECT. Claude verificó además que Arriba elevó la carga a dos cubos. |

La prueba Old 3DS cambió el ajuste de modelo únicamente en la copia aislada. El texto nominal del
HUD refleja la rama del prototipo. Lime3DS registró `ConfigureNew3DSCPU` como servicio sin
implementar, de modo que la indicación de 804 MHz y L2 queda sin confirmar como capacidad emulada.

## Memoria de aplicación (L-EMU-01)

Las capturas de Codex y de Claude en New 3DS emulada muestran `App mem: 126976 / 98304 KiB used`.
Son 124 MiB comunicados como utilizados y 96 MiB comunicados como capacidad de la región de
aplicación. El numerador supera al denominador en 28 MiB, con una utilización aparente del
129,17 %. En Old 3DS emulada, Claude observó `98304 / 98304 KiB used`.

La capa 3DS obtiene el uso mediante `osGetMemRegionUsed(MEMREGION_APPLICATION)` y el tamaño
mediante `osGetMemRegionSize(MEMREGION_APPLICATION)`. El HUD convierte ambos valores de bytes a
KiB mediante división entera por 1024 y los presenta en el orden uso/tamaño. Las cifras
documentan una incoherencia en las lecturas de esa sesión emulada. Quedan sin confirmar su causa
interna, el consumo real del port y la capacidad física de la consola.
[Consultas de memoria](../../source/platform/3ds/platform_3ds.c) ·
[Presentación en el HUD](../../source/platform/3ds/ui_3ds.c)

**Requisito de M2-P2.** Comprobar en Old 3DS y New 3DS físicas que ambas consultas de la región
de aplicación son coherentes y que el uso comunicado no excede el tamaño comunicado. Registrar
las dos lecturas y el modelo en las evidencias físicas de M2-P3.

## Profiler y alcance

- `Elapsed` es tiempo transcurrido medio de la última ventana completa de 30 fotogramas. En render
  incluye las esperas que suceden durante la llamada.
- `GPU` es tiempo transcurrido de la última cola de comandos completada. La ocupación efectiva de la
  GPU queda sin medir.
- `Cmd build` es la última lectura del intervalo de preparación de comandos. Sus muestras, las de
  `GPU` y la media de `Elapsed` pueden corresponder a fotogramas distintos.

En la auditoría, `Cmd build`, los triángulos y las llamadas de dibujo variaron al cambiar la carga.
`GPU` se mantuvo en 0,12 ms en las capturas comparadas por Claude. `Elapsed` comprende tiempo
transcurrido y esperas. Los aproximadamente 60 FPS observados por Claude describen la sesión de
Lime3DS en PC. La ocupación de GPU, el coste puro de CPU, el rendimiento y la compatibilidad en
hardware físico quedan sin validar.

Los registros de estas sesiones contienen incidencias al leer el ID de título del `.3dsx` y por
archivos de guardado y certificado HTTP `ClCertA` ausentes en el perfil aislado. El prototipo
cargó la escena y el HUD y completó la matriz en esas sesiones. Quedan pendientes el arranque
físico y las mediciones de M2-P2 y M2-P3, además del cierre documental de M2-P4.
[Definiciones del profiler](../M2_DEPLOYMENT.md) ·
[Plantilla para hardware físico](07_plantilla_evidencias_M2.md)
