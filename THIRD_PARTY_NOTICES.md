# Avisos de terceros y procedencia

El fichero [LICENSE](LICENSE) (MIT) cubre **solo** el código y la documentación escritos para XD-3DS por sus
contribuidores. Este documento enumera lo que **no** es original del proyecto o tiene otra procedencia, y lo que
queda fuera de la licencia MIT.

Última revisión: 2026-12-06 (hito M1).

## 1. Partes derivadas de devkitPro 3ds-examples (sin licencia explícita)

El repositorio https://github.com/devkitPro/3ds-examples no declara licencia: GitHub no detecta ninguna y el
README no tiene sección de licencia (comprobado el 2026-12-06). **Estas partes NO se atribuyen a la licencia MIT
del proyecto**; sí lo están las modificaciones propias que las rodean.

| Fichero | Qué deriva | Origen | Comprobación |
|---|---|---|---|
| `Makefile` | La estructura de la plantilla completa (reglas, variables y bloque de compilación en `$(BUILD)`). Son propias: `TARGET`, `SOURCES`, `INCLUDES`, `APP_*`, los `CFLAGS` añadidos, el objetivo `test` y `.DEFAULT_GOAL` | `graphics/gpu/simple_tri/Makefile` (paquete `3ds-examples` instalado en `/opt/devkitpro/examples`) | Copiado de la instalación local y modificado (M0) |
| `source/platform/3ds/xd_basic.v.pica` | La estructura del shader (uniforms, constantes, alias, transformación con `dp4`). Es propio el paso adicional por `modelView` | `graphics/gpu/simple_tri/source/vshader.v.pica` | Comparado sin comentarios: 19 líneas del ejemplo frente a 21 propias, con las mismas declaraciones y estructura |
| `source/platform/3ds/gfx_3ds.c` | Solo la macro `DISPLAY_TRANSFER_FLAGS` (idéntica) | `graphics/gpu/simple_tri/source/main.c`, líneas 8–11 | Comparación literal |

Pendiente (ver `docs/legal/LICENSING_ANALYSIS.md` §6): pedir a devkitPro que confirme las condiciones de uso
de 3ds-examples, o reescribir estas partes de forma independiente si fuera necesario.

## 2. Bibliotecas enlazadas en `xd3ds.3dsx`

| Componente | Licencia | Fuente |
|---|---|---|
| libctru | zlib | Sección "License" del README de https://github.com/devkitPro/libctru |
| citro3d | zlib | https://github.com/devkitPro/citro3d |
| newlib (libc de devkitARM) | Colección de licencias de tipo BSD | Pendiente de revisar sus avisos antes de distribuir binarios oficiales |
| libgcc (devkitARM) | GPL con *GCC Runtime Library Exception* | El binario no queda sujeto a la GPL |

## 3. Herramientas de compilación (no se distribuyen ni se enlazan)

devkitARM/GCC (GPL), picasso (MIT), 3dstools (sin licencia explícita), make. Usarlas no afecta a la licencia
del código del proyecto.

## 4. Documentos de terceros incluidos

| Fichero | Licencia |
|---|---|
| `DCO` | Developer Certificate of Origin 1.1, © 2004, 2006 The Linux Foundation and its contributors. Se permite la copia literal y no se permite modificarlo. Copiado sin cambios de https://developercertificate.org/ |

## 5. Fuera del alcance de cualquier licencia del proyecto

- **Código del juego decompilado** (Pokemon-XD-Decomp, TeamOrre/xd-decomp): no está en el repositorio. Su
  licencia CC0 no transfiere los derechos de los titulares del juego original, y **la procedencia del
  Pokemon-XD-Decomp no está acreditada (riesgo abierto)**.
- **Código del PC Port** (MIT): no se ha copiado nada. Si se copia en el futuro, se añadirá aquí con su aviso de
  copyright ("Copyright (c) 2026 Pokemon XD PC Port contributors").
- **Recursos del juego original** (disco, ejecutables, modelos, texturas, audio, textos): propiedad de sus
  titulares; nunca se incluyen. Ver [docs/ASSETS_POLICY.md](docs/ASSETS_POLICY.md).
