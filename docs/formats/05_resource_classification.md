# 05 — Clasificación preliminar de recursos

## Método y confianza

La sonda clasifica las entradas de archivo de la FST con un máximo de 64 bytes iniciales por
archivo. La identificación **verificada** corresponde a una firma de formato observada y, cuando
se especifica, al tamaño compatible. **Probable** indica una familia apoyada por una referencia
externa y metadatos concordantes. **Inferida** indica una hipótesis de nombre o contexto con
evidencia insuficiente para confirmar la estructura. **Desconocida** indica que la sonda no
encontró una firma que permitiese identificar el formato. Se distingue la confianza del formato
de la confianza sobre su función. [Inventario y cotejo de hashes](04_file_inventory.md)

## Firmas y candidatos

| Firma o evidencia | Formato o familia | UE / EE. UU. / JP | Alcance de la evidencia |
|---|---|---:|---|
| ASCII `FSYS` en el inicio | Contenedor FSYS, verificado por firma | 2.611 / 2.540 / 2.503 | Todas las firmas coinciden con extensión `.fsys`. Los índices y miembros se dejan para IO-02.3 |
| `BNR2` con 8.096 bytes o `BNR1` con 6.496 bytes | Banner del menú de GameCube, identificado por la firma y el tamaño observado | 1 / 1 / 1 | BNR2 en Europa y BNR1 en Estados Unidos y Japón. Sin decodificar imágenes ni textos |
| Extensión `.samp` en el directorio `/sound`, sin firma concluyente | Posibles bancos de muestras de audio, confianza **Inferida** | 3 / 3 / 3 | Hipótesis funcional basada en el directorio y la extensión. Los tres archivos tienen igualdad de contenido entre regiones |
| Nombre `GSfsys.toc`, sin firma acreditada | Catálogo relacionado con FSYS, función inferida | 1 / 1 / 1 | El nombre y la documentación comunitaria motivan el contraste posterior. Las tres versiones tienen tamaños distintos |
| `.bin`, sin firma acreditada | Formato y función desconocidos | 17 / 17 / 7 | Diez rutas compartidas por Europa y Estados Unidos presentan sufijos de posible localización. La extensión por sí sola no acredita su función |

Quedan sin formato acreditado 21 archivos en Europa, 21 en Estados Unidos y 11 en Japón.
Incluyen los candidatos `.samp` y `.toc`. Los 41 BIN de las tres muestras quedan además sin
familia funcional acreditada. No hay archivos sin extensión ni discrepancias en las reglas de
firma verificables de FSYS o BNR. No se asignaron archivos a otros formatos por coincidencias
débiles de prefijo.

La función de audio de los `.samp` queda como hipótesis. No se interpretó su estructura interna ni
se decodificaron muestras. La referencia de MusyX documenta el uso de `.samp` junto a `.sdir` en su
herramienta. Según la auditoría, la FST de las tres muestras carece de entradas `.sdir`, `.pool` o
`.proj`. El contenido de otros contenedores queda fuera del inventario. Los manifiestos auditados
conservan la etiqueta «Probable» de la sonda original. La clasificación vigente es «Inferida».

Para el banner europeo, 8.096 bytes es una medida de la muestra. YAGCD §14.1 describe una base de
6.496 bytes y bloques adicionales de `0x140` bytes para BNR2. La diferencia observada equivale a
cinco de esos bloques. Su número se infiere de la longitud medida, que YAGCD no acredita
expresamente. [YAGCD §14.1](https://hitmen.c02.at/files/yagcd/yagcd/chap14.html#sec14.1)

### Magnitud de FSYS

| Región | Número de candidatos por extensión o firma | Bytes | Mínimo | Máximo | Peso en bytes de la FST |
|---|---:|---:|---:|---:|---:|
| `GXXP01` | 2.611 | 1.108.442.464 | 160 | 136.765.088 | 99,36 % |
| `GXXE01` | 2.540 | 1.081.744.288 | 160 | 131.180.768 | 99,35 % |
| `GXXJ01` | 2.503 | 1.077.899.040 | 160 | 135.317.056 | 99,43 % |

Todos los candidatos están directamente en la raíz. Se observaron cero firmas FSYS con otra
extensión y cero archivos `.fsys` sin la firma esperada. La clasificación identifica el
contenedor. La validez de cada índice o miembro aún requiere comprobaciones. Los tamaños
en disco sirven para priorizar investigación, con independencia del presupuesto de RAM de 3DS.

## Familias y prioridades

1. **FSYS y su posible catálogo.** Prioridad por número de archivos, volumen superior al 99 %
   de los bytes inventariados en cada región y función de contenedor. En IO-02.3 se estudiarán
   los límites estructurales y las dependencias del posible catálogo con evidencia independiente.
2. **Datos candidatos a localización.** Prioridad para IO-02.4 por las diferencias de rutas y
   contenidos y su efecto previsto sobre la selección regional. Los sufijos permiten acotar casos,
   mientras los conteos de idioma y la función de BIN quedan pendientes.
3. **Audio.** Los tres candidatos a bancos suman 5.728.896 bytes en cada región. Su posible función
   se infiere del directorio y la extensión. La referencia de MusyX orienta futuras comprobaciones
   sobre dependencias de índices o secuencias. La función concreta y el códec siguen por comprobar.
4. **Formatos internos y ejecutables.** Modelos, texturas, animaciones, música, textos, interfaz,
   mapas, datos de combate, scripts y configuración requieren evidencias de sus formatos internos.
   La literatura comunitaria describe ejemplos de recursos dentro de FSYS. Las firmas exteriores
   de este inventario no permiten asignar esos usos a cada archivo. El DOL de la cabecera queda
   fuera de la enumeración FST y su matching sigue pendiente.
5. **Banner.** Formato reconocido, con un archivo por región y utilidad para presentación del disco.
   Su variante no acredita los idiomas efectivos del juego.

Para incorporar documentación o código externo siguen aplicando las garantías de procedencia del
proyecto. Las diferencias de hash describen contenido lógico, con función y compatibilidad por
comprobar. Las fuentes se han usado como referencias de formatos.

## Casos sintéticos para una implementación futura

| Entrada inventada | Resultado esperado |
|---|---|
| Archivo vacío, sin extensión y archivo con extensión en mayúsculas | Hash del flujo vacío, categoría sin extensión y agrupación por minúsculas conservando el original |
| Ruta exacta duplicada y mismo nombre en dos carpetas | Registrar índices ambiguos en el primer caso y conservar dos rutas en el segundo |
| Mismo nombre y tamaño con datos distintos, o nombres distintos con datos idénticos | Separar los ejes de ruta y de contenido |
| Intervalo que cruza dos bloques presentes o un hueco | Ensamblar el rango presente y excluir de igualdad fiable la lectura que toque un hueco |
| Firma truncada, extensión incompatible y prefijo desconocido | Limitar el acceso al archivo e informar de forma diferenciada |
| Nombres que colisionan al normalizar | Conservar sus identidades y registrar la colisión del host |
| Firma de banner y longitud compatible o incoherente | Exigir ambas evidencias para identificar la variante |

Claude Code ejecutó ocho casos sintéticos adicionales. Los ocho pasaron tras corregir su fixture,
que había provocado dos fallos en la primera ejecución.

## Fuentes y límites

Consultadas el 7 de diciembre de 2026. La revisión exacta de las consultas originales por rama
no quedó registrada. Los tres enlaces por commit corresponden a revisiones verificadas durante
la consolidación. Las firmas, los tamaños y la igualdad de contenido proceden de las muestras.

- YAGCD, índice de edición de 23-12-2006, §14.1 BNR y §14.2 DOL. Fuente descriptiva de firmas y
  disposición general. No especifica el tamaño de 8.096 bytes observado en el BNR2. Licencia
  de la página sin identificar. [YAGCD §14](https://hitmen.c02.at/files/yagcd/yagcd/chap14.html)
- StarsMmd, `Blender-Addon-Gamecube-Models`, commit `dc71de837978a6a2fe8c5082f2840cfafb135235`,
  `docs/importer.html`. Describe los FSYS de Colosseum y XD como contenedores. El archivo `LICENSE`
  declara GPL-3.0 (GNU GPL versión 3). La referencia respalda la familia general. Los índices, la
  compresión y el contenido de los miembros quedan por verificar. [Guía del importador](https://github.com/StarsMmd/Blender-Addon-Gamecube-Models/blob/dc71de837978a6a2fe8c5082f2840cfafb135235/docs/importer.html) ·
  [Licencia](https://github.com/StarsMmd/Blender-Addon-Gamecube-Models/blob/dc71de837978a6a2fe8c5082f2840cfafb135235/LICENSE)
- Nisto, `musyx-extract`, commit `a0a4e0e807a0ad3c8d16e8c847bc71c1ad056cef`, `README.md`.
  Documenta el uso de pares `.sdir` y `.samp` con su herramienta. Licencia no identificada en la
  raíz ni en el README de la revisión. El uso documentado no acredita el formato, la función ni
  el códec de las muestras analizadas. [README de MusyX](https://github.com/Nisto/musyx-extract/blob/a0a4e0e807a0ad3c8d16e8c847bc71c1ad056cef/README.md)
- snatcherLeo, `orre-engine-docs`, commit `72e410fc0d9314bd7bc9ceb62e54d5c1a2f70f8f`,
  `systems/pokemon-data.md`. Menciona `GSfsys.toc` en la búsqueda de datos y alude a una tabla de
  contenidos. Aporta contexto para una hipótesis sobre el catálogo. Su estructura interna queda
  por verificar. El archivo `LICENSE` declara CC0-1.0, y la procedencia de cualquier material que
  se proponga reutilizar sigue sujeta a revisión. [Notas públicas de Orre](https://github.com/snatcherLeo/orre-engine-docs/blob/72e410fc0d9314bd7bc9ceb62e54d5c1a2f70f8f/systems/pokemon-data.md) ·
  [Licencia](https://github.com/snatcherLeo/orre-engine-docs/blob/72e410fc0d9314bd7bc9ceb62e54d5c1a2f70f8f/LICENSE)

Las fuentes se usaron como referencias descriptivas, sin incorporar código externo al proyecto MIT.

Se analizaron solamente firmas superficiales y rangos de la FST. El contenido interno, el índice
FSYS, la restauración NKit, una referencia de volcado verificable, los idiomas y las pruebas
físicas quedan pendientes.
