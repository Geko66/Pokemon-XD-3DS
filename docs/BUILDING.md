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
| Firma DCO | `bash tools/check_dco.sh main..HEAD` | Cada commit del rango lleva un `Signed-off-by` que coincide con su autor | Nada sobre el código |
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

0. **dco** (solo en pull requests): `tools/check_dco.sh base..head` exige en cada commit (salvo merges) una
   línea `Signed-off-by:` cuyo email coincida con el del autor.
1. **core-isolation:** `tools/check_core_isolation.sh`. Cada violación se marca con una anotación de error
   (fichero y línea).
2. **core-tests:** `make -C tests` con `-Werror`, y un resumen en la página del run.
3. **build-3ds:** compila en el contenedor de devkitPro, falla si hay warnings, comprueba la cabecera `3DSX` y
   sube el artefacto `xd3ds-<sha>` (`.3dsx`, `.smdh`, `.elf`, mapa del enlazador, log y versiones). Se conserva
   30 días.

La CI **no ejecuta** el programa. Un run en verde no valida Old 3DS ni New 3DS.
