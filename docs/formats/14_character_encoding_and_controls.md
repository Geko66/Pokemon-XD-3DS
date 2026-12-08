# 14 — Codificación, controles e historial inicial

La sonda analiza unidades big-endian de 16 bits dentro de los intervalos de mensajes de
[la tabla de XD](13_message_resource_specification.md). La literatura describe una representación
UTF-16BE y una gramática de control propia. El ensayo comprueba consistencia de unidades y límites,
sin traducir cadenas ni probar su presentación en el juego.

## Unidades y glifos

La unidad `0000` termina el intervalo y `ffff` abre un control. Las unidades se leen a partir de cada
offset; tras un escape de longitud impar, el siguiente par puede comenzar en una posición impar.
Las unidades ordinarias examinadas fueron compatibles con UTF-16BE. El verificador acepta pares
subrogados bien formados y señala los truncados o aislados. Los pares se cubrieron con fixtures
sintéticos. Su validez en el formato original sigue por comprobar, ya que el conjunto con texto
de la selección inicial y EXT1 no contiene ejemplos.

| Muestra | Unidades ordinarias modeladas | ASCII visible | Letras en bloques latinos extendidos | Rango kana | Rango CJK básico/Ext. A |
|---|---:|---:|---:|---:|---:|
| H02 (`IT`) | 2.401 | 2.384 | 17 | 0 | 0 |
| H07 (`US`) | 2.370 | 2.366 | 4 | 0 | 0 |
| H12 (`JP`) | 1.289 | 0 | 0 | 989 | 111 |

H12 también tiene 189 unidades en la categoría restante. El modelo contabiliza las unidades
ordinarias por rangos. H02 y H07 muestran la orientación `00 xx` de los valores ASCII de 16 bits.
Las letras latinas extendidas son compatibles con un repertorio que incluya acentos. Falta
inventariar qué acentos y glifos concretos están disponibles en cada fuente. Los rangos kana y CJK
señalan posiciones Unicode compatibles con texto japonés; el glifo renderizado sigue siendo una
propiedad de la fuente y el contexto. Una muestra vacía con marcador `JP` solo prueba su envoltura.

EXT1 reprodujo el patrón de orientación de las letras ASCII en los cinco recursos occidentales
y amplió la evidencia de bloques latinos extendidos. La tabla japonesa adicional contiene
unidades en rangos kana y CJK. Las cifras son del modelo de intervalos y escapes del ensayo.

| Muestra EXT1 | Unidades ordinarias modeladas | ASCII visible | Letras en bloques latinos extendidos | Rango kana | Rango CJK básico/Ext. A |
|---|---:|---:|---:|---:|---:|
| C01 (`FR`) | 2.044 | 1.992 | 52 | 0 | 0 |
| C02 (`GE`) | 2.378 | 2.334 | 44 | 0 | 0 |
| C03 (`UK`) | 2.137 | 2.136 | 1 | 0 | 0 |
| C04 (`SP`) | 2.265 | 2.189 | 49 | 0 | 0 |
| C05 (`US`) | 2.137 | 2.136 | 1 | 0 | 0 |
| C06 (`JP`) | 1.195 | 0 | 0 | 896 | 127 |

Las categorías restantes contienen 27 unidades en C04 y 172 en C06. Las categorías anteriores
miden rangos y patrones binarios. La disponibilidad de signos, diacríticos y glifos individuales
requiere verificar las fuentes y la presentación en ejecución.

ASCII, UTF-8 y Shift-JIS siguen siendo referencias de contraste para otras familias o subsistemas.
En estas tablas, los offsets, terminadores y controles respaldan un flujo de unidades BE, que un
conversor tendría que separar de los escapes antes de convertir. Un escalar Unicode y el glifo
usado al final pueden discrepar, como describe Bulbapedia para Colosseum y XD.
[Referencia de codificación](https://bulbapedia.bulbagarden.net/wiki/GameCube_character_encoding_(Generation_III)) ·
[RFC 2781](https://www.rfc-editor.org/rfc/rfc2781.txt)

## Controles observados

Tras `ffff` hay un byte de control y, según el código, parámetros. Las fuentes describen controles
de 3 bytes sin parámetros, 4 con un parámetro de un byte y 7 con cuatro bytes de parámetros.
La sonda aplica anchuras documentadas cuando existen. Para un código de anchura desconocida, el
modo estricto detiene el intervalo y el modelo diagnóstico prueba cero parámetros. Los recuentos
siguientes corresponden a ese modelo. La selección inicial aporta 41 intervalos no vacíos
y la ampliación, 90.

| Código tras `ffff` | Parámetros usados | Inicial | EXT1 | Total | Interpretación propuesta y confianza |
|---|---:|---:|---:|---:|---|
| `00` | 0 | 164 | 315 | 479 | Salto de línea descrito públicamente. Comportamiento en ejecución sin comprobar. |
| `02` | 0 | 36 | 60 | 96 | Espera/fin del diálogo según la documentación. Comportamiento en ejecución sin comprobar. |
| `03` | 0 | 60 | 121 | 181 | Espera y continuación según Bulbapedia. Las descripciones comunitarias difieren en el detalle. |
| `04`, `05`, `06` | 0 cada uno | 84 de cada uno (H12) | 89 de cada uno (C06) | 173 de cada uno | Inicio de base, transición a texto auxiliar y fin de furigana según Bulbapedia. Presentación japonesa sin verificar. |
| `59` | 0 en el modelo, anchura sin verificar | 95 | 175 | 270 | El modelo con 3 bytes totales cierra los límites sin cola. El papel y la anchura nativa quedan abiertos. |

En la selección inicial, seis de los 46 intervalos terminan con las anchuras documentadas,
incluidos los cinco intervalos vacíos; los otros 40 son condicionados. EXT1 añade seis
terminaciones con anchuras documentadas y 84 condicionadas. En total, 12 de 136 intervalos
cierran con anchuras documentadas. El modelo de cero bytes de parámetros para `0x59` permite
cerrar los otros 124. Con ese modelo, los 136 intervalos terminan en su límite y dejan cero
bytes tras el terminador. La longitud real de los parámetros y la semántica de `0x59`
siguen sin verificar.
El carácter nulo se reconoce
como terminador únicamente cuando se lee en posición de unidad, después de consumir el control
y sus parámetros. En un fixture inventado, `ff ff 08 00 00 00 00 00 00` se analiza como un
control con cuatro bytes de parámetro seguido del terminador. La sonda conserva el diagnóstico de
truncamiento ante parámetros incompletos.

Las fuentes sugieren cambios de color y pausas con parámetros, nombres dinámicos y variables.
La selección no verifica su ejecución ni el uso de iconos, códigos de cambio de presentación,
dominios de parámetros o sustituciones. La frecuencia y posición no se usaron para asignarles
semántica. Un futuro lector debe conservar íntegramente los bytes de las secuencias desconocidas
en su intervalo de origen, incluso donde la separación entre control y parámetros siga abierta.
La interpretación de `0x59` debe admitir una anchura configurable. Los offsets delimitan cada
intervalo con independencia de la interpretación del contenido.
[Descripción comunitaria de controles](https://projectpokemon.org/home/forums/topic/35371-part-2-text-editing/)

## Contraste del historial LZSS

El ensayo y la auditoría fijaron criterios estructurales antes de comparar los rellenos.
La auditoría evaluó cabecera, contador, marcador, índice y rangos, terminación, huecos y controles
desconocidos, con la legibilidad fuera del criterio. El único cambio de los decodificadores
fue rellenar con `0x20` los primeros 4.078 bytes del anillo en el ensayo alternativo. La cola
de 18 bytes se mantuvo en cero. En 16/17 muestras cambiaron bytes de salida sin cambiar contadores
LZSS, tamaño final ni consumo. R02 no cambió.

En la selección inicial, los espacios llevan el índice fuera de los límites del miembro en las
ocho tablas, incluso al relajar la comprobación del marcador. Los cambios afectan la cabecera
y el índice en las ocho, y también la zona posterior al índice en H07. Las otras nueve muestras
no aportan tablas de referencia para este contraste.

El mismo resultado estructural se obtiene en los seis miembros de EXT1. En cada uno cambian
13 bytes de cabecera y entre 21 y 24 bytes de índice. Los bytes posteriores al índice, la
longitud de salida, el consumo y los contadores LZSS coinciden para ambos rellenos. El acumulado
es de 22 salidas sensibles en 23 muestras. Con ceros, las 14 tablas son estructuralmente coherentes.
Con espacios, las 14 cabeceras contienen un contador `0x20xx` que sitúa el final del índice fuera
del recurso. El director técnico autorizó el relleno a cero como configuración provisional del
futuro descompresor de producción. La rutina del cargador original sigue por comprobar.
En ninguna de las dos selecciones se observaron lecturas de las últimas 18 celdas antes de
sobrescribirlas. IO-03 debe cubrir esas celdas con pruebas sintéticas.

Se reprodujeron las 29 pruebas con fixtures inventados y las 1.024 variantes malformadas
deterministas de la investigación inicial (semilla 9.228). EXT1 añadió ocho fixtures para
marcadores, comparación de IDs y presupuesto de lectura, y tres regresiones para la
adaptación entre CSV y el lector de offsets. El parser estructural y el decodificador LZSS
conservan sus versiones previas. Estas comprobaciones cubren el contrato de las sondas en PC.
