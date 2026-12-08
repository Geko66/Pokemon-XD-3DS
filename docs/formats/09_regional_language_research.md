# 09 — Regiones e investigación lingüística

## Estrategia

El objetivo inicial es `GXXP01` (Europa). `GXXE01` (Estados Unidos) es la referencia
prioritaria para un futuro contraste de decompilación, condicionado a la compatibilidad de
región y revisión. `GXXJ01` (Japón) aporta contraste regional. Las tres muestras son de
revisión 0. Old 3DS y New 3DS compartirán código y un único motor nativo. ORIGINAL y
ENHANCED mantendrán la misma lógica. [Regiones y revisión](03_regional_disc_comparison.md)

Los identificadores propuestos para el port son `es`, `en`, `fr`, `de`, `it` y `ja`.
Todavía se desconocen los valores internos de XD y sus reglas de selección. La región
identifica una edición de disco, el idioma es una propiedad de contenido o preferencia y la
revisión identifica una edición binaria dentro de una región. La salida de vídeo y la
cadencia de simulación requieren comprobaciones propias. La ficha 12949 de OGDB cubre
la distribución de Alemania, Austria y Suiza, con carátula `DOL-GXXP-NOE` y disco
europeo `DL-DOL-GXXP-EUR`. Atribuye cinco idiomas al texto del juego. En una nota
comunitaria, OGDB indica que se puede seleccionar salida de 60 Hz manteniendo pulsado B
al aparecer el logotipo de GameCube durante el arranque. La fase A no ensayó la nota.
La salida de vídeo, la cadencia de presentación y la frecuencia de lógica requieren
evidencias propias. [Ficha 12949 de OGDB](https://ogdb.eu/index.php?gameid=12949&section=game)

## Qué idiomas respalda cada evidencia

| Edición | Publicación del fabricante consultada | Catálogos comunitarios del disco original | Evidencia propia |
|---|---|---|---|
| `GXXP01` | Las fichas actuales de Nintendo ES y UK indican un lanzamiento en 2005 y documentan presentaciones en español e inglés. La lista completa de idiomas del disco no figura en esas fichas | Inglés, alemán, francés, español e italiano. OGDB los atribuye al texto en la distribución de Alemania, Austria y Suiza. PokémonCompletion los reporta para PAL | Dos series de cinco sufijos nominales, también presentes en EE. UU. Banner BNR2 con seis bloques de metadatos idénticos entre sí |
| `GXXE01` | El escaneo del manual norteamericano de Nintendo muestra una presentación inglesa y páginas en francés según la indexación consultada por Codex. Son idiomas del impreso | Inglés | Banner BNR1 con un bloque. Diez sufijos compartidos con Europa. Su presencia no acredita que el juego ofrezca esos idiomas |
| `GXXJ01` | Ficha original japonesa de Nintendo, con título y material editorial en japonés | Japonés | Banner BNR1 con un bloque. Los diez nombres BIN de las otras dos regiones no aparecen en la FST auditada |

La tabla distingue el idioma visible en la documentación oficial del repertorio atribuido
al disco por catálogos. La estructura del banner, las etiquetas de sus campos y los
sufijos de archivo no identifican por sí solos textos del juego. En las muestras directas no
se estableció de manera concluyente un idioma de recurso interno ni se verificó la selección
en ejecución. La edición europea y la estadounidense difieren en archivos acreditados.
Sigue abierta la comparación entre los recursos de sus variantes de inglés.
[Inventario de candidatos y observaciones](10_language_resource_candidates.md)

## Comparación regional acreditada

Se compararon los bytes de las rutas FST, los índices originales, las extensiones y los
SHA-256 de archivo ya calculados en IO-02.2. Hay **7.710 entradas** y **2.633 rutas**.
Son comunes a las tres ediciones 2.515, otras 47 solo a Europa y Estados Unidos y otras
71 solo a Europa. En 236 rutas comunes los tres contenidos difieren. El conjunto
tiene 3.208 grupos por tamaño y SHA-256, con 2.222 grupos representados en las tres
regiones, incluso si hay alias de ruta. Las tres ediciones tienen la misma estructura
de directorios FST, con nueve registros en total, incluidas las tres raíces. Las
rutas parcialmente compartidas o exclusivas son entradas de raíz.

| Par de ediciones | Rutas compartidas | Mismos bytes por tamaño y SHA-256 | Bytes distintos | De las distintas, mismo tamaño |
|---|---:|---:|---:|---:|
| Europa / EE. UU. | 2.562 | 2.279 | 283 | 65 |
| Europa / Japón | 2.515 | 2.222 | 293 | 67 |
| EE. UU. / Japón | 2.515 | 2.223 | 292 | 85 |

Se observaron las extensiones `.fsys`, `.bin`, `.bnr`, `.samp` y `.toc`.
Los tres `.samp` lógicos coinciden por contenido entre regiones. Los `.bnr` y
el `.toc` difieren en cada comparación regional. Los diez BIN adicionales de
Europa y EE. UU. difieren por tamaño y SHA-256. Sus sufijos sólo sugieren variantes.
Las 71 rutas exclusivas europeas son FSYS. Entre Europa y EE. UU. hay 271 FSYS
de la misma ruta con contenido distinto. Frente a Japón son 289 para Europa y 288 para
EE. UU. Los hashes caracterizan diferencias de bytes y las funciones de esos cambios
siguen abiertas. [Inventario FST](04_file_inventory.md) · [Inventario FSYS](08_fsys_member_inventory.md)

## Selección original y alcance de las hipótesis

La configuración PAL de GameCube ofrece un ajuste de idioma del sistema. La documentación
comunitaria vincula la preferencia del IPL y la SRAM con la elección de idioma e indica que
Colosseum y XD PAL siguen la preferencia disponible. PokémonCompletion reporta inglés
ante neerlandés en PAL. Se conserva como hipótesis por comprobar para el disco y
la revisión del proyecto. Los valores del ajuste de consola y el orden de bloques
de un banner pertenecen a interfaces distintas del identificador de mensajes del juego.
Queda por localizar cómo XD resuelve recursos, su valor predeterminado, el tratamiento de
preferencias no disponibles y cualquier posibilidad de selección posterior al arranque.
[WiiBrew, Open Sram Language Modifier](https://wiibrew.org/wiki/Open_Sram_Language_Modifier) ·
[PokémonCompletion, compatibilidad de tercera generación](https://pokemoncompletion.com/VersionCompatibility/GenIII)

## Codificaciones, glifos y controles

| Representación | Evidencia y alcance |
|---|---|
| ASCII | Sirve para los metadatos de nombres ya observados y para probar muestras. Su compatibilidad con varias codificaciones deja abierta la interpretación |
| Occidental de un byte, incluidos Windows-1252 e ISO-8859-1 | Las pruebas de compatibilidad sobre comentarios del banner occidental aceptaron ambas. La ventana examinada no permite elegir una de ellas |
| UTF-8 y UTF-16 | Se contrastó compatibilidad estricta de muestras, incluyendo BE y LE para UTF-16. La documentación comunitaria de tablas de mensajes describe unidades Unicode de dos bytes, con terminación y controles propios. Se desconoce la variante exacta en los miembros de XD del corpus |
| Shift-JIS | En la bibliografía aparece como representación de texto del banner o de ciertos datos japoneses de la plataforma. Un comentario BNR1 japonés compatible también es compatible con ASCII. Los datos japoneses de otros subsistemas requieren verificación independiente |
| Tabla personalizada, índices de glifos y códigos de control | Los estudios de fuentes y enlace GBA distinguen mapas de caracteres, glifos y transformaciones regionales. La investigación de mensajes comunitaria propone identificadores y offsets, terminadores y controles de salto, estilo o sustitución. La terminación de una cadena, la semántica de un control y su representación gráfica requieren ensayos distintos |

La comprobación futura debe cubrir tildes, diéresis, ñ, Ñ, ¿ y ¡, signos y diacríticos
franceses, alemanes e italianos, kana y kanji, puntuación, símbolos y saltos de línea.
También debe distinguir texto visible de sustituciones de variables y controles. No se
acreditó todavía la presencia de esos glifos en fuentes concretas del corpus. Bulbapedia
reporta diferencias entre fuentes de Colosseum y XD y entre regiones para algunos caracteres.
El alcance de sus ejemplos de comunicación con GBA es diferente del de una tabla FSYS.
[Estudio comunitario fijado](https://bulbapedia.bulbagarden.net/w/index.php?title=GameCube_character_encoding_(Generation_III)&oldid=4232017) ·
[Tutorial de StarsMmd](https://projectpokemon.org/home/tutorials/rom/stars-pok%C3%A9mon-colosseum-and-xd-hacking-tutorial/part-2-text-editing-r6/) ·
[Unicode 17.0, capítulo 3](https://www.unicode.org/versions/Unicode17.0.0/core-spec/chapter-3/)

## Arquitectura conceptual

1. El motor pide mensajes o recursos por una clave propia y un contexto. La capa de
   recursos conserva el identificador original con su espacio de nombres, contenedor, región
   y revisión cuando su identidad se acredite. El lector portable IO-01 queda como base para
   comprobaciones de rango futuras.
2. Una elección explícita del usuario en el port prevalecería sobre la preferencia de
   consola. La consola serviría de propuesta inicial. Antes de activar la elección, se
   comprobaría la disponibilidad por idioma, región, revisión y familia de recurso.
3. Los recursos compartidos se identificarían por procedencia y compatibilidad comprobadas.
   Las correspondencias de esta fase no autorizan mezclar bases regionales. Una alternativa
   de idioma se declararía por edición y conjunto de recursos, con indicación visible del
   idioma efectivo. Un recurso requerido sin alternativa compatible produce un diagnóstico.
4. Las traducciones comunitarias externas necesitarían identificadores y versiones de
   esquema compatibles, procedencia de la base, cobertura y validación de referencias y
   controles. El formato de paquete y el comportamiento ante paquetes incompletos quedan
   abiertos. Los recursos comerciales procederán de las copias legítimas locales.
   [Política de recursos](../ASSETS_POLICY.md) · [Arquitectura](../audit/05_arquitectura.md)

## Fuentes y procedencia

Consultadas el 8 de diciembre de 2026. Las páginas sin identificador de edición se fijan
por URL y sección consultada. Sólo se emplearon hechos descriptivos. Se mantienen los
requisitos de independencia de implementación y la regla 8 de CLAUDE sobre región y revisión.

| Clase y autor o proyecto | Revisión, sección y afirmación respaldada | Licencia declarada, alcance o dependencia |
|---|---|---|
| Oficial · Nintendo Europa | Fichas actuales [ES](https://www.nintendo.com/es-es/Juegos/Nintendo-GameCube/Pokemon-XD-Tempestad-oscura-268588.html) y [UK](https://www.nintendo.com/en-gb/Games/Nintendo-GameCube/Pokemon-XD-Gale-of-Darkness-268588.html), con fecha de lanzamiento 18-11-2005. Presentación comercial regional | Copyright Nintendo y titulares de Pokémon. Sin lista técnica de idiomas del disco |
| Oficial · Nintendo Japón | [Micrositio original GXXJ](https://www.nintendo.co.jp/ngc/gxxj/index.html), ficha de 04-08-2005. Identidad, mercado y presentación oficial japonesa | Material comercial con derechos reservados. Alcance editorial |
| Oficial · Nintendo de América | [Manual del título, montaje escaneado de gamesdatabase.org alojado por Pokémon Project](https://pkproject.net/juegos/manual/manual-GC-Pokemon-XD-Tempestad-Oscura-EN.pdf), portada y arranque, y [manual de consola DOL-101, opciones](https://csassets.nintendo.com/noaext/image/private/t_KA_PDF/gcn101_manual_english?_a=DATAg1AAZAA0#page=11). Distinguen el impreso y los ajustes de consola | Copyright de Nintendo y titulares. El escaneo del título carece de capa de texto. El manual de consola es norteamericano |
| Comunitaria · OGDB / MightyM y Charli | [Ficha 12949](https://ogdb.eu/index.php?gameid=12949&section=game), creada el 15-10-2006 y actualizada el 20-04-2015. Distribución de Alemania, Austria y Suiza con disco GXXP. Lista de cinco idiomas de texto y nota de activación de la salida de 60 Hz | Sin licencia explícita en la ficha. Catálogo documental sin ensayo propio de esta fase |
| Comunitaria · PokémonCompletion | [Gen III, Game Versions](https://pokemoncompletion.com/VersionCompatibility/GenIII). Idiomas regionales y alternativa reportada para neerlandés | Sin licencia ni revisión inmutable identificadas. Agrupa ambos títulos y no documenta por revisión binaria el mecanismo |
| Comunitaria · WiiBrew, artículo del modificador de SRAM | [Open Sram Language Modifier](https://wiibrew.org/wiki/Open_Sram_Language_Modifier), descripción y ajustes. Relación entre preferencia, IPL y SRAM | Licencia específica del texto sin verificar aquí. La herramienta declara dependencia de YAGCD y libogc. No se ejecutó ni se consultó su implementación |
| Comunitaria · YAGCD / groepaz y colaboradores | [§14.1 BNR](https://hitmen.c02.at/files/yagcd/yagcd/chap14.html#sec14.1), edición web consultada. Posiciones, tamaños y variantes de banner | Licencia explícita no identificada. La descripción de codificación es general y quedó contrastada sólo por compatibilidad |
| Comunitaria · Dolphin | [VolumeGC.cpp](https://github.com/dolphin-emu/dolphin/blob/f0519d4f6cfa650846674d0b15849035b4c27e74/Source/Core/DiscIO/VolumeGC.cpp), revisión de IO-02.1. Primera lengua de BNR1 según región y bloque inicial inglés para BNR2 | GPL-2.0-or-later. Es documentación técnica indirecta del banner, sin relación probada con la selección interna de XD |
| Comunitaria · StarsMmd y participantes | [Part 2: Text Editing](https://projectpokemon.org/home/tutorials/rom/stars-pok%C3%A9mon-colosseum-and-xd-hacking-tutorial/part-2-text-editing-r6/), discusión de tablas, identificadores, offsets y unidades de texto | Sin licencia explícita ni revisión inmutable identificadas. Observaciones sobre variantes de Colosseum y XD, con alcance desigual |
| Comunitaria · StarsMmd | [GoD-Tool, README](https://github.com/StarsMmd/GoD-Tool/blob/c39f0100a4b81819a5d7552af81b7adaaf7f3f8c/README.md), alcance de la herramienta y secciones de edición y reconstrucción. Documenta una herramienta para Colosseum y XD, incluida la familia de mensajes | GPL-3.0. Comparte autor con el tutorial y declara referencias y dependencias. La referencia sólo acredita el alcance de la herramienta |
| Comunitaria · Bulbapedia | [GameCube character encoding, revisión 4232017](https://bulbapedia.bulbagarden.net/w/index.php?title=GameCube_character_encoding_(Generation_III)&oldid=4232017), Unicode, fuentes y comunicación GBA | [CC BY-NC-SA 2.5 para contenido original de la wiki](https://bulbapedia.bulbagarden.net/w/index.php?title=Bulbapedia:Copyrights&oldid=4238602). Alcance específico por juego, región y subsistema |
| Normativa · Unicode Consortium | [Unicode 17.0.0, capítulo 3](https://www.unicode.org/versions/Unicode17.0.0/core-spec/chapter-3/), conformidad, formas y esquemas de codificación | Condiciones de uso de Unicode. Define codificaciones, con independencia de la elección hecha por XD |

Durante la auditoría inicial, Claude Code recibió HTTP 403 al consultar el tutorial
de ProjectPokemon y las revisiones citadas de Bulbapedia. Es un resultado de acceso
para esa comprobación. Tampoco pudo confirmar la sección francesa mediante extracción
de texto del escaneo. La ausencia de capa de texto limita ese método. Codex consultó
la indexación de las páginas 15 y 16 del PDF, que identifica material impreso en francés.
Esta evidencia se limita al manual. [Página 15](https://pkproject.net/juegos/manual/manual-GC-Pokemon-XD-Tempestad-Oscura-EN.pdf#page=15) ·
[Página 16](https://pkproject.net/juegos/manual/manual-GC-Pokemon-XD-Tempestad-Oscura-EN.pdf#page=16)

La lista funcional de idiomas, las rutas de recursos necesarias para cada uno, el contenido
de miembros comprimidos, la comparación de las variantes inglesas y las pruebas físicas
siguen pendientes. El catálogo privado conserva los metadatos y la procedencia de las
muestras. [Candidatos y fases siguientes](10_language_resource_candidates.md)
