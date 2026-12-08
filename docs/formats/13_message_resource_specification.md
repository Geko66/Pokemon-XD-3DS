# 13 — Estructura experimental de recursos de mensajes

IO-02.4-C comprobó en las tres revisiones 0 de Pokémon XD una hipótesis de tabla de mensajes en el
offset cero del miembro descomprimido. La selección inicial de 17 muestras aportó ocho tablas:
cinco con una entrada vacía y tres no vacías. EXT1 añadió seis tablas no vacías. En las
**23 muestras acumuladas hay 14 tablas identificadas, 9 no vacías y 9 muestras** sin identificar
con este criterio.
[Selección previa](10_language_resource_candidates.md) · [LZSS](11_lzss_algorithm_specification.md)

## Fuentes y procedencia

Consulta de Codex del 8 de diciembre de 2026. La sonda se escribió a partir de descripciones del
formato y verificaciones propias. La lectura CISO, la localización FSYS y el decodificador LZSS
reutilizan las sondas propias de IO-02.4-B, verificadas contra sus hashes. Las fuentes comunitarias
aportan descripciones y pueden proceder de la misma línea de investigación. No se reutilizaron
implementaciones ni tablas de caracteres externas.

| Fuente y revisión | Acceso, evidencia y límites |
|---|---|
| StarsMmd, comentario del 02-06-2015 (editado 13-06-2016), y Tiddlywinks, comentario del 03-03-2016 (editado 04-03-2016), Project Pokémon | El informe final de Codex registra la apertura directa de la página del tutorial y el uso de extractos indexados para los comentarios del hilo. El contrato inicial agrupaba ambas consultas y la auditoría no pudo confirmar independientemente el acceso histórico. Los comentarios describen terminación, escapes y estructura de XD. La observación sobre el marcador poco fiable de Colosseum japonés queda fuera del criterio de XD. Licencia explícita y revisión inmutable sin identificar. El hilo devolvió HTTP 403 a Claude. [Tutorial Part 2: Text Editing](https://projectpokemon.org/home/tutorials/rom/stars-pok%C3%A9mon-colosseum-and-xd-hacking-tutorial/part-2-text-editing-r6/) · [Hilo 35371](https://projectpokemon.org/home/forums/topic/35371-part-2-text-editing/) |
| Colaboradores de Bulbapedia, GameCube character encoding | Codex leyó la página canónica, cuyo pie identificaba la revisión 4232017. Describe UTF-16BE, escapes y diferencias de glifos en Colosseum y XD. La lista de controles es parcial. El enlace a la revisión devolvió HTTP 403 a Claude. [Revisión 4232017](https://bulbapedia.bulbagarden.net/w/index.php?title=GameCube_character_encoding_(Generation_III)&oldid=4232017) · [Licencia de contenido original CC BY-NC-SA 2.5, revisión 4238602](https://bulbapedia.bulbagarden.net/w/index.php?title=Bulbapedia:Copyrights&oldid=4238602) |
| P. Hoffman y F. Yergeau, Internet Society, RFC 2781, febrero de 2000 | Codex consultó el texto del RFC y Claude lo verificó independientemente (HTTP 200). Su alcance aquí es UTF-16, pares subrogados y serialización BE/LE. Copyright Internet Society 2000, distribución permitida según sus términos. [RFC 2781](https://www.rfc-editor.org/rfc/rfc2781.txt) |
| Proyecto XD-3DS, IO-02.4-A y B, base local `fccdb7f` | Las verificaciones regionales, la selección autorizada y el contrato LZSS fijan el universo de muestras. Los documentos propios están bajo MIT. Los catálogos privados se verificaron antes del ensayo. [Regiones e idiomas](09_regional_language_research.md) · [Validación LZSS](12_lzss_experimental_validation.md) |

## Metodología y alcance

Los 17 hashes SHA-256 de salida de la selección inicial con inicialización a cero coinciden con
IO-02.4-B. EXT1 fijó seis miembros distintos de esa selección usando los manifiestos previos.
Se volvió a verificar H02 como control para el cotejo regional. Las 23 muestras produjeron
exactamente su longitud de salida declarada, con consumo completo y cero sobrantes.
Las imágenes autorizadas conservaron su SHA-256 físico completo y su tamaño tras las lecturas.
El inventario de 2.449 candidatos se consultó como metadatos. Los buffers se procesaron por muestra, con los
límites de B de 4.096 bytes almacenados, 65.536 de salida y 128 MiB de espacio de direcciones
del proceso de PC. Se conservaron únicamente estadísticas, identificadores técnicos y hashes
privados. El límite de un índice se valida antes de leerlo. Para los textos, la sonda usa como
cota el siguiente offset distinto o el final del miembro.

La auditoría obtuvo **PASS**. Claude implementó su propia sonda estructural y registró criterios,
pruebas y resultados antes de compararlos con los de Codex. Conocía por `STATE.md` los recuentos de
14 tablas y nueve con texto. Las dos sondas partieron de hipótesis compartidas por el contrato de
investigación. La comparación estructural obtuvo cero discrepancias relevantes y las 17 pruebas
sintéticas independientes fueron satisfactorias. Las diferencias de recuento de unidades se
explicaron por los rangos usados en cada clasificación.

## Cabecera e índice de la selección inicial

Los offsets de esta tabla son relativos al inicio del recurso descomprimido. La hipótesis de
tabla se reconoce por el marcador, la consistencia del índice y los rangos inspeccionados.
Su identificación no depende de la presencia de texto legible.

| Offset | Campo | Evidencia |
|---|---|---|
| `0x00` | Palabra u32 BE | Cero en las ocho tablas. Función desconocida. |
| `0x04` | Contador u16 BE | Valores observados 1, 13 y 15. El índice ocupa ocho bytes por entrada. |
| `0x06` | Dos bytes de marcador | `JP`, `IT`, `US` en la selección. Se registran tal como aparecen. |
| `0x08`, `0x0c` | Dos palabras u32 BE | Cero en las ocho tablas. La descripción de Tiddlywinks propone enlaces en ejecución. Su uso queda sin verificar. |
| `0x10` | Inicio de los pares ID/offset | ID de cuatro bytes BE y offset de cuatro bytes BE relativo al inicio de la tabla. El primer destino por orden de offset coincide con el final del índice en las ocho. |

En las 46 entradas observadas, los IDs son crecientes dentro de cada tabla sin repetidos.
H07 y H12 tienen offsets en un orden distinto del orden de IDs. Las tres tablas con contenido
tienen offsets impares. No hubo offsets compartidos entre las muestras analizadas. La sonda
admite IDs repetidos y offsets compartidos válidos ante la falta de una restricción corroborada.
La cota por el siguiente offset es una política del ensayo. Si una cadena carece de terminador
antes de esa cota, la sonda la marca como incompleta.

| Muestra o grupo | Región o regiones | Marcador | Entradas por tabla | Resultado |
|---|---|---|---:|---|
| H01, H06, H11 | Europa, EE. UU., Japón | `JP` | 1 | Un intervalo vacío, con terminador inmediato. Igualdad binaria verificada en B. |
| H10, H15 | EE. UU., Japón | `JP` | 1 | Otro intervalo vacío, con ID distinto del grupo anterior. Igualdad binaria verificada en B. |
| H02 | Europa | `IT` | 15 | Una terminación con anchos documentados y 14 condicionadas al modelo de control `0x59`. |
| H07 | EE. UU. | `US` | 13 | Trece terminaciones condicionadas al mismo modelo. |
| H12 | Japón | `JP` | 13 | Trece terminaciones condicionadas al mismo modelo. |

En las nueve restantes no se encontró un marcador descrito en la posición `0x06`. Esto delimita
el resultado de la prueba de offset cero. Su formato interno y la posibilidad de tablas incrustadas
quedan abiertos. Los tipos y etiquetas históricas de fuente, menú o control siguen siendo candidatos.

En la sonda independiente, al aplicar únicamente la comprobación de cabecera mínima, tamaño del
índice y rango de offsets, cuatro de esos nueve recursos pasaron la prueba con contador cero y sin
marcador reconocido. H03, H08 y H13 son de tipo `0x0c` y H05 es de tipo `0x06`. El índice sin pares
deja sin casos que comprobar los offsets. H04, H09, H14 y R01 fallaron por offsets fuera de rango, y
R02 por índice truncado. El resultado se limita a aplicar la hipótesis de tabla en el offset cero de
estas muestras. Las cinco tablas identificadas con texto vacío tienen contador uno y un terminador
inmediato en su único intervalo.

Para IO-03, el reconocimiento de esta familia requiere combinar un marcador documentado con una
cabecera coherente, un contador cuyo índice quepa en el recurso y la validación de los pares de
identificador y offset, incluidos los rangos de destino. El marcador por sí solo es insuficiente.
Con un marcador desconocido se debe poder conservar el recurso íntegro y sin clasificación semántica.
Un fallo de reconocimiento en esta prueba no diagnostica corrupción de un recurso desconocido.
La cabecera observada, el orden de IDs y las palabras a cero describen las tablas examinadas.
Los límites previos a cada lectura son políticas defensivas y su comprobación debe preservar
las palabras de función desconocida y evitar convertir observaciones de la muestra en restricciones
universales.

## Relaciones regionales en la selección inicial

H07 y H12 comparten el nombre de contenedor y los 13 IDs. Sus marcadores, tamaños y bytes de
salida difieren. H02 procede de otro contenedor y su conjunto de 15 IDs es disjunto de los de
H07 y H12. El cotejo mantiene separadas identidad binaria, pertenencia a la familia de tabla y
coincidencia de IDs. Las 96 parejas entre regiones incluyen 21 en las que ambos miembros encajan
en la familia. Ocho parejas entre regiones coinciden binariamente según el cotejo directo de B,
corroborado aquí por los hashes. Cuatro de esas parejas corresponden a las tablas con entrada vacía.
La equivalencia semántica y la compatibilidad cruzada siguen sin verificar.

## Ampliación EXT1

Las seis tablas adicionales tienen 15 entradas cada una, palabras opacas a cero y el primer
destino en `0x88`, justo al final del índice. Los IDs son crecientes y únicos por tabla.
Se observaron offsets impares en las seis tablas, con destinos únicos y en orden creciente
en este subconjunto. Las 90 entradas nuevas terminan dentro del intervalo comprobado sin bytes
de cola en el modelo, 6 con anchuras documentadas y 84 condicionadas por la anchura de `0x59`.

| Muestra | Región | Marcador | Bytes almacenados | Bytes de salida declarados y efectivos |
|---|---|---|---:|---:|
| C01 | Europa | `FR` | 1.854 | 4.575 |
| C02 | Europa | `GE` | 2.030 | 5.264 |
| C03 | Europa | `UK` | 1.917 | 4.782 |
| C04 | Europa | `SP` | 1.957 | 5.041 |
| C05 | EE. UU. | `US` | 1.917 | 4.782 |
| C06 | Japón | `JP` | 1.921 | 3.678 |

H02 (`IT`) y C01–C06 corresponden al mismo nombre de contenedor en las tres regiones.
Las 21 comparaciones por parejas de esas siete tablas dieron la misma secuencia de 15 IDs,
en orden estrictamente creciente, y SHA-256 distintos de miembro comprimido, payload y salida.
C03 y C05 comparten tamaño almacenado y de salida y son variantes con marcadores y huellas
distintos. La secuencia de IDs describe la cobertura estructural en esta ubicación. La
equivalencia de los mensajes y la compatibilidad de los recursos siguen pendientes. Las tablas
idénticas con marcador `JP` presentes en las tres versiones muestran que el marcador y la
región son datos distintos.

| Conjunto | Muestras | Tablas | Tablas no vacías | Entradas | Huellas de salida distintas |
|---|---:|---:|---:|---:|---:|
| Investigación inicial | 17 | 8 | 3 | 46 | 11 |
| EXT1 | 6 | 6 | 6 | 90 | 6 |
| Acumulado | 23 | 14 | 9 | 136 | 17 |

Las cinco tablas vacías de la selección inicial se conservan como controles. En el conjunto
acumulado, las 14 tablas identificadas corresponden a 11 contenidos distintos. Las 136 entradas
se cuentan por tabla muestreada y pueden compartir identificador o contenido con otras tablas.
Estas proporciones describen la selección investigada.

## Ejemplo sintético

Ejemplo inventado. Una tabla con contador 1 ocupa 24 bytes de cabecera e índice. Un par con ID 44 y
offset 24 apunta a un literal sintético de 16 bits seguido por `0000`; el miembro mide 28 bytes.
Un offset 23 entraría en el índice y se diagnosticaría fuera de la zona de textos.
