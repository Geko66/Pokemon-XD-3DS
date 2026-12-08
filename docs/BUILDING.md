# Compilación y pruebas

## 1. Requisitos

| Componente | Versión verificada en local (2026-12-06) | Notas |
|---|---|---|
| devkitARM | r68 (GCC 16.1.0) | Paquete `devkitARM` de dkp-pacman |
| libctru | 2.7.0 | |
| citro3d | 1.7.1 | |
| picasso | 2.7.2 | Ensamblador de shaders PICA200 |
| 3dstools | 1.3.1 | `3dsxtool`, `smdhtool` |
| Compilador de C del PC | gcc de Ubuntu (WSL) | Solo para las pruebas del core |

Instalación de devkitPro: https://devkitpro.org/wiki/Getting_Started (grupo `3ds-dev`).

La CI usa la imagen Docker oficial `devkitpro/devkitarm:20260610` (ver `.github/workflows/ci.yml`). **Las
versiones de esa imagen pueden no coincidir con las de la tabla.** La CI las imprime en el log y las guarda en
`toolchain-versions.txt` dentro del artefacto.

## 2. Compilar

Linux, macOS o WSL, con `DEVKITPRO` y `DEVKITARM` definidos:

```sh
make              # genera xd3ds.3dsx (y xd3ds.smdh, xd3ds.elf, build/xd3ds.map)
make clean
```

Atajo que exporta las variables y además ejecuta las pruebas:

```sh
bash tools/build_wsl.sh
bash tools/build_wsl.sh clean
```

Windows con WSL (Ubuntu con devkitPro en `/opt/devkitpro`), desde la carpeta del proyecto:

```powershell
wsl -d Ubuntu -- bash tools/build_wsl.sh
```

Nota: la plantilla de devkitPro aplana los nombres de los objetos, así que **cada fichero fuente debe tener un
nombre único** en todo `source/`.

## 3. Pruebas

| Prueba | Comando | Qué demuestra | Qué NO demuestra |
|---|---|---|---|
| Pruebas del core en el PC | `make test` (o `make -C tests`) | La lógica portable de `source/core/` es correcta con gcc del PC y `-Werror` | Nada sobre ARM11 ni sobre el hardware |
| Firma DCO | `bash tools/check_dco.sh origin/main..HEAD` | Comprueba los `Signed-off-by` del rango e informa de la excepción histórica documentada | Nada sobre el código |
| Aislamiento del core | `bash tools/check_core_isolation.sh` | `source/core`, `main.c`, las interfaces de `source/platform/*.h` y `tests/` no incluyen libctru ni citro3d | Que la abstracción sea correcta |
| Compilación para 3DS | `make` | El código compila y enlaza para ARM11 y produce un `.3dsx` con cabecera válida | **Que arranque o funcione en una 3DS** |

Las pruebas del core se compilan con el gcc del PC, que no tiene libctru. Por tanto, también demuestran en la
práctica que el core no depende de la plataforma.

## 4. Ejecutar en una consola (manual, sin automatizar)

1. Copia `xd3ds.3dsx` a `sdmc:/3ds/` y ábrelo desde el Homebrew Launcher, o usa `3dslink xd3ds.3dsx` (la
   consola debe estar en modo de recepción con Y en el Homebrew Launcher).
2. Registra las lecturas de la pantalla inferior en una [copia de la plantilla 07](audit/07_plantilla_evidencias_M2.md)
   según [el procedimiento de M2](M2_DEPLOYMENT.md). Incluye el modelo de consola, la fecha y el lanzador.
3. Un emulador (Azahar, Lime3DS, ...) sirve para comprobar que arranca, **pero no para medir rendimiento ni
   memoria**: sus resultados no se anotan como mediciones de hardware.

## 5. Integración continua

`.github/workflows/ci.yml` ejecuta estos jobs en cada push y pull request:

0. **dco** (solo en pull requests). `tools/check_dco.sh base..head` comprueba que cada commit del rango,
   incluidos los merges, lleva un `Signed-off-by:` con el correo del autor. La excepción histórica está
   documentada en [CONTRIBUTING.md §8](../CONTRIBUTING.md#8-firma-de-origen-dco).
1. **core-isolation:** `tools/check_core_isolation.sh`. Cada violación se marca con una anotación de error
   (fichero y línea).
2. **core-tests:** `make -C tests` con `-Werror`, y un resumen en la página del run.
3. **build-3ds:** compila en el contenedor de devkitPro, falla si hay warnings, comprueba la cabecera `3DSX` y
   sube el artefacto `xd3ds-<sha>` (`.3dsx`, `.smdh`, `.elf`, mapa del enlazador, log y versiones). Se conserva
   30 días.

La CI **no ejecuta** el programa. Un run en verde no valida Old 3DS ni New 3DS.

## 6. Lector binario portable

`XdBinaryReader` toma prestado un buffer y mantiene un cursor en bytes. El llamador mantiene la memoria
legible e inmutable durante el uso e indica su tamaño real. Las lecturas de enteros ensamblan los bytes
en el orden indicado por `_be` o `_le`, con independencia de la alineación del buffer y del orden del host.
`read_u8` consume un byte. Los desplazamientos y las lecturas pueden dejar el cursor justo al final.

Las operaciones devuelven `true` si tienen éxito. Un fallo conserva el cursor y las salidas. Como excepción,
una inicialización inválida invalida el lector suministrado. Usa `NULL` como buffer solo para un tamaño de
cero. Las consultas y las lecturas de enteros requieren salidas no nulas. Las copias positivas requieren un
destino válido, capacidad suficiente y memoria separada del buffer de entrada y del lector. Una copia de cero
bytes sobre un lector válido acepta cualquier capacidad y un destino nulo. La validez real de los punteros y
el tamaño de sus regiones de memoria son responsabilidad del llamador.

Este ejemplo lee el entero sintético `0x1234` desde la posición 1.

```c
#include "core/xd_binary_reader.h"

bool read_synthetic_word(uint16_t *word)
{
    const unsigned char sample[] = {0xa5, 0x12, 0x34};
    XdBinaryReader reader;
    return xd_binary_reader_init(&reader, sample, sizeof(sample)) &&
           xd_binary_reader_skip(&reader, 1) &&
           xd_binary_reader_read_u16_be(&reader, word);
}
```

Los Makefiles de PC y 3DS compilan el módulo mediante sus reglas existentes para `source/core/*.c`.
En 3DS, la regla de `xd_binary_reader.o` añade `-mno-unaligned-access` solo a ese objeto. Con devkitARM r68
(GCC 16.1.0), `arm-none-eabi-objdump -dr build/xd_binary_reader.o` mostró que las lecturas de 16 bits
pasaron de `ldrh` sobre el buffer a dos `ldrb`. Las siete funciones de lectura de enteros del objeto
resultante cargan el buffer mediante `ldrb`. La copia llama a `memcpy` de newlib, cuya ruta para punteros
desalineados también usa cargas de byte. La alineación natural sigue aplicando a la estructura del lector y a
las salidas tipadas del llamador. El coste de `uintmax_t` en ARM11 y la validación en consola quedan
pendientes. [Prueba futura del lector en consola](M2_DEPLOYMENT.md#prueba-futura-del-lector-binario-io-01)

En 3DS se genera `build/xd_binary_reader.o`. El enlazador descarta sus funciones del ELF del prototipo hasta
que tengan un consumidor. Las pruebas de PC enlazan y ejercitan el lector.
El lector trabaja sobre memoria y puede compartirse con futuros lectores de formatos y con el extractor de
PC. Las capas que los usen serán responsables de cargar los bytes y validar la estructura de cada formato.
