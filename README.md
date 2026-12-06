# XD-3DS — Port nativo comunitario de Pokémon XD: Gale of Darkness para Nintendo 3DS

Proyecto homebrew para Old 3DS y New 3DS. **No es un emulador.** Estado: **hito M0** (prototipo mínimo y
auditoría). Todavía no contiene nada del juego. Ver [ROADMAP.md](ROADMAP.md) y [docs/audit/](docs/audit/README.md).

## Recursos del juego

Este repositorio **no contiene ni contendrá** ROMs, ISOs, código ejecutable original, modelos, texturas, música
ni textos del juego. Cada usuario aportará su propia copia, obtenida legalmente, mediante las herramientas
de `tools/` (pendientes, hito M2).

## Compilar

Requisitos: devkitPro con devkitARM, libctru, citro3d, picasso y 3dstools (`3ds-dev` en dkp-pacman), además
de un compilador de C para el PC (pruebas).

En Linux o WSL:

```sh
bash tools/build_wsl.sh        # genera xd3ds.3dsx y ejecuta las pruebas del core
make                           # solo el .3dsx (con DEVKITARM definido)
make test                      # solo las pruebas del core en el PC
```

Desde Windows con WSL (Ubuntu con devkitPro en `/opt/devkitpro`):

```powershell
wsl -d Ubuntu -- bash tools/build_wsl.sh   # ejecutar desde la carpeta del proyecto
```

## Ejecutar

Copia `xd3ds.3dsx` a `sdmc:/3ds/` y ábrelo desde el Homebrew Launcher, o envíalo con
`3dslink xd3ds.3dsx`.

Controles del prototipo: **A** activa o desactiva la rotación · **B** reinicia la vista · **Circle Pad** rota ·
**L/R** acercan y alejan · **Arriba/Abajo** cambian el número de cubos (prueba de carga) ·
**START+SELECT** sale.

La pantalla inferior muestra el perfil de hardware, los fps, los tiempos de CPU y GPU, la memoria y la entrada.

## Estructura

```
source/core/          lógica portable (sin libctru), con pruebas en tests/
source/platform/      interfaces de plataforma
source/platform/3ds/  la única capa que usa libctru y citro3d
tests/                pruebas unitarias del core en el PC
tools/                scripts de compilación (y, más adelante, herramientas de recursos)
docs/audit/           auditoría técnica inicial
```

## Referencias

- Pokemon-XD-Decomp (CC0): https://github.com/imyourhuckleberryponcho/Pokemon-XD-Decomp
- TeamOrre/xd-decomp (CC0): https://github.com/TeamOrre/xd-decomp
- Pokemon-XD-PC-Port (MIT): https://github.com/imyourhuckleberryponcho/Pokemon-XD-PC-Port
- libctru y citro3d (devkitPro): https://github.com/devkitPro/libctru

Pokémon es una marca de Nintendo, Creatures Inc. y GAME FREAK inc. Proyecto no afiliado ni respaldado por
ellos.
