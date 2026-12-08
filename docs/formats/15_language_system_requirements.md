# 15 — Requisitos del futuro sistema lingüístico

IO-02.4-C verificó una familia de tablas en una selección inicial de 17 muestras y en seis
miembros adicionales de EXT1. Este documento fija requisitos para el trabajo posterior. La representación interna, la
conversión, los paquetes externos y la selección en ejecución se mantienen abiertos.
[Estructura](13_message_resource_specification.md) · [Codificación y controles](14_character_encoding_and_controls.md)

## Idiomas y regiones

| Convención propuesta para el port | Lengua objetivo | Evidencia recuperada en la selección inicial y EXT1 |
|---|---|---|
| `es` | Español | Tabla no vacía con marcador `SP` en GXXP01, EXT1. |
| `en` | Inglés | Marcador `US` en tablas no vacías de GXXE01 en ambos conjuntos. EXT1 observó `UK` en una tabla no vacía de GXXP01. |
| `fr` | Francés | Tabla no vacía con marcador `FR` en GXXP01, EXT1. |
| `de` | Alemán | Tabla no vacía con marcador `GE` en GXXP01, EXT1. |
| `it` | Italiano | Tabla no vacía con marcador `IT` en GXXP01. |
| `ja` | Japonés | Tablas no vacías con marcador `JP` y unidades en rangos kana y CJK en GXXJ01 en ambos conjuntos. Una tabla de contenido vacío con ese marcador aparece idéntica en las tres regiones. |

Los identificadores de la tabla anterior son claves propuestas por el port. Los marcadores de
recurso documentados pertenecen a los archivos. Aunque el port use `en` como clave de idioma,
debe conservar `UK` y `US` como marcadores originales distintos y registrar la región y variante
del recurso. El mismo contenedor nominal aportó cinco
marcadores de tablas no vacías en GXXP01, más `US` en GXXE01 y `JP` en GXXJ01. La investigación comunitaria
atribuye cinco idiomas de texto al GXXP de Alemania, Austria y Suiza. La ficha de OGDB 12949,
de MightyM y Charli (última edición indicada 20-04-2015, consulta 08-12-2026), documenta esa
distribución. No declara licencia propia en la ficha. Es una fuente de catálogo independiente
del parseo de mensajes y no verifica los recursos de estas imágenes ni la selección en ejecución.
[Ficha 12949](https://ogdb.eu/index.php?gameid=12949&section=game) ·
[Evidencia regional histórica](09_regional_language_research.md)

GXXP01 sigue como objetivo inicial. GXXE01 es la referencia prioritaria para contrastar estudios
estadounidenses de versión compatible. GXXJ01 permite contrastes adicionales. Cada revisión debe
conservar su identidad y sus restricciones. La selección de idioma en tiempo de ejecución y la
cobertura completa quedan por verificar, incluso para los marcadores observados de las tablas.
Ni el banner, ni el idioma de un manual, ni un nombre acreditan por sí solos esa cobertura.

## Resolución de mensajes y representación

- Separar idioma elegido, identidad de edición y revisión, espacio de nombres del recurso e ID
  original de mensaje. Una coincidencia de ID entre regiones es una relación por comprobar.
  Los recursos deben mostrar compatibilidad explícita antes de compartir su contenido.
- Registrar la procedencia de la tabla, el marcador original, su revisión y el contrato de
  controles. Resolver duplicados y offsets compartidos según cada familia documentada.
  No normalizar los IDs, fusionar tablas automáticamente ni usar un recurso de región
  incompatible para subsanar una ausencia.
- Para reconocer la familia documentada, exigir conjuntamente un marcador reconocido,
  cabecera válida, contador que produzca un índice completo y pares de identificadores y
  offsets validados dentro de los rangos del recurso. Conservar íntegros y sin clasificación
  semántica los recursos cuyo marcador sea desconocido. El fallo del reconocimiento por
  marcador es distinto de un diagnóstico de corrupción.
- Definir una reserva explícita para un mensaje inexistente y un diagnóstico distinguible de
  recurso dañado o idioma sin soporte. Estudiar una sustitución de idioma solo dentro de
  una edición y espacio de nombres declaradamente compatibles.
- Mantener separados la lectura de unidades, la interpretación de controles y la selección
  de glifos. La representación interna debe admitir proyecciones a Unicode donde exista
  una conversión reversible y conservar las unidades y controles opacos donde falte evidencia.
  Conservar la diferencia entre terminación, literal, variable y parámetro.
- Definir un contrato para variables, nombres dinámicos y controles conocidos con validación de
  longitudes y tipos. Preservar sin pérdida las secuencias desconocidas y registrar su
  diagnóstico. Delimitar primero los intervalos por offsets. Conservar el intervalo en bruto
  cuando la anchura de un control siga por verificar. No se intenta ejecutar controles
  desconocidos para adivinar su significado.
- Validar cobertura y métricas de glifos, caracteres japoneses, acentos y signos por fuente y
  por idioma. La traducción no debe depender de reasignar silenciosamente un glifo del original.

## Traducciones comunitarias externas

Un paquete futuro debe declarar idioma, versión de esquema, versión del juego compatible y
espacio de nombres. Validar entradas repetidas, tamaños de unidades y límites de memoria,
conformidad de parámetros y variables requeridas, claves ausentes y compatibilidad de las
fuentes. Los errores deben dejar intactos los recursos de origen y producir un diagnóstico
local suficiente. Los paquetes aportarán texto propio con procedencia clara. Los textos,
fuentes y recursos extraídos del juego se obtendrán localmente según la política del proyecto.
[Política de recursos](../ASSETS_POLICY.md)

## Trabajo posterior

EXT1 completó el contraste de marcadores y secuencias de IDs del contenedor elegido. Las siete
tablas de esa ubicación, incluida la muestra europea inicial, comparten la misma secuencia de
15 IDs y tienen huellas de salida distintas. El resultado permite especificar cómo registrar la
correspondencia de IDs. La resolución efectiva del idioma, el contenido de cada ID, la cobertura
por fuente y el comportamiento de controles requieren verificaciones posteriores.

- **IO-02.5** queda pendiente de autorización. La especificación del trabajo de datos deberá
  recoger las incertidumbres de familias, los límites de la muestra y los metadatos de
  procedencia, región, variante y compatibilidad para la extracción y conversión local.
- **IO-03:** validar los lectores de recursos reproducibles y su contrato de errores. Incluir
  pruebas de límites, campos opacos y controles. Usar cero como configuración provisional del
  historial LZSS y cubrir con pruebas sintéticas sus últimas 18 celdas.
- **IO-04:** validar selección, resolución de ausencias, fuentes y controles con recursos
  compatibles y con paquetes comunitarios de prueba de contenido inventado.
- **Old 3DS y New 3DS:** compartir la lógica lingüística. Mantener presupuestos explícitos para
  índices, caché de tablas, fuentes y rasterización. Requieren mediciones en las dos consolas.
  Los límites de proceso y la memoria medida en PC pertenecen a la sonda de investigación.
