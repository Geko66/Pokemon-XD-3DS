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

## 7. Lector posicionado de PC (IO-03.1)

`tools/extractor` define las bibliotecas C11 de lectura y su adaptador al lector binario
de IO-01. Compila el archivo original de `source/core`. CMake **3.21** es el mínimo
porque incorporó el generador Visual Studio 17 2022. Configure y compile en un
directorio distinto al árbol de fuentes. CTest solo usa archivos sintéticos.
[Generador Visual Studio 17 2022](https://cmake.org/cmake/help/latest/generator/Visual%20Studio%2017%202022.html)

En Linux, desde la raíz y con `build_dir` definido fuera del repositorio:

```sh
cmake -S tools/extractor -B "$build_dir" -G 'Unix Makefiles' \
  -DCMAKE_C_COMPILER=gcc -DCMAKE_BUILD_TYPE=Debug
cmake --build "$build_dir"
ctest --test-dir "$build_dir" --output-on-failure -E '^source\.linux_'
```

Use un directorio diferente para cada compilador, configuración y sanitizador.
Repita con `clang` y `Release`. Los builds de verificación admiten
`-DXD_EXTRACTOR_SANITIZER=address` o `-DXD_EXTRACTOR_SANITIZER=undefined`.
Para las pruebas Linux de permisos y leases es obligatorio el lanzador aislado.
El director ratificó la cuenta sin privilegios `xd3ds-test`. La cuenta por sí sola
puede acceder a montajes de Windows si se usa fuera de esta sesión. Desde la raíz
del repositorio, el operador inicia el lanzador como root de WSL. El proceso de
pruebas ejecuta como `xd3ds-test` y la sesión prepara las ocho configuraciones.

```sh
bash tools/extractor/tests/io/run_linux_isolated.sh "$(pwd -P)"
```

El lanzador usa namespaces privados de montaje, PID y red y una raíz temporal en
ext4. Prepara una copia de fuentes y un fixture sintético ajeno, expone las
herramientas Linux en solo lectura y deja fuera el repositorio original, la
coordinación, los montajes de Windows y las rutas de interoperabilidad de WSL. Cierra los
descriptores heredados salvo la entrada nula y los canales de salida. El proceso
de pruebas verifica UID, GID, capacidades, `NoNewPrivs`, raíz, montajes, red y
descriptores desde dentro de la sesión. La configuración global, las cuentas y
los permisos del sistema se conservan. Se elimina el directorio temporal al salir.
Si el aislamiento no se acredita, el lanzador falla. El ámbito de esta protección
es la ejecución del código de pruebas revisado. Root de WSL y el administrador
de Windows pueden iniciar procesos fuera de ella.

**L-F-01 de IO-03.1.** La auditoría pudo crear un socket `AF_VSOCK` dentro del
entorno aislado. No se intentó ninguna conexión al anfitrión. La observación no
demuestra que haya un servicio accesible ni que se produjera comunicación. El
aislamiento de red comprobado puede dejar canales hacia el anfitrión fuera de
su alcance. El lanzador sigue autorizado para las pruebas sintéticas controladas.
Antes de probar entradas comerciales o potencialmente hostiles queda pendiente
evaluar una restricción específica de este canal.

En Windows, cargue el entorno x64 de la instancia estable de VS 2022. En la
configuración MSVC use `-G "Visual Studio 17 2022" -A x64 -T v143` y fije
`CMAKE_GENERATOR_INSTANCE` a esa instancia. Ejecute `cmake --build` con
`--config Debug` y `--config Release`, y CTest con `-C` y la misma configuración.
Para clang-cl, use Ninja oficial y configure rutas explícitas del compilador, del
enlazador y del SDK de la instancia estable. Ponga `CMAKE_BUILD_TYPE` en la
configuración y use un directorio nuevo por modo. El modo UBSan de Windows usa
`-DXD_EXTRACTOR_SANITIZER=undefined` con clang-cl x64 y su runtime estático.
La matriz de Windows omite ASan cuando su componente de MSVC está ausente.

[Contrato de lectura](formats/16_extractor_architecture.md#interfaz-de-io-031) ·
[Perfiles y garantías](formats/17_extractor_validation_and_security.md#perfiles-de-io-031-read-01)

## 8. Disco lógico ISO/CISO (IO-03.2)

La biblioteca `xd_extractor_disc` forma parte de la misma compilación de PC.
CTest añade `disc.native`, `disc.sparse` y `disc.faults` a los casos de IO-03.1.
La matriz Linux ejecuta ambos conjuntos mediante el lanzador anterior. Los
archivos generados son sintéticos y se crean en el directorio de compilación
temporal. La prueba dispersa se informa como omitida si el sistema de archivos
no ofrece el soporte necesario. [Contrato de la vista lógica](formats/16_extractor_architecture.md#interfaz-de-io-032)

## 9. Cabecera GameCube y FST (IO-03.3)

La biblioteca `xd_extractor_gamecube` se compila junto al lector de PC. CTest
añade `gamecube.native`, `gamecube.differential` y `gamecube.faults` y conserva
las pruebas de IO-03.1 e IO-03.2. En Linux se usa el lanzador aislado descrito
en la sección 7. Las pruebas nativas usan archivos sintéticos temporales. Las
pruebas que necesitan una ISO dispersa se registran como omitidas si el host
carece de ese soporte. El doble de fuente del caso de fallos no requiere
archivos.

La última CI pública cubre el aislamiento del núcleo, sus pruebas históricas,
la compilación 3DS y el DCO en pull requests. IO-03.3 está cerrado y publicado.
La publicación conjunta con M1-CI.2 obtuvo verificación final **PASS**.
[Contrato y pruebas de GameCube/FST](formats/20_gamecube_fst_implementation.md)

## 10. CI del extractor PC (M1-CI.2)

`extractor-ci.yml` usa las pruebas de CTest registradas en el extractor. Se
activa en push y pull request sin filtros de rutas. Cada combinación usa
un directorio de compilación nuevo. `ci.yml` conserva los trabajos del núcleo,
Nintendo 3DS y DCO. [Workflow del extractor](../.github/workflows/extractor-ci.yml)

| Runner | Compilador y generador | Configuraciones |
|---|---|---|
| `windows-2022` x64 | MSVC v143 en Visual Studio 17 2022 | Debug y Release, con `--config` y `ctest -C` |
| `windows-2022` x64 | clang-cl x64 de la instancia VS 2022 con Ninja | Debug y Release, con `CMAKE_BUILD_TYPE` |
| `ubuntu-24.04` x64 | GCC y Clang de `/usr/bin` con Unix Makefiles | Debug, Release y Debug con ASan y UBSan combinados, cada uno con `CMAKE_BUILD_TYPE` |

El workflow consulta el sistema, la versión de imagen, el compilador, CMake
y CTest. Elige una instancia estable VS 2022 y usa herramientas ya instaladas.
Las etiquetas de imagen fijan la familia del entorno y las versiones de
parche se registran en cada ejecución. El checkout oficial está fijado al
commit de v7.0.1, con credenciales sin persistir y permiso de lectura del
contenido. [Runners oficiales](https://docs.github.com/en/actions/reference/runners/github-hosted-runners) ·
[Release de checkout](https://github.com/actions/checkout/releases/tag/v7.0.1)

El workflow mantiene `/W4 /WX` o `-Wall -Wextra -Wpedantic -Werror` según
la cadena. CTest usa `--no-tests=error` y muestra tanto fallos como omisiones.
En Linux, `-DXD_EXTRACTOR_SANITIZER=address,undefined` instrumenta compilación
y enlace en GCC y Clang. Se mantiene la detección de fugas y se detiene ante
diagnósticos. Los modos individuales `address` y `undefined` siguen
disponibles. Windows usa Debug y Release sin sanitizadores en este workflow.

La CI Linux corre las pruebas bajo el usuario normal del runner. Las pruebas
de permisos, lease y señales dependen del usuario y las capacidades del
sistema de archivos. La lease candidata puede omitirse con código 77 si el
sistema no la admite. `source.linux_foreign` se registra como omitida sin un
fixture sintético de otro propietario. Las pruebas de archivos dispersos
miden la asignación y pueden registrar una omisión si falta soporte. La
matriz pública no sube imágenes, binarios ni otros artefactos.

Conservar la matriz local de seguridad con el lanzador aprobado de la sección 7.
Se ejecuta con `xd3ds-test`, un fixture sintético de otro propietario y lease
requerida. Sus comprobaciones del entorno aislado siguen siendo independientes
de la CI pública. La evaluación de `AF_VSOCK` sigue pendiente y la lease
de Linux conserva su clasificación candidata.

### Primera ejecución remota y correcciones R1 y R1.1

La verificación final local obtuvo **PASS**. La primera ejecución remota
terminó **FAIL** con 8/10 configuraciones satisfactorias. MSVC Debug y Release
superaron 11 pruebas cada una. Los seis trabajos Linux superaron 11 pruebas
cada uno, incluida `source.linux_lease`, y omitieron
`source.linux_foreign` por falta de un fixture de otro propietario. MSVC
superó `source.windows_permissions`. El token efectivo del runner quedó
sin observar.
[Primera ejecución del extractor](https://github.com/Geko66/Pokemon-XD-3DS/actions/runs/48532857741)

H-1 afectó a clang-cl Debug y Release. `Get-Command ninja.exe` devolvió
las rutas de Chocolatey y Visual Studio. El parámetro `[string]` de la
función de ejecución las convirtió en un solo nombre de comando y el
paso falló antes de configurar CMake.

M1-CI.2-R1 resolvió H-1 localmente y obtuvo **PASS** en la auditoría
independiente. Usa exclusivamente
`Common7\IDE\CommonExtensions\Microsoft\CMake\Ninja\ninja.exe` de la
instancia estable de Visual Studio 2022 seleccionada por el workflow, con
independencia del orden y número de entradas del `PATH`. Comprueba que la
ruta apunta a un archivo, exige código cero de `--version`, registra la
ruta y versión y pasa un único `CMAKE_MAKE_PROGRAM` a CMake.

R1.1 resolvió LOW-1 y LOW-2 localmente y obtuvo **PASS** en la auditoría
independiente. Para LOW-1, exige una sola línea con tres componentes numéricos
`X.Y.Z`. Admite el sufijo upstream `.git` y los sufijos de Kitware
`.git.kitware.jobserver-pipe-1`, `.git.kitware.jobserver-1`,
`.git.kitware.jobserver-1.msvcdepfile-1` y
`.git.kitware.dyndep-1.jobserver-1`. La versión del ejecutable incluido
en Visual Studio Enterprise del runner se comprobó en la segunda ejecución.
CMake configura
y compila con el Ninja seleccionado para comprobar la compatibilidad efectiva.
El caso `1.12.1.git.kitware.jobserver-1` pasa de rechazo esperado en R1 a
aceptación en R1.1.
[Ninja estable](https://github.com/ninja-build/ninja/blob/v1.13.2/src/version.cc) ·
[Ninja de desarrollo](https://github.com/ninja-build/ninja/blob/master/src/version.cc) ·
[Kitware jobserver-pipe](https://raw.githubusercontent.com/Kitware/ninja/v1.13.2.g7659b.kitware.jobserver-pipe-1/src/version.cc) ·
[Kitware jobserver](https://raw.githubusercontent.com/Kitware/ninja/v1.11.1.g95dee.kitware.jobserver-1/src/version.cc) ·
[Kitware msvcdepfile](https://raw.githubusercontent.com/Kitware/ninja/v1.12.1.g4aa57.kitware.jobserver-1.msvcdepfile-1/src/version.cc) ·
[Kitware dyndep](https://raw.githubusercontent.com/Kitware/ninja/v1.9.0.g5b44b.kitware.dyndep-1.jobserver-1/src/version.cc)

Para LOW-2, R1.1 construye la ruta a `rc.exe` con `WindowsSdkBinPath`,
`WindowsSDKVersion` y el subdirectorio `x64` del SDK seleccionado por
`vcvars64`. Prueba la herramienta compilando un recurso `RCDATA` temporal
con `/fo` y entrega una sola ruta a `CMAKE_RC_COMPILER`. Un SDK incompatible,
un ejecutable ausente o un fallo al compilar el recurso detienen el paso.
[Entorno x64 de Visual Studio](https://learn.microsoft.com/en-us/cpp/build/building-on-the-command-line?view=msvc-170) ·
[Compilador de recursos](https://learn.microsoft.com/en-us/windows/win32/menurc/using-rc-the-rc-command-line-)

La publicación correctiva y la segunda ejecución remota obtuvieron **PASS**.
El director técnico aprobó y cerró M1-CI.2. Pasaron 10/10 configuraciones y
110 ejecuciones de pruebas del extractor. Los seis trabajos Linux omitieron
`source.linux_foreign` porque el runner carecía de un fixture de otro
propietario. La CI histórica superó 273 comprobaciones y compiló 3DS. Su
DCO quedó **SKIPPED** por el evento `push`. El DCO local obtuvo **PASS** con
21 commits comprobados, 20 conformes, una excepción histórica y cero
incumplimientos.
[Extractor 48629319977](https://github.com/Geko66/Pokemon-XD-3DS/actions/runs/48629319977) ·
[CI histórica 48629320004](https://github.com/Geko66/Pokemon-XD-3DS/actions/runs/48629320004)

H-1 quedó resuelto en remoto. LOW-1 y LOW-2 se resolvieron localmente y se
validaron preventivamente en remoto. Los trabajos clang-cl usaron Ninja
1.12.1 y el SDK 10.0.26100.0. Los privilegios efectivos de Windows y la
versión exacta de `pwsh` quedaron sin observar.

## 11. Lector FSYS (IO-03.4)

La biblioteca `xd_extractor_fsys` y sus pruebas sintéticas se descubren con
el CMake/CTest del extractor. En un entorno x64 de Visual Studio estable se
puede ejecutar el siguiente ejemplo con MSVC. Repite con `Release` para
verificar la compilación optimizada. Las variantes clang-cl usan la
configuración Ninja y el entorno x64 descritos arriba. El runtime UBSan de
clang-cl se selecciona con `-DXD_EXTRACTOR_SANITIZER=undefined`.

```powershell
cmake -S tools/extractor -B build/extractor-msvc -G "Visual Studio 17 2022" -A x64 -T v143
cmake --build build/extractor-msvc --config Debug
ctest --test-dir build/extractor-msvc -C Debug --output-on-failure --verbose
```

En Linux, usa el lanzador aislado existente con `xd3ds-test`. Sus entradas
incluyen los archivos FSYS y el conjunto ejecuta también las pruebas
históricas del extractor.

```bash
bash tools/extractor/tests/io/run_linux_isolated.sh /ruta/absoluta/al/repositorio
```

CMake admite `-DXD_EXTRACTOR_SANITIZER=address,undefined` en Linux para
verificación combinada en Debug y Release. Durante el hito, esas cuatro
combinaciones se ejecutan con el mismo lanzador sobre una copia temporal que
selecciona ambas instrumentaciones en los pasos ordinarios Debug y Release.
Para repetir solo los seis grupos FSYS de una compilación existente, añade
`-R '^fsys\.'` a CTest.

Las pruebas usan datos inventados. La evaluación de AF_VSOCK sigue
pendiente y la validación comercial requiere autorización específica.
[Lector FSYS y matriz de pruebas](formats/21_fsys_reader_implementation.md)

## 12. Descompresor LZSS (IO-03.5)

La misma configuración del extractor compila `xd_extractor_lzss` y registra
cinco casos en CTest. Añade `-R '^lzss\.' --verbose` para ejecutar solo
estos casos y ver las semillas y los recuentos de las campañas sintéticas.
Para verificar regresiones ejecuta CTest sin ese filtro. El lanzador Linux
aislado incorpora las cabeceras, fuentes y pruebas del módulo con sus patrones
existentes. [Implementación y pruebas LZSS](formats/22_lzss_decoder_implementation.md)
