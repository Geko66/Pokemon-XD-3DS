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
2. Antes de empezar un hito, ejecuta `git fetch --no-tags origin main` y comprueba que `main` coincide
   con `origin/main`. Si el avance es lineal y está autorizado, sincroniza con `git merge --ff-only origin/main`.
   Si hay divergencia, consulta al propietario. Crea una rama descriptiva desde el `main` sincronizado.
3. Haz cambios pequeños y enfocados: no mezcles varios subsistemas importantes en un mismo PR sin justificarlo.
4. Firma cada commit con `git commit -s` (ver §8).
5. Antes de abrir el PR, ejecuta en local:
   ```sh
   bash tools/check_core_isolation.sh
   bash tools/check_dco.sh origin/main..HEAD
   make test
   make
   ```
6. Tras la auditoría y con la autorización de publicación, abre el pull request rellenando la plantilla.
   La CI debe pasar en verde.
7. Si tu cambio afecta al estado de un hito, actualiza [ROADMAP.md](ROADMAP.md) con la evidencia.

Detalles de compilación y pruebas: [docs/BUILDING.md](docs/BUILDING.md).

El propietario tiene la autoridad final y debe autorizar expresamente cada publicación. Los cambios
ordinarios deben superar la auditoría independiente antes de publicarse. Cada autorización tiene un
alcance concreto y no concede permiso permanente de push. El force push y la reescritura del historial
requieren autorización específica.

Excluye de toda publicación los recursos comerciales, los manifiestos privados y las evidencias privadas.
Conserva las garantías de procedencia, incluida la regla 8 de CLAUDE.md §5 sobre la verificación por región
y revisión.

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

El proyecto usa el **Developer Certificate of Origin 1.1** ([DCO](DCO)). Cada commit nuevo, incluidos los
merges, debe llevar una línea `Signed-off-by:` con tu nombre y el mismo correo que figura como correo del
autor del commit. Con ella certificas que puedes aportar ese trabajo bajo los términos del DCO.

```sh
git commit -s -m "core: fix clock overflow"        # añade Signed-off-by automáticamente
```

Resultado en el mensaje del commit:

```
core: fix clock overflow

Signed-off-by: Tu Nombre <tu-email@example.com>
```

### Corregir una firma antes de publicar

Este apartado centraliza el procedimiento al que remiten los avisos del control DCO. Si olvidaste firmar
tu último commit local y aún no lo has publicado, utiliza tu propia identidad Git para hacer la
declaración DCO que puedas certificar legítimamente.

```sh
git commit --amend --no-edit --signoff
```

Cada persona añade su propia firma. El amend cambia el hash del commit. Si el commit ya fue auditado,
requiere una nueva verificación. Si hay varios commits locales sin publicar, corrige las firmas
preservando la autoría y siguiendo el procedimiento de auditoría para los commits que cambien.
Reescribir el historial público requiere autorización específica del propietario.

Después de corregir las firmas, repite el control sobre la contribución.

```sh
bash tools/check_dco.sh origin/main..HEAD
```

Notas:

- La firma DCO es una declaración en el mensaje del commit.
- El nombre y el correo de la firma quedan públicos en el historial, según el punto (d) del DCO. Para
  futuros commits puedes usar la dirección `noreply` que GitHub muestra en los ajustes de tu cuenta.
  [Guía de GitHub](https://docs.github.com/en/account-and-profile/how-tos/email-preferences/setting-your-commit-email-address)
- La CI ejecuta el control DCO en los pull requests, entre el SHA base y el SHA de la contribución.
  Para revisar una contribución o el historial desde la adopción del DCO, usa los rangos correspondientes.
  ```sh
  bash tools/check_dco.sh origin/main..HEAD
  bash tools/check_dco.sh 920e2db..HEAD
  ```
- El script recorre los commits alcanzables desde el extremo derecho del rango y excluye los alcanzables
  desde el izquierdo. Informa del total comprobado, los commits conformes, las excepciones históricas y los
  incumplimientos. Un rango válido vacío devuelve 0, un incumplimiento devuelve 1 y un rango inválido
  devuelve 2.
- El commit inicial `920e2db` (M0) es anterior a la adopción del DCO. El rango histórico
  `920e2db..HEAD` lo deja fuera por su límite inferior. Si otro rango lo incluye, se comprueba su firma.
- El 2026-12-08 se incorporó la excepción histórica individual para
  `b54359a54c4b4faab36d5a962864b7c2720836ea`. GitHub creó este commit inicial sin firma antes de
  integrar el historial del proyecto. La excepción preserva el historial publicado y el resultado la
  contabiliza como excepción, con su SHA completo.
