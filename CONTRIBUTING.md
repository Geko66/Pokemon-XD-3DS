# Cómo contribuir a XD-3DS

Gracias por tu interés. Este es un port nativo y comunitario de Pokémon XD: Gale of Darkness para Nintendo
3DS. Las reglas técnicas completas están en [CLAUDE.md](CLAUDE.md); este documento resume lo imprescindible.

## 1. Reglas que no se negocian

1. **Ningún recurso del juego en el repositorio.** Ni imágenes de disco, ni ficheros extraídos o convertidos,
   ni `main.dol`/`.rel`, ni partidas guardadas. Lee [docs/ASSETS_POLICY.md](docs/ASSETS_POLICY.md) antes de
   tu primer commit.
2. **No copies código del decomp** (nunca) **ni de otros proyectos** sin aprobación previa y sin revisar su
   licencia ([docs/legal/LICENSING_ANALYSIS.md](docs/legal/LICENSING_ANALYSIS.md)). El código del decomp se usa
   como instantánea local, nunca dentro del repositorio.
3. **Firma tus commits** con `git commit -s` (DCO, ver §8).
4. **No inventes resultados.** No se afirma que algo funciona en Old 3DS o New 3DS sin haberlo probado en esa
   consola; los datos de FPS, memoria o tiempos de carga deben ser mediciones reales, indicando dispositivo,
   fecha y método. Un emulador no sustituye al hardware.
5. **Los stubs se declaran como stubs.** Si una función no está implementada de verdad, documéntalo en el
   código y en el PR.
6. **La lógica del juego es común a Old 3DS y New 3DS.** Las optimizaciones específicas van en
   `source/platform/3ds/` y no pueden ser obligatorias.

## 2. Capas del código

| Carpeta | Puede usar libctru/citro3d | Contenido |
|---|---|---|
| `source/core/` | **No** | Lógica portable, probada en PC |
| `source/platform/*.h` | **No** | Interfaces de plataforma |
| `source/platform/3ds/` | **Sí** | Backend de 3DS (única capa con `<3ds.h>` y `<citro3d.h>`) |
| `source/main.c` | **No** | Conexión de subsistemas |
| `tests/` | **No** | Pruebas en PC |

La CI rechaza cualquier include de plataforma fuera de `source/platform/3ds/`
(`tools/check_core_isolation.sh`).

## 3. Flujo de trabajo

1. Abre un issue o comenta uno existente antes de empezar un cambio grande.
2. Crea una rama desde `main` con un nombre descriptivo (`m2-fsys-reader`, `fix-clock-overflow`).
3. Haz cambios pequeños y enfocados: no mezcles varios subsistemas importantes en un mismo PR sin justificarlo.
4. Firma cada commit con `git commit -s` (ver §8).
5. Antes de abrir el PR, ejecuta en local:
   ```sh
   bash tools/check_core_isolation.sh
   bash tools/check_dco.sh main..HEAD
   make test
   make
   ```
6. Abre el pull request rellenando la plantilla. La CI debe pasar en verde.
7. Si tu cambio afecta al estado de un hito, actualiza [ROADMAP.md](ROADMAP.md) con la evidencia.

Detalles de compilación y pruebas: [docs/BUILDING.md](docs/BUILDING.md).

## 4. Estilo de código

- C11 (`-std=gnu11` en 3DS). C++ solo cuando aporte algo y sin excepciones ni RTTI, salvo que se justifique.
- Nombres descriptivos en inglés con prefijo `xd_` para funciones y `Xd` para tipos; comentarios en inglés o
  español.
- Sin asignaciones de memoria por frame en código caliente; toda memoria reservada se libera en el `shutdown`
  correspondiente.
- Compila sin warnings con `-Wall -Wextra` (la CI falla con cualquier warning).
- Cada fichero fuente tiene un nombre único en todo `source/` (la plantilla de devkitPro aplana los objetos).
- Lectura de datos binarios con lectores explícitos (endianness y alineación), nunca superponiendo structs a
  datos crudos.

## 5. Pruebas

- Toda lógica nueva en `source/core/` lleva pruebas en `tests/`.
- El código de plataforma que no se pueda probar en PC debe indicar en el PR cómo se ha probado (consola,
  modelo, firmware y lanzador) o declarar que **no se ha probado en hardware**.

## 6. Mediciones en hardware

Las mediciones son bienvenidas aunque no programes. Ejecuta el `.3dsx` y registra el modelo de consola, la
fecha, el lanzador, el commit y las lecturas en una copia de
[la plantilla de evidencias](docs/audit/07_plantilla_evidencias_M2.md), según
[el procedimiento de M2](docs/M2_DEPLOYMENT.md). Si usas un emulador, indícalo en la plantilla. Durante
M2-P4 se consolidarán los resultados de hardware en `docs/audit/06_presupuesto_memoria_grafico.md` §5.

## 7. Licencia de las contribuciones

El código y la documentación propios del proyecto se publican bajo la **licencia MIT** ([LICENSE](LICENSE)).
Al contribuir, aceptas que tu aportación se publique bajo esa licencia.

- Los ficheros nuevos empiezan con la cabecera:
  ```c
  /* SPDX-License-Identifier: MIT
   * Copyright (c) 2026 XD-3DS contributors
   */
  ```
  (con `#` o `;` en lugar de `/* */` según el lenguaje; en los scripts, después del shebang).
- **No pongas la cabecera MIT a código que no sea tuyo** o cuya licencia o procedencia sea incierta. Ese código
  necesita aprobación previa y una entrada en [THIRD_PARTY_NOTICES.md](THIRD_PARTY_NOTICES.md) con su origen
  y su licencia.
- **No se acepta código copiado de ninguna decompilación** (Pokemon-XD-Decomp, TeamOrre/xd-decomp). Su
  procedencia no está acreditada y el código del juego nunca entra en el repositorio.

## 8. Firma de origen (DCO)

El proyecto usa el **Developer Certificate of Origin 1.1** ([DCO](DCO)). Cada commit debe llevar una línea
`Signed-off-by:` con tu nombre y el **mismo email** con el que firmas el commit. Con esa línea certificas lo que
dice el DCO; en resumen, que tienes derecho a enviar esa contribución bajo la licencia del proyecto.

```sh
git commit -s -m "core: fix clock overflow"        # añade Signed-off-by automáticamente
git commit --amend -s --no-edit                    # firmar el último commit si se te olvidó
git rebase --signoff main                          # firmar todos los commits de tu rama
```

Resultado en el mensaje del commit:

```
core: fix clock overflow

Signed-off-by: Tu Nombre <tu-email@example.com>
```

Notas:

- La firma DCO no es una firma criptográfica (GPG/SSH): es una declaración en el mensaje del commit.
- El nombre y el email de la firma quedan públicos en el historial de forma permanente (el propio DCO lo
  indica en su punto (d)). Si no quieres publicar tu email personal, usa el email *noreply* de GitHub o un alias.
- La CI comprueba la firma en cada commit de los pull requests (`tools/check_dco.sh`). Puedes comprobarlo en
  local antes de abrir el PR:
  ```sh
  bash tools/check_dco.sh main..HEAD
  ```
- El commit inicial `920e2db` (M0) es anterior a la adopción del DCO y no lleva firma. El historial no se
  reescribe; la regla se aplica desde M1.
