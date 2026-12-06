# Análisis de licencias (hito M1)

> Fecha: 2026-12-06. Esto es un análisis técnico, **no asesoramiento jurídico**.
>
> **Decisiones del responsable del proyecto (cierre de M1):** licencia **MIT** para el código y la
> documentación propios (aplicada en `LICENSE`, con cabeceras SPDX), adopción del **DCO** (`DCO`,
> `CONTRIBUTING.md` §8 y comprobación en la CI) y **ningún código del segundo decomp**. Las partes derivadas de
> devkitPro 3ds-examples (sin licencia explícita) quedan **fuera de MIT** y registradas en
> `THIRD_PARTY_NOTICES.md`.
>
> Método: ficheros `LICENSE` de los clones locales hechos para la auditoría, más `gh api repos/<repo>`
> (campo `license.spdx_id`) y lectura de los README cuando GitHub no detecta la licencia.

## 1. Dependencias de compilación y ejecución

| Componente | Uso | Licencia | Cómo se verificó | Consecuencia |
|---|---|---|---|---|
| libctru | Se enlaza en el `.3dsx` | **zlib** | Texto zlib en la sección "License" del README (GitHub no detecta licencia: no hay fichero `LICENSE` en la raíz) | Permisiva. Pide no tergiversar el origen; el aviso en la documentación es "apreciado, no obligatorio" |
| citro3d | Se enlaza | **Zlib** | API de GitHub | Ídem |
| citro2d | No se usa todavía | Zlib | API de GitHub | — |
| picasso | Herramienta de compilación (shaders) | MIT | API de GitHub | No afecta a nuestro código ni al binario |
| 3dstools (`3dsxtool`, `smdhtool`) | Herramienta de compilación | **Sin licencia detectada** (no hay fichero de licencia en la raíz ni cabecera en `3dsxtool.cpp`) | API de GitHub y contenido del repo | Al ser una herramienta, en principio no afecta a la salida. **Pendiente:** confirmarlo con devkitPro si se redistribuyen herramientas |
| tex3ds | No se usa todavía (texturas, M2+) | **GPL-3.0** | API de GitHub | Usarlo como herramienta no convierte nuestro código en GPL. No enlazar su código en nuestro proyecto sin decidirlo antes |
| devkitARM (GCC, binutils) | Compilador | GPL con *GCC Runtime Library Exception* para libgcc y libstdc++ | Conocimiento general [D] | El binario compilado no queda sujeto a la GPL |
| newlib (libc de devkitARM) | Se enlaza | Colección de licencias de tipo BSD | Conocimiento general [D] | **Pendiente:** revisar sus avisos (COPYING.NEWLIB) antes de distribuir binarios oficiales |

Conclusión: ninguna dependencia actual impone una licencia *copyleft* a nuestro código.

## 2. Código que se pretende reutilizar más adelante (NO copiado en M1)

### 2.1 Pokemon-XD-PC-Port

- **Licencia:** MIT. El `LICENSE` del clone dice "Copyright (c) 2026 Pokemon XD PC Port contributors" y la API
  de GitHub lo confirma.
- **Requisito:** al copiar código hay que conservar el aviso de copyright y el texto MIT (fichero
  `THIRD_PARTY_NOTICES.md` y cabeceras SPDX en los ficheros copiados).
- **Restricciones de procedencia** dentro del propio PC Port:
  - Se compila sobre el decomp: los ficheros que incluyen o derivan del código del juego heredan su situación
    (apartado 3).
  - Hay tablas con datos de otros juegos Pokémon (por ejemplo `games/xd/src/data/gen_numbers_data.inc`, con
    estadísticas de especies de generaciones posteriores) y herramientas para extraer modelos de juegos de 3DS
    (`engine/formats/n3ds`, `tools/n3ds`). **No reutilizar.**
  - Las tablas del disco (`disc_table_addresses.tsv`) solo contienen **nombres y direcciones**: los datos se leen
    del `main.dol` del usuario en ejecución, según su propia cabecera. Es un patrón aceptable.
- Sus dependencias (Aurora MIT, SDL3 zlib, libusb LGPL-2.1, Luau MIT, Monocypher BSD-2/CC0, stb_vorbis PD/MIT)
  **no se usarán** en 3DS.

### 2.2 imyourhuckleberryponcho/Pokemon-XD-Decomp

- **Licencia declarada:** CC0-1.0 (`LICENSE` del clone y API de GitHub).
- **Componentes con otra licencia dentro del repo:** `extern/musyx/LICENSE` es **MIT** ("Copyright (c) 2023
  Axiomatic Data Laboratories"). El repositorio original AxioDL/musyx se **relicenció a CC0 el 2026-10-02**
  (commit "Release to CC0 public domain"). La copia del decomp es anterior: si se reutiliza, conviene tomar la
  versión CC0 original o conservar el aviso MIT.
- **Limitación fundamental:** CC0 solo renuncia a los derechos *de quien lo publica*. El código decompilado
  reproduce la lógica de programas con copyright (juego: Genius Sonority, Nintendo y The Pokémon Company;
  SDK Dolphin y MusyX: Nintendo y Factor 5). **CC0 no puede conceder derechos que el autor del decomp no tiene.**
- **Procedencia:** un solo contribuidor y 32 commits. El primer commit (2026-10-15) añade 300 ficheros y
  355.626 líneas de golpe, sin historial anterior ni créditos a otros decomps. No se puede rastrear de dónde
  viene ese código.

### 2.3 TeamOrre/xd-decomp

CC0-1.0, con la misma limitación de fondo. Submódulo `libs/musyx` → AxioDL/musyx (ver arriba).

## 3. Código frente a recursos del juego (dos situaciones distintas)

| | Código propio del proyecto | Código derivado del decomp | Recursos del juego (disco) |
|---|---|---|---|
| Quién tiene los derechos | Los contribuidores | Los titulares del juego original; el decomp no los transfiere | Nintendo, The Pokémon Company, Genius Sonority |
| Puede ir en el repo | Sí, con nuestra licencia | **No:** instantánea local de cada desarrollador (como en el PC Port) | **Nunca** (`docs/ASSETS_POLICY.md`) |
| Afectado por nuestra licencia | Sí | No | No |

**La licencia que elijamos solo cubre el primer grupo.** No puede autorizar nada sobre el código decompilado
ni sobre los recursos del juego.

## 4. Incompatibilidades y restricciones detectadas

1. **Ninguna incompatibilidad de licencias** entre MIT (PC Port), zlib (libctru, citro3d) y CC0 (decomps)
   para una licencia permisiva propia.
2. Elegir **GPL** para nuestro código sería compatible con lo que recibimos (MIT/zlib/CC0), pero impediría
   devolver código al PC Port bajo MIT y complicaría la colaboración. **No recomendado.**
3. Si en el futuro se enlaza código de tex3ds (GPL-3.0), el binario resultante quedaría bajo GPL-3.0.
4. 3dstools no tiene licencia explícita (pendiente si alguna vez se redistribuye).
5. Riesgo jurídico de fondo de todo el ecosistema decomp/port: no se resuelve con ninguna licencia. Se mitiga
   con la separación código/recursos y no versionando el código del decomp.

## 5. Recomendación (aprobada: MIT y DCO, aplicadas en el cierre de M1)

**Licencia MIT para el código propio del proyecto**, porque:

- Es la del PC Port: permite intercambiar código en ambos sentidos sin fricción.
- Es compatible con zlib (libctru, citro3d) y con CC0.
- Es simple y conocida por la comunidad homebrew.

Alternativa razonable: **zlib**, la de libctru y citro3d (no exige reproducir el aviso en el binario).

Medidas complementarias recomendadas:

1. Cabeceras `SPDX-License-Identifier` en cada fichero propio cuando se apruebe la licencia.
2. `THIRD_PARTY_NOTICES.md` en el momento en que se copie el primer fichero externo.
3. **DCO (Developer Certificate of Origin)** con `git commit -s`, para dejar constancia de la procedencia de cada
   contribución. Es especialmente útil dada la procedencia no rastreable del decomp.
4. El código del decomp nunca se versiona: `tools/sync_decomp.py` (M3) generará la instantánea local en
   `decomp_snapshot/` (ignorada por git).

## 6. Cuestiones pendientes

- [x] Decisión del mantenedor: **MIT** (aplicada en `LICENSE`).
- [x] Adoptar DCO (aplicado: `DCO`, `CONTRIBUTING.md` §8 y job `dco` en la CI).
- [ ] **devkitPro 3ds-examples sin licencia explícita:** el `Makefile`, la estructura del shader y la macro
  `DISPLAY_TRANSFER_FLAGS` derivan de ahí (`THIRD_PARTY_NOTICES.md` §1). Pedir confirmación a devkitPro o
  reescribirlos de forma independiente.
- [ ] Confirmar la licencia de 3dstools con devkitPro (solo si se redistribuyen herramientas).
- [ ] Revisar los avisos de newlib antes de publicar binarios oficiales.
- [ ] **Riesgo ABIERTO:** procedencia de Pokemon-XD-Decomp (apartado 2.2). Sigue sin acreditarse; revisarlo
  antes de depender de él en M3. No se copia código suyo.
