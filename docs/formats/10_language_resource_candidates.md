# 10 — Candidatos a recursos lingüísticos

## Método

Se cotejaron los manifiestos auditados de IO-02.2 e IO-02.3-R1 por bytes de ruta, región
y revisión. Se conservaron los metadatos de origen, los nombres cortos y alternativos,
los tipos numéricos, la palabra identificadora, las longitudes almacenadas y declaradas,
la firma, las banderas y el estado de compresión. Los miembros se acotaron al intervalo
de datos validado de su FSYS. Las etiquetas de investigación pueden solaparse.

La confianza **Verificado** se aplica a un hecho observado como la firma del banner.
**Probable** requeriría evidencias complementarias sobre una función. Los candidatos a
funciones quedan **Inferido** cuando provienen de nombres, tipos o extensiones. Un formato,
codificación o correspondencia que las pruebas no determinan queda **Desconocido**.
Se preservan los niveles históricos de R1, incluido cero miembros Probable. Una firma
THP acredita el contenedor de vídeo y no indica que tenga texto o voces localizadas.

| Indicador de búsqueda | Qué queda por comprobar |
|---|---|
| `.msg` y tipo `0x0a`, nombres de diálogo o historia, o nombres asociados a combate | Si son tablas de mensajes, cómo se identifican sus mensajes y cuáles corresponden a diálogos, historia o combate |
| Nombres de interfaces, menús y objetos | Si el texto está en una tabla, un recurso gráfico u otra estructura. Nombres de Pokémon, de movimientos y descripciones siguen sin asignación específica |
| Nombres de créditos y posibles imágenes de interfaz | Si contienen texto incorporado, referencias a mensajes, subtítulos o sólo arte |
| `.fnt`, tipo `0x0c` y nombres de fuente | Cobertura de glifos, mapas e índices, asociación con estilo, idioma o pantalla |
| Archivos de audio y nombres de contexto | Si existe voz y si alguna variante depende de idioma. Los tres archivos FST de audio candidatos tienen el mismo contenido lógico en las tres ediciones |
| Dos series de sufijos y formato de banner | Posible relación con localización. El recurso que determina la selección de idioma sigue sin localizarse |

[Atribuciones y codificaciones](09_regional_language_research.md#codificaciones-glifos-y-controles)

| Evidencia o selección | Europa | EE. UU. | Japón |
|---|---:|---:|---:|
| Miembros FSYS examinados por metadatos | 9.345 | 8.419 | 8.016 |
| Candidatos registrados, incluidas entradas FST | 1.196 | 688 | 565 |
| Entradas FST candidatas | 14 | 14 | 4 |
| Candidatos FSYS con cabecera LZSS coherente | 1.154 | 646 | 533 |
| Candidatos FSYS de almacenamiento directo aparente | 28 | 28 | 28 |
| Candidatos a mensajes por tipo `0x0a` o extensión | 770 | 211 | 183 |
| Candidatos a fuente por tipo, extensión o nombre | 58 | 205 | 175 |
| Casos con sufijo preferido `.msg` y tipo `0x0a` | 45 | 26 | 19 |
| Casos con sufijo preferido `.fnt` y tipo `0x0c` | 17 | 26 | 18 |

Las diferencias de recuento miden el alcance del criterio de selección y la disponibilidad
de metadatos. El texto y el significado de una tabla siguen pendientes. Los 28 candidatos
directos por región se mantienen como observaciones reutilizadas de R1, con 9 prefijos
THP reconocidos y 19 formatos desconocidos. No se hallaron miembros candidatos directos
por tipo de tabla de mensajes o fuente en cada grupo de 28. Los miembros directos sólo
entraron por indicios nominales de contexto y no se eligieron para lecturas nuevas.
Los candidatos de las categorías sin evidencia específica siguen abiertos como líneas de
investigación, incluidos los nombres de Pokémon, movimientos, descripciones y la
configuración de idioma.

## Lecturas acotadas

Los diez BIN corresponden a dos familias nominales de cinco sufijos, situadas en la raíz y
presentes en Europa y EE. UU. Los veinte archivos se comprobaron en memoria con dos ventanas
de 128 bytes, una al inicio y otra al final. Las veinte cabeceras quedaron sin firma
reconocida por el conjunto ensayado. No apareció una secuencia aceptada por la heurística de
tres o más palabras BE alineadas, positivas desde el byte 128, contenidas en el archivo y
estrictamente crecientes dentro de la ventana. La búsqueda sólo cubre esas ventanas y
esa representación. Las tablas en otras posiciones o con otro layout quedan por evaluar.
Los nombres, los tamaños, la presencia en ambas regiones y los SHA-256
distintos no resuelven su formato, su compresión propia ni su función. No se deduce un
repertorio de idiomas a partir de esos sufijos.

El banner se examinó a partir de su firma y sus campos descriptivos de ancho fijo. El
`BNR2` europeo tiene seis bloques de 320 bytes con cinco campos no vacíos cada uno. Los
seis bloques coinciden byte a byte entre sí. Las otras dos ediciones tienen `BNR1`
con un bloque y cinco campos no vacíos. Los comentarios del banner occidental se pudieron
leer estrictamente como Windows-1252 e ISO-8859-1. Otras decodificaciones aceptaron
algunas de las mismas secuencias. El comentario japonés es compatible tanto con ASCII
como con Shift-JIS, sin kana ni kanji en la interpretación ensayada del comentario. Un
rastreo de indicios léxicos sobre esos comentarios no asignó un idioma de forma concluyente.
La igualdad europea describe los bloques del banner. Las tablas de mensajes y la
cobertura de fuentes siguen sin verificar.
[Especificación comunitaria de BNR](https://hitmen.c02.at/files/yagcd/yagcd/chap14.html#sec14.1)

Se comprobó la identidad de las tres imágenes autorizadas con SHA-256 físico completo
antes y después. Se abrió cada una en solo lectura y se cotejaron 23 muestras con
sus entradas FST y sus nombres. Se leyeron **7.692 bytes de muestras**, y **8.640 bytes**
al sumar su localización por entradas FST. Esta cifra excluye las cabeceras de identificación
y las pasadas de hash físico. El mayor búfer por lectura de muestra fue de 320 bytes y
el de hash de 1 MiB. Se conservaron firmas conocidas, longitudes e indicadores agregados,
sin registrar bytes de texto, imágenes, glifos ni contenidos de las ventanas.

## Correspondencia regional de miembros

El cotejo se hace dentro de una misma ruta FSYS, comparada por sus bytes originales.
Cada criterio trabaja sobre los miembros que siguen libres tras el criterio anterior.
Se admiten enlaces uno a uno cuando cada lado tiene un único candidato en el otro.
Los niveles se aplican en este orden.

1. **Exacta acreditada.** Tamaño y SHA-256 histórico iguales del contenedor, más
   desplazamiento relativo y longitud almacenada iguales del miembro. El tramo
   acreditado es el almacenado. Si el padre coincide pero difiere el multiconjunto
   de rangos de sus miembros, la sonda señala una contradicción en los metadatos.
2. **Estructural.** Coinciden la palabra identificadora completa, el byte de tipo,
   ambos nombres en sus campos de origen, los tamaños almacenado y de salida declarada,
   las banderas y el estado de compresión. Se cotejan metadatos.
3. **Por nombre.** Se unen los candidatos que compartan al menos una secuencia exacta de
   bytes en la unión de nombre corto y alternativo. Ambos campos comparten el espacio
   de comparación y se omiten los vacíos. La unicidad se exige para el miembro en la
   relación completa, en ambos sentidos. Un nombre corto repetido puede impedir un
   enlace aunque exista un alternativo único. El corpus no contiene enlaces que
   dependan únicamente de que un nombre corto coincida con un alternativo.
4. **Por identificador.** Se usa la palabra identificadora completa entre miembros
   aún libres, con unicidad en ambos sentidos. El alcance del identificador sigue
   limitado al cotejo.
5. **Hipotética.** Se registra el mismo índice sólo si quedan libres ambos miembros,
   coinciden tipo, longitud almacenada y estado de compresión, y ninguno tiene
   candidatos pendientes por nombre o identificador en el otro lado.
6. **Sin correspondencia determinada.** Incluye rutas ausentes, miembros sin candidato
   y empates. Se guardan los índices candidatos pendientes por nombre o identificador.
   Cada miembro aparece una sola vez por par.

Los niveles estructural, nominal, por identificador e hipotético registran indicios de
correspondencia. La identidad de contenido almacenado se acredita en el primer nivel.
La regla alternativa de Claude exige unicidad por cada clave de nombre, por lo que
encuentra 21 parejas adicionales y clasifica por nombre otras 15 que Codex empareja por
identificador. R1 conserva ambos resultados en coordinación y mantiene las parejas y
niveles originales. Las exclusiones de la regla conservadora quedan como posibilidades
por estudiar.

| Par | Exacta por contenedor y rango | Estructural | Nombre | Identificador | Hipotética | Miembros sin correspondencia |
|---|---:|---:|---:|---:|---:|---:|
| Europa / EE. UU. | 5.743 | 1.512 | 563 | 230 | 6 | 1.656 |
| Europa / Japón | 5.494 | 1.620 | 300 | 275 | 1 | 1.981 |
| EE. UU. / Japón | 5.502 | 1.388 | 564 | 541 | 0 | 445 |

Por par cambian los recuentos de miembros en 163, 166 y 11 contenedores
compartidos. Se conservaron por separado las diferencias de nombres alternativos,
tipos, tamaños almacenados, tamaños de salida declarados y perfiles de compresión.
Una diferencia de tamaño sólo acredita un cambio de longitud. Una diferencia regional
puede afectar a contenido, organización o metadatos. El cotejo no atribuye traducción,
censura ni cambios funcionales sin evidencia específica.
[Datos estructurales](08_fsys_member_inventory.md#comparación-regional)

## Preparación de IO-02.4-B

La compresión bloquea la lectura del contenido de 2.333 candidatos. El manifiesto
histórico conserva **15 muestras**, cinco de contenedores distintos por región. En
cada edición se eligieron un mensaje pequeño, otro cercano a 2 KiB de entrada, una
posible fuente, un caso de expansión alta y un control. En EE. UU. y Japón, los
controles etiquetados inicialmente «sin familia» son candidatos a tablas de mensajes
por el tipo `0x0a` y la etiqueta del inventario A. R1 los registra como controles
regionales de mensajes y conserva las etiquetas de origen. El control de Europa
sigue sin familia identificada según los manifiestos.

Los mensajes pequeños de Europa y EE. UU. comparten tamaño y SHA-256 del contenedor
padre y el mismo rango almacenado. Al descontar la cabecera de 16 bytes, ambos
señalan los mismos 11 bytes de flujo en el padre. La copia regional permite probar
dos rutas de localización sobre la misma entrada. La selección histórica contiene
14 grupos de rangos tras reunir esa duplicidad acreditada. Nueve longitudes
distintas prueban al menos nueve flujos diferentes. El número exacto, entre nueve y
catorce, queda abierto para rangos de igual longitud en padres distintos o posiciones
distintas. Coincidir en nombre, identificador o tamaños sólo acredita metadatos. La
igualdad del flujo comprimido se refiere a bytes de entrada. La salida descomprimida
y su tamaño efectivo requieren una validación aparte.

El manifiesto R1 contiene **17 muestras**. Añade un control de EE. UU. que también
representa la máxima expansión declarada del corpus y otro control de Japón. Ambos
tienen familia y confianza desconocidas en R1 de IO-02.3, carecen de etiquetas
lingüísticas en A y quedan sin indicios de tabla de mensajes o fuente por tipo o
sufijo. La selección R1 tiene 16 grupos tras reunir el duplicado acreditado y 11
longitudes distintas, por lo que acredita al menos 11 flujos diferentes. Queda
pendiente el cotejo de bytes dentro de las longitudes repetidas.

| Conjunto | Tamaño almacenado del máximo | Flujo sin cabecera | Salida declarada | Razón máxima a tres decimales |
|---|---:|---:|---:|---:|
| Selección histórica (15) | 2.153 | 2.137 | 17.792 | 8,326 |
| Corpus LZSS (22.501) | 3.913 | 3.897 | 32.896 | 8,441 |
| Selección R1 (17) | 3.913 | 3.897 | 32.896 | 8,441 |

La razón divide el tamaño de salida declarado por el tamaño almacenado menos los
16 bytes de cabecera. Los máximos se comparan como fracciones exactas y se muestran
redondeados a tres decimales al más próximo, con los empates hacia arriba. Se registra
el flujo de cero bytes como razón indefinida. Una salida declarada cero con flujo
positivo da cero. En los 22.501 registros no se observó ninguno de esos casos. Las
cifras proceden de descriptores y cabeceras auditados. Los tamaños efectivos y el
presupuesto de memoria en Nintendo 3DS siguen pendientes.

Cuando se autorice B, el plan es el siguiente.

1. Fijar una especificación independiente a partir de hechos técnicos contrastados y
   documentar procedencia, versión y observaciones propias. Conservar código y fixtures
   externos fuera de la implementación MIT.
2. Diseñar fixtures originales para literales, estado inicial, referencias válidas y
   solapadas, envoltura, apuntes inválidos, cabeceras o tokens truncados, contadores que
   no coinciden y errores de terminación. Distinguir las propiedades demostradas de las
   que requieren validación.
3. Acotar de forma separada la entrada, la salida, la expansión admisible, la memoria
   de trabajo y la cantidad de operaciones. Comprobar tamaños declarados y validar las
   referencias hacia atrás contra la ventana y su historial según la especificación
   validada. Registrar el error estructural, de flujo o de límite, sin producir salida útil
   cuando la entrada incumpla el contrato.
4. Evaluar primero los fixtures. Luego, sobre el conjunto autorizado, comparar tamaños
   efectivamente obtenidos, hashes y diagnósticos frente a una comprobación independiente.
   Registrar máximo de memoria del host y dejar el presupuesto de 3DS para mediciones
   posteriores. [Investigación de cabeceras LZSS](07_fsys_compression_research.md)

La fase actual se limitó a cabeceras auditadas y ventanas de archivos FST. La futura
IO-02.4-C deberá localizar familias de mensajes, validar identificadores y terminadores,
distinguir codificaciones y controles, comprobar mapas de glifos y su cobertura, investigar
voces e imágenes y contrastar la selección de idioma. Ambas fases permanecen pendientes de
autorización.
