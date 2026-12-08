# 11 — Especificación experimental de LZSS en FSYS

IO-02.4-B estudia los miembros marcados LZSS de Pokémon XD, revisión 0 en las tres regiones. LZSS
describe una familia de compresión con literales y referencias a un diccionario deslizante. Este
documento fija el dialecto que se ensayó para FSYS y el contrato defensivo de la sonda de PC.
[Validación experimental](12_lzss_experimental_validation.md)

## Evidencia y procedencia

Consulta del 8 de diciembre de 2026. La cabecera, los tamaños y el bit de compresión se contrastaron
en XD durante IO-02.3-R1. Las reglas de los tokens y del anillo se formularon a partir de descripciones
técnicas y se ensayaron con una implementación propia. [Estructura FSYS](06_fsys_container.md) ·
[Investigación de cabeceras](07_fsys_compression_research.md)

| Fuente y revisión | Evidencia, licencia y límites |
|---|---|
| Manurocker95, GameCube2Unity, publicación de 11-08-2026, mensaje 505545, §§18.6–18.9. [Publicación](https://whackahack.com/foro/threads/gc-ingenieria-inversa-de-los-modelos-3d-de-pokemon-colosseum-y-pokemon-xd-gamecube2unity-game-cube.69324/#post-505545) | Describe los tokens, el anillo, el cursor y el relleno con ceros. El autor acredita el complemento de StarsMmd y comunica ensayos en Colosseum PAL. La publicación carece de licencia explícita y de revisión identificada del código. |
| StarsMmd, Blender-Addon-Gamecube-Models, revisión `dc71de837978a6a2fe8c5082f2840cfafb135235`. [FSYS en esa revisión](https://github.com/StarsMmd/Blender-Addon-Gamecube-Models/blob/dc71de837978a6a2fe8c5082f2840cfafb135235/docs/fsys-tool.html) | Repositorio GPL-3.0 según la revisión previa. Atribuye la implementación a GoD-Tool y la variante a QuickBMS. Codex no pudo abrir la página durante la investigación. Claude Code obtuvo HTTP 200 el 8 de diciembre de 2026 y corroboró la cabecera BE de 16 bytes, sus campos y el anillo inicializado a cero con los mismos parámetros. La licencia del repositorio no aparecía en esa vista. |
| StarsMmd, Project Pokémon, publicación del 10-05-2015 (r5). [Tutorial de descompresión](https://projectpokemon.org/home/tutorials/rom/stars-pok%C3%A9mon-colosseum-and-xd-hacking-tutorial/part-1-file-decompression-and-recompression-r5/) | Describe la firma y los 16 bytes de cabecera y remite a herramientas de terceros. Licencia del texto sin identificar. Las longitudes de esta especificación se apoyan en el cotejo propio con los descriptores de XD. El auditor recibió HTTP 403. |
| Entropymine, entrada del 23-01-2026. [Análisis de Okumura](https://entropymine.wordpress.com/2026/01/23/details-of-okumuras-lzss-compression/) | Describe la gramática del programa de Haruhiko Okumura y permite formular el contraste entre espacios y ceros en el historial inicial. Licencia del artículo sin identificar. Analiza el programa genérico de Okumura. |
| James A. Storer y Thomas G. Szymanski, JACM 29(4), 1982, DOI `10.1145/322344.322346`. [Ficha ACM](https://doi.org/10.1145/322344.322346) | Referencia bibliográfica de la familia, independiente de FSYS. Derechos reservados por ACM. El auditor recibió HTTP 403. |

## Cabecera y rango

La firma se lee únicamente en el rango delimitado por el descriptor FSYS. En los miembros XD
cotejados, el bit `0x80000000`, la firma y los tamaños concuerdan.

| Offset desde el miembro | Tipo | Interpretación |
|---|---|---|
| `0x00` | 4 bytes ASCII | Firma `LZSS` |
| `0x04` | u32 BE | Tamaño de salida declarado, igual al de `+0x08` del descriptor |
| `0x08` | u32 BE | Tamaño almacenado total `S`, igual al de `+0x14` del descriptor. Incluye la cabecera |
| `0x0c` | u32 BE | Palabra observada a cero en IO-02.3-R1. Función desconocida |

El intervalo de tokens es `[16, S)` y mide `S − 16`. La sonda exige `S ≥ 16` y la coincidencia
del rango, el tamaño del descriptor y la cabecera antes de restar, leer o reservar. Los campos de
32 bits son big-endian. Los tokens del payload se interpretan por bytes.

## Tokens e historial

1. El estado candidato usa un anillo de 4.096 bytes a cero y cursor de escritura inicial 4.078
   (`0xfee`). Cada grupo empieza con un byte de control y representa hasta ocho tokens, del
   bit menos significativo al más significativo.
2. Un bit de control a uno consume un literal de un byte. Se emite el literal, se escribe en la
   celda del cursor y se avanza módulo 4.096.
3. Un bit a cero consume dos bytes de referencia `a` y `b`. La celda inicial es `a + 256 × ⌊b/16⌋`
   y la longitud es `3 + (b mod 16)`. El campo de 12 bits representa una posición absoluta
   de anillo, de 0 a 4.095. Las longitudes representables van de 3 a 18.
4. Cada byte de referencia se lee en orden creciente de origen, se emite y se escribe de
   inmediato en el cursor. Ambos índices vuelven a cero tras 4.095. Esto permite que una referencia
   solapada lea bytes escritos por la propia referencia.

Las 4.096 celdas están disponibles desde el inicio. La sonda permite referencias al historial
inicial, incluso a la celda del cursor. Una posición representable siempre está en el anillo.
Los tokens incompletos y los que rebasan la salida son errores. La variante genérica descrita por
Entropymine inicializa el prefijo del anillo con espacios y conserva 18 ceros al final. Para XD
se mide la sensibilidad de las salidas a la inicialización, con independencia del tamaño obtenido.

## Terminación y políticas defensivas

La sonda termina al producir exactamente el tamaño declarado. Los bits sin utilizar del último
control quedan fuera del flujo interpretado. Se informa cuántos bytes se consumieron y cuántos
quedaron dentro del rango declarado. Una salida de longitud exacta con bytes sobrantes tiene
un estado separado. Para salida cero y payload vacío el resultado es vacío. Para salida cero
con payload se informa consumo cero y se registra toda la cola.

Si faltan bytes para un control, literal o referencia, se informa truncamiento. Si el siguiente
token rebasa la salida, se rechaza antes de copiarlo. El error no devuelve bytes de salida. Se
rechazan discrepancias de tamaños y firmas sin recurrir a un límite alternativo. `+0x0c` se
conserva como metadato opaco.

La sonda de PC limita cada miembro completo a 4.096 bytes y su salida a 65.536 bytes. Cada token
consume al menos un byte y emite de 1 a 18. Las cotas limitan un intento a 4.080 tokens y 65.536
emisiones. Los límites de lectura y memoria del ensayo se detallan en el documento de validación.
El límite de salida es independiente de la razón de expansión observada. Las reglas de error,
padding y terminación son decisiones de la sonda. Su equivalencia con el cargador original
queda por verificar.

## Ejemplos sintéticos

Cada secuencia de esta tabla comienza en el primer byte del payload. Los bytes se expresan en
hexadecimal y la salida declarada aparece en la columna central.

| Payload inventado | Salida declarada | Resultado |
|---|---:|---|
| `01 a5` | 1 | Literal `a5` |
| `01 58 ee f0` | 4 | `58 58 58 58`, copia solapada desde 4.078 |
| `00 ff f0` | 3 | Tres ceros del historial inicial, desde las celdas 4.095, 0 y 1 |
| `00 ff` | 3 | Referencia truncada |
| `01 a5 00` | 1 | `a5`, consumo de dos bytes y un byte sobrante |
