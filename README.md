# XD-3DS — Port nativo comunitario de Pokémon XD: Gale of Darkness para Nintendo 3DS

Proyecto homebrew para Old 3DS y New 3DS. **No es un emulador.**

**Estado:**

- **M0** (prototipo mínimo y auditoría) y **M1** (git, CI, licencia MIT, DCO y documentación comunitaria) están
  **cerrados localmente**.
- **M2 está en curso.**
- **Hardware pendiente:** el prototipo no se ha ejecutado en una Nintendo 3DS ni en un emulador, así que Old 3DS
  y New 3DS siguen sin validar (M2-P2 y M2-P3).
- **CI configurada, no ejecutada:** no hay remoto y la imagen de Docker no se ha probado.
- Todavía no contiene nada del juego.

Ver [ROADMAP.md](ROADMAP.md) y la [auditoría técnica](docs/audit/README.md).

## Recursos del juego

Este repositorio **no contiene ni contendrá** imágenes de disco, ejecutables originales, ficheros extraídos,
modelos, texturas, música ni textos del juego, ni código copiado de la decompilación. Cada usuario aportará su
propia copia, obtenida legalmente, mediante herramientas que se ejecutarán en su equipo (pendientes, hito M2).
Política completa: [docs/ASSETS_POLICY.md](docs/ASSETS_POLICY.md).

## Compilar y probar

Requisitos: devkitPro (`3ds-dev`: devkitARM, libctru, citro3d, picasso y 3dstools) y un compilador de C para
el PC.

```sh
make                                # genera xd3ds.3dsx (con DEVKITARM definido)
make test                           # pruebas del core en el PC
bash tools/check_core_isolation.sh  # comprueba que el core no usa libctru ni citro3d
bash tools/build_wsl.sh             # atajo: exporta las variables, compila y ejecuta las pruebas
```

Desde Windows con WSL (Ubuntu con devkitPro en `/opt/devkitpro`), en la carpeta del proyecto:

```powershell
wsl -d Ubuntu -- bash tools/build_wsl.sh
```

Guía completa, versiones verificadas y descripción de la CI: [docs/BUILDING.md](docs/BUILDING.md).

### Integración continua

**CI configurada, no ejecutada:** todavía no hay repositorio remoto y la imagen de Docker no se ha probado.
Cuando se ejecute, GitHub Actions (`.github/workflows/ci.yml`) comprobará la firma DCO de los pull requests y
el aislamiento del core, ejecutará las pruebas en PC y compilará `xd3ds.3dsx` en el contenedor oficial de
devkitPro, con el resultado como artefacto descargable del run. **La CI solo compila: no ejecuta el programa en
ninguna 3DS.**

## Ejecutar (manual)

Copia `xd3ds.3dsx` a `sdmc:/3ds/` y ábrelo desde el Homebrew Launcher, o envíalo con `3dslink xd3ds.3dsx`.

Controles del prototipo: **A** activa o desactiva la rotación · **B** reinicia la vista · **Circle Pad** rota ·
**L/R** acercan y alejan · **Arriba/Abajo** cambian el número de cubos (prueba de carga) ·
**START+SELECT** sale.

La pantalla inferior muestra el perfil de hardware, los fps, los tiempos transcurridos por sección, los
tiempos de GPU y de preparación de comandos, la memoria y la entrada.
Si lo pruebas en una consola, anota los valores (ver [CONTRIBUTING.md](CONTRIBUTING.md) §6).

## Contribuir

Lee [CONTRIBUTING.md](CONTRIBUTING.md) y [docs/ASSETS_POLICY.md](docs/ASSETS_POLICY.md) antes de enviar
cambios.

## Estructura

```
source/core/          lógica portable (sin libctru), con pruebas en tests/
source/platform/      interfaces de plataforma
source/platform/3ds/  la única capa que usa libctru y citro3d
tests/                pruebas unitarias del core en el PC
tools/                scripts de compilación y comprobación (más adelante, herramientas de recursos)
docs/audit/           auditoría técnica inicial
docs/legal/           análisis de licencias
docs/proposals/       propuestas pendientes de aprobación
.github/              CI y plantilla de pull request
```

## Licencia

El código y la documentación propios del proyecto se publican bajo la **licencia MIT** ([LICENSE](LICENSE)).

- Algunas partes derivan de devkitPro 3ds-examples, que no tiene licencia explícita: la estructura del
  `Makefile`, la del shader y una macro de `gfx_3ds.c`. **No se atribuyen a MIT.** Ver
  [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md).
- La licencia MIT **no cubre** el código decompilado ni los recursos del juego original, que no están en este
  repositorio.
- Las contribuciones requieren firma DCO (`git commit -s`): ver [CONTRIBUTING.md](CONTRIBUTING.md) §8.

Análisis completo: [docs/legal/LICENSING_ANALYSIS.md](docs/legal/LICENSING_ANALYSIS.md).

## Referencias

- Pokemon-XD-Decomp (CC0): https://github.com/imyourhuckleberryponcho/Pokemon-XD-Decomp
- TeamOrre/xd-decomp (CC0): https://github.com/TeamOrre/xd-decomp
- Pokemon-XD-PC-Port (MIT): https://github.com/imyourhuckleberryponcho/Pokemon-XD-PC-Port
- libctru (zlib) y citro3d (zlib), de devkitPro: https://github.com/devkitPro/libctru

Pokémon es una marca de Nintendo, Creatures Inc. y GAME FREAK inc. Proyecto no afiliado ni respaldado por
ellos.
