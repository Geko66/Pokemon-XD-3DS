# Descompresor LZSS del extractor (IO-03.5)

Implementación C11 publicada, con auditorías independientes satisfactorias.
El módulo interpreta
la cabecera y el flujo LZSS de un miembro y entrega sus bytes. El significado
de los datos obtenidos corresponde a etapas posteriores.

## Formato y fuentes

| Componente | Regla | Fundamento |
|---|---|---|
| Cabecera | 16 bytes. Firma ASCII `LZSS`. El tamaño expandido, el tamaño total almacenado y la palabra opaca son u32 big-endian a partir de los offsets 4, 8 y 12. Se conserva la palabra opaca. | [IO-02.4-B](11_lzss_algorithm_specification.md) y [LZ-01](16_extractor_architecture.md#lzss-y-tablas-de-mensajes). |
| Control | Cada byte de control describe hasta ocho tokens, del bit menos significativo al más significativo. Un bit a uno consume un literal. Un cero consume una referencia de dos bytes. | [Especificación del dialecto](11_lzss_algorithm_specification.md). |
| Referencia | Con bytes `a,b`, la posición absoluta es `a + 256 × ⌊b/16⌋` y la longitud es `3 + (b mod 16)`. Todas las combinaciones completas representan una posición entre 0 y 4.095 y una longitud entre 3 y 18. | [Especificación del dialecto](11_lzss_algorithm_specification.md). |
| Historial | 4.096 celdas inicialmente a cero y cursor de escritura en `0xfee`. Se copia de una en una con avance circular de origen y destino, permitiendo reutilizar bytes escritos por la propia referencia. | [Validación IO-02.4-B](12_lzss_experimental_validation.md) y [contraste de rellenos IO-02.4-C](14_character_encoding_and_controls.md#contraste-del-historial-lzss). |
| Resultado estricto | El tamaño almacenado incluye la cabecera y debe ser igual a la extensión recibida. El flujo debe emitir exactamente el tamaño expandido y consumir la extensión completa. Los bits sin usar de un control ya consumido se ignoran. | [LZ-02](16_extractor_architecture.md#lzss-y-tablas-de-mensajes) y [T-LZ-02](17_extractor_validation_and_security.md). |
| Presupuestos | El máximo por miembro es 512 MiB de salida. Se aceptan límites menores para entrada, salida y número de tokens y una capacidad de destino independiente. | [SEC-04](17_extractor_validation_and_security.md). |

Los ceros son el perfil de trabajo provisional. Las comparaciones anteriores
usaron una selección de 23 muestras y dejaron sin demostrar el comportamiento
nativo al referenciar las 18 últimas celdas al inicio. Las pruebas nuevas
ejercitan esas celdas con flujos inventados. La compatibilidad regional y la
equivalencia general con el historial nativo siguen pendientes en IO-03.8.

## API, errores y recursos

Las declaraciones y el contrato de propiedad se encuentran en
[`xd_lzss.h`](../../tools/extractor/include/xd_lzss.h) y
[`xd_lzss_fsys.h`](../../tools/extractor/include/xd_lzss_fsys.h).

- `xd_lzss_decode` recibe un intervalo de entrada y un destino de memoria
  proporcionado por el llamante. Deben ser disjuntos y la entrada debe permanecer
  legible e invariable durante la llamada. Un puntero nulo exige longitud o
  capacidad cero, respectivamente.
- `xd_lzss_decode_to` entrega cada token completo a un callback síncrono.
  El fragmento prestado dura una llamada y contiene de uno a 18 bytes.
  Un callback nulo permite validar y contar con la misma cuota de capacidad.
- `xd_lzss_decode_member` acepta una vista FSYS y el mismo disco prestado
  a esa vista. Valida el índice, el tipo, la cobertura almacenada y la cabecera
  frente a los tamaños y la palabra opaca observados por FSYS.

El éxito informa del consumo y de la producción exactos. `consumed` cuenta
los bytes de campos completos leídos, incluida la cabecera. `produced` y
`tokens` cuentan los bytes y tokens completos aceptados por el sumidero.
`trailing` indica los bytes restantes en caso de `XD_LZSS_TRAILING_INPUT`.
La salida cero exige una extensión de 16 bytes. El módulo rechaza cualquier
token que excedería la salida declarada antes de emitirlo. Si la entrada
se agota antes de completar la salida, el error identifica el campo que falta.

La comprobación final de fuente puede fallar después de entregar todos los
bytes. En `xd_lzss_decode_member` manda el código exterior de
`XdLzssFsysResult`. `decode.code` puede indicar `XD_LZSS_OK` y `produced`
contabilizar el tamaño expandido completo mientras el código exterior informa
`XD_LZSS_FSYS_VIEW_ERROR`. El error invalida el resultado completo.

El descarte es lógico y corresponde al llamante. Su búfer o sumidero puede
conservar una parte o todos los bytes entregados durante la operación. El
módulo no garantiza el borrado físico de esos bytes ni la restauración del
contenido previo. El llamante debe descartar la salida si la operación
falla. Ningún consumidor debe interpretarla, almacenarla ni publicarla.

El algoritmo no asigna memoria dinámica. Usa un historial de 4.096 bytes
y búferes del tamaño de la cabecera o de un token. El adaptador añade una
ventana de entrada de hasta 4.096 bytes y hereda las reservas transitorias
acotadas de `xd_disc_read_exact`. Los tamaños se leen con IO-01 y se validan
antes de procesar el flujo. Una resta acotada protege cada lectura y cada
emisión. El coste del algoritmo es lineal en los bytes consumidos y emitidos.
En FSYS, la lectura añade el coste de resolver bloques CISO y de comprobar la
fuente. El límite global por sesión corresponde al futuro consumidor.

## Integración e INFO-2

La vista FSYS pertenece al objeto de disco concreto con el que se abrió y
lo toma prestado. Toda operación dependiente debe usar ese mismo objeto. El
llamante debe serializar el acceso y mantenerlo abierto y asociado a la misma
fuente durante toda la vida de la vista y de sus operaciones dependientes.
Está prohibido sustituirlo por otro disco o cerrarlo y reabrirlo con una
fuente distinta mientras existan vistas dependientes. Una cabecera de miembro
coincidente no acredita identidad de fuente. La implementación no garantiza
detectar todas las infracciones de este contrato.

Solo se procesan miembros tipados como LZSS y completamente almacenados.
Las lecturas se limitan a la extensión del miembro y pueden cruzar bloques
almacenados de CISO. Un hueco virtual en el miembro se rechaza. Los fallos de
lectura conservan su diagnóstico de disco. El adaptador comprueba la fuente
antes y después de descodificar y respeta su invalidación terminal. Una
comprobación final fallida invalida el resultado completo. Una fuente
`UNVERIFIED` permite únicamente las garantías de diagnóstico heredadas.
Una lease candidata no satisface la exigencia de estabilidad. INFO-1,
INFO-3, INFO-4, INFO-7, LOW-02 y LOW-03 conservan los seguimientos
[acordados en el plan](19_extractor_implementation_plan.md#condiciones-de-entrada-y-sha-256).

## Pruebas sintéticas

CTest registra `lzss.contract`, `lzss.differential`, `lzss.adversarial`,
`lzss.fsys` y `lzss.fsys_faults`. El oráculo construye flujos con referencias
por distancia y calcula la salida usando una secuencia lineal con 4.096 bytes
previos a la primera salida. Se convierte la distancia a dirección absoluta
solo al serializar cada referencia sintética. La semilla `0x35d17f2b` genera
60.000 flujos. La campaña adversarial usa `0x8531a235` para 8.192 casos,
además de 28 cortes consecutivos de un flujo.

Las pruebas adicionales ejercitan de forma explícita las 4.096 posiciones
iniciales, los límites del sumidero, las fronteras de CISO y de la ventana
del adaptador, los offsets por encima de 4 GiB con una fuente nativa
simulada, el EOF tras una lectura corta y los cambios de fuente detectados
durante la lectura y al terminar. Las campañas prueban la interpretación
documentada. El comportamiento de los ejecutables y recursos originales
sigue reservado a la validación autorizada de IO-03.8.

La regresión de múltiples ventanas usa un miembro inventado de 12.393 bytes
almacenados, incluidos 16 de cabecera, y valida los 11.019 bytes de salida.
Tres ventanas de 4.096 bytes y una última de 90 siguen a la lectura de la
cabecera. Una referencia de dos bytes cruza la primera frontera. Su grupo
de control ya había comenzado y la segunda carga relee el primer byte de
la referencia. El arnés comprueba el contenido completo por posición y los
rangos exactos de las lecturas. Una variante inyecta un fallo al intentar
cargar la tercera ventana y verifica el error y los contadores de ese punto.
[Reproducción](../BUILDING.md#12-descompresor-lzss-io-035)

## Auditoría y seguimiento

La implementación y R1 de Codex registraron **478 pruebas CTest superadas en
21 ejecuciones** locales, sin fallos ni omisiones. Cada ejecución repitió los
mismos **60.000 flujos diferenciales** y **8.192 casos adversariales**, además
de los 28 cortes consecutivos. Los recuentos de esas campañas corresponden a
escenarios internos de los objetivos CTest.

La auditoría funcional independiente de Claude Code obtuvo **PASS** en 21
ejecuciones de sus matrices Windows y Linux aislado. Usó un oráculo y un
codificador propios. Comparó **64.000 flujos diferenciales** (63.882 únicos por
flujo y tamaño), comprobó **9.000 casos adversariales**, **11.667 casos dirigidos
y truncamientos** y **91 escenarios de inyección de fallos** en la integración.
No observó discrepancias diferenciales, éxitos falsos ni diagnósticos de los
sanitizadores en las configuraciones que los activaron.

La verificación independiente de R1 superó **206 pruebas del proyecto**. La
nueva regresión detectó **20 de 20 mutaciones focalizadas**, nueve de ellas
detectadas exclusivamente por esa regresión. Confirmó la identidad del código
de producción y de las declaraciones públicas. Quedaron resueltos L35-1
(descarte lógico), L35-2 (identidad del disco), L35-3 (regresión de múltiples
ventanas) y L35-4 (indicador del ROADMAP). En el caso correcto se leyó la
cabecera de 16 bytes seguida de cuatro cargas de ventana. La última tuvo 90
bytes. La referencia partida y el fallo de lectura de la tercera ventana
conservan la cobertura descrita en la sección anterior.

El commit de implementación `4ffe1ae2ee81c969288c17a665889d92b6061e9a` se
publicó en `main`. La auditoría independiente de publicación verificó que los
diez jobs públicos del extractor superaron los cinco objetivos LZSS y ejecutaron
ambos recorridos de R1. El director técnico aprobó el cierre técnico. Los
resultados de CI, los siete INFO y el presupuesto global de memoria que deberá
definirse y verificarse en IO-03.6 constan en el
[plan](19_extractor_implementation_plan.md#condiciones-de-entrada-y-sha-256).

La evidencia experimental corresponde a datos sintéticos. El historial inicial
a cero sigue siendo provisional y la compatibilidad comercial completa queda
pendiente de validación autorizada en IO-03.8.
