# 12 — Validación experimental de LZSS en FSYS

IO-02.4-B procesó en PC las 17 muestras autorizadas de Pokémon XD, revisión 0 en Europa, Estados Unidos
y Japón. Las 17 produjeron exactamente la longitud declarada y consumieron todo el payload almacenado.
La comparación byte a byte determinó **11 flujos comprimidos distintos y 11 salidas distintas**.
[Especificación del dialecto](11_lzss_algorithm_specification.md)

## Alcance y método

La selección histórica de IO-02.4-A contiene 15 muestras. R1 añadió dos controles, para un total de 17
y 16 grupos por contenedor y rango. Se mantuvieron ambos manifiestos. Los 17 miembros abarcan cinco
entradas de `GXXP01`, seis de `GXXE01` y seis de `GXXJ01`. El tamaño de salida declarado más alto de
la selección es 32.896 bytes. La razón máxima declarada es 8,326 en la selección histórica y 8,441 en
R1 y en el inventario del corpus, calculada sobre el tamaño almacenado menos los 16 bytes de cabecera.
Estas razones describen los metadatos de los conjuntos estudiados.
[Selección previa](10_language_resource_candidates.md)

Se verificaron los catálogos de las evidencias previas. Antes de leer los miembros se calcularon los
SHA-256 físicos completos y se contrastaron con el inventario privado. Se verificaron la región,
revisión, FST, contenedor, descriptor, índice, identificador, desplazamiento, longitudes, indicador
de compresión y cabecera de cada entrada. Los tres archivos se abrieron en solo lectura y conservaron
su tamaño, fecha de modificación y SHA-256 físico al terminar. Las rutas y huellas físicas quedan en
la evidencia privada. La declaración de procedencia del propietario sigue siendo una declaración,
independiente de la identidad física de los archivos.

La sonda original en Python usó la biblioteca estándar y procesó un miembro a la vez. Comprobó los
rangos CISO presentes y leyó los contenedores por tramos de hasta 64 KiB para contrastar su identidad.
Los límites del ensayo fueron 4.096 bytes almacenados por miembro, 65.536 bytes de salida, 2 MiB por
contenedor seleccionado y 128 MiB de espacio de direcciones del proceso WSL. Las salidas se mantuvieron
en memoria para calcular hashes y comparar bytes. El pico RSS del proceso en este ensayo fue de 24.000
KiB en PC. La sonda y los manifiestos permanecen en coordinación privada.

## Identidad de flujos y salidas

La longitud se usó para descartar igualdades imposibles. Para las demás comparaciones se usaron SHA-256
separados y cotejo directo, incluido el caso de salidas del mismo tamaño. Los grupos de rango usan
identidad de contenedor y el par desplazamiento relativo y longitud del miembro.

| Unidad comparada | Grupos distintos |
|---|---:|
| Contenedor FSYS completo | 16 |
| Contenedor y rango relativo del miembro | 16 |
| Cabecera LZSS de 16 bytes | 11 |
| Miembro comprimido completo | 11 |
| Payload comprimido | 11 |
| Salida del ensayo | 11 |

Antes del cotejo directo, la selección histórica de 15 muestras tenía un intervalo de 9–14 flujos
distintos y la selección ampliada de 17, de 11–16. El cotejo byte a byte obtuvo 9 y 11 flujos,
respectivamente. H01 y H06 comparten contenedor y rango. H11 tiene el mismo miembro comprimido y la
misma salida que H01 y H06 dentro de otro contenedor.
Los otros grupos repetidos de cabecera, miembro, payload y salida fueron H03/H08, H04/H09/H14 y H10/H15.
Las muestras repetidas se procesaron por separado y quedan registradas como controles regionales.
En ambas selecciones, los grupos de igualdad de cabecera, miembro completo, payload y salida coinciden
por comparación directa de bytes. Esta observación se limita a las muestras estudiadas.

## Resultados de descompresión

| Medida | Resultado |
|---|---:|
| Salidas exactas y con payload consumido por completo | 17/17 |
| Errores estructurales o de descompresión | 0 |
| Bytes sobrantes | 0 |
| Mayor miembro almacenado, con cabecera | 3.913 bytes |
| Mayor payload consumido | 3.897 bytes |
| Mayor salida efectiva | 32.896 bytes |
| Literales y referencias, contando los controles regionales repetidos | 1.526 y 7.078 |
| Referencias solapadas | 1.926 |
| Referencias con envoltura del origen | 46 |
| Vueltas del cursor de escritura | 39 |

La sonda de Codex observó 352 lecturas de celdas aún iniciales en el prefijo del anillo y ninguna en
las 18 celdas finales. La auditoría independiente reprodujo el total de 352 lecturas. Confirmó que
16 de las 17 muestras leen el historial inicial y que sustituir los ceros del prefijo por espacios
cambia esas salidas conservando la estructura del flujo y la longitud. R02 fue la excepción.

Para localizar las posiciones dependientes del historial, Claude Code comparó las salidas obtenidas
con dos rellenos uniformes, `0x00` y `0x01`. En H04 cambiaron 6.545 posiciones. Las 11.247 restantes
derivan de literales, tanto emitidos directamente como copiados por referencias. Ninguna de esas
posiciones contiene el byte de espacio `0x20`. En un tercer ensayo con el relleno de Okumura
(`0x20` en el prefijo y `0x00` en las últimas 18 celdas), la salida completa de H04 contenía
6.545 apariciones de `0x20`.

Esa diferencia respalda la plausibilidad del relleno a cero. El director lo adopta provisionalmente
como hipótesis de trabajo. El relleno del cargador original sigue sin confirmación y la selección
no permite discriminar el de las últimas 18 celdas.

## Pruebas y auditoría

En PC se superaron 35 fixtures inventados, incluidos límites de longitud, cruces de anillo, historial
inicial, grupos de control, truncamientos, errores de cabecera, cola y tamaño cero. También se superaron
2.048 variantes malformadas deterministas con semilla 9.227. Los resultados esperados se definieron a
partir de los bytes inventados y las reglas del formato.

Claude Code registró su implementación de historial lineal y sus resultados antes de consultar la
sonda y los resultados de Codex. Decodificó las 17 muestras con longitud exacta, consumo completo y
cero sobrantes. La comparación de 18 campos por muestra, incluidos los SHA-256 de salida, dio cero
discrepancias. Claude reprodujo los 35 fixtures de Codex y las 2.048 entradas malformadas. Su auditoría
superó 21 pruebas independientes, comparó sus dos decodificadores en más de 9.000 casos y obtuvo
60.000 comparaciones sintéticas coincidentes al contrastar las implementaciones de ambos agentes.

El código de las dos sondas se desarrolló de forma independiente. Ambas comparten las hipótesis del
formato y las fuentes de FSYS, y su coincidencia respalda la especificación ensayada. Sigue pendiente
validarla frente a la rutina del juego original. Este procedimiento aporta contraste técnico y por sí
solo no acredita independencia jurídica.

## Límites y trabajo posterior

La muestra cubre 17 entradas de los 22.501 miembros marcados LZSS. No se asignó significado a los
bytes de salida ni se verificó la restauración NKit. El pico RSS y los límites son de PC. Siguen
pendientes el comportamiento y las mediciones en Old 3DS y New 3DS.

Para IO-03 queda por confirmar el contrato con la verificación independiente, trasladar los casos
sintéticos como regresiones y definir los límites de entrada, salida, memoria y errores del lector
integrado. IO-02.4-C queda pendiente de autorización para contrastar familias de recursos lingüísticos,
codificaciones, controles y selección en ejecución.
