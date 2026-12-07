# 07 — Investigación de compresión en FSYS

## Evidencia experimental

Se contrastó el indicador de compresión de cada descriptor FSYS con los primeros 16 bytes de
su rango de datos para los tres discos XD. R1 confirmó que todos los rangos caben entre el
inicio de datos y el bloque final de `0x20` bytes de su contenedor. Los valores se leyeron en
big-endian. La marca
`LZSS` y los dos tamaños coincidieron con el descriptor en cada miembro marcado.
Para los restantes, el bit estaba desactivado, no apareció `LZSS` en el prefijo y los dos
tamaños del descriptor coincidieron. Se registran como candidatos a almacenamiento directo.
El formato interno de su payload queda fuera de esa inferencia. [Estructura y alcance](06_fsys_container.md)

| Magnitud | `GXXP01` | `GXXE01` | `GXXJ01` |
|---|---:|---:|---:|
| LZSS con cabecera coherente | 8.252 | 7.326 | 6.923 |
| Sin indicador, sin firma LZSS y con longitudes iguales | 1.093 | 1.093 | 1.093 |
| Estado de compresión desconocido | 0 | 0 | 0 |
| Bytes declarados de flujo LZSS sin cabecera | 527.829.102 | 506.579.296 | 498.619.668 |
| Volumen almacenado de todos los miembros | 1.106.692.494 | 1.080.128.640 | 1.076.356.772 |
| Salida declarada de todos los miembros | 1.523.951.309 | 1.455.668.450 | 1.436.028.327 |

La cuenta de LZSS es **22.501** y la de candidatos directos **3.279**. La cantidad de bytes
almacenados suma los rangos de miembros, incluidas las cabeceras LZSS. La cantidad de salida
declarada suma los descriptores. En los miembros LZSS, la razón máxima entre salida declarada
y bytes de flujo declarados fue aproximadamente 8,44 en cada región. Es una relación entre
metadatos. No se verificaron los tamaños efectivos de salida ni la capacidad de descomprimir.

## Cabecera de miembro marcada LZSS

| Offset relativo al miembro | Tipo y longitud | Evidencia |
|---|---|---|
| `+0x00` | 4 bytes ASCII | `LZSS` en todos los miembros con bit `0x80000000` del descriptor |
| `+0x04` | u32 BE | Salida declarada, igual a la palabra `+0x08` del descriptor |
| `+0x08` | u32 BE | Tamaño almacenado declarado, con los 16 bytes de cabecera incluidos. Igual al campo `+0x14` del descriptor |
| `+0x0c` | u32 BE | Cero en los 22.501 casos. Función pendiente |
| `+0x10` | Inicio relativo | Primer byte del flujo según las referencias. Su longitud declarada es el campo `+0x08` de la cabecera menos 16 |

Un ejemplo sintético asigna longitud almacenada 20 y salida declarada 200. Eso delimita
cuatro bytes candidatos de flujo tras la cabecera y una salida declarada de 200 bytes.
La sonda comprueba metadatos. La validez o plausibilidad de esos cuatro bytes exige otra prueba.

## Variante documentada y cuestiones abiertas

Las fuentes técnicas describen una variante LZSS de ventana circular de 4.096 bytes, con
ocho decisiones por byte de control en orden del bit menos significativo al más
significativo. La decisión activa representa un literal y la otra una referencia que
codifica una posición de 12 bits y una longitud de 3 a 18 bytes. La referencia de
GameCube2Unity describe un anillo inicial a cero con escritura inicial en 4.078 y permite
referencias solapadas. StarsMmd describe parámetros de la misma familia y atribuye el
origen a GoD-Tool y QuickBMS. La publicación de GameCube2Unity acredita a StarsMmd y reporta
pruebas en Pokémon Colosseum PAL. La variante sigue pendiente de validación en los flujos de XD.
La bibliografía de LZSS general no especifica esta variante de FSYS.
[GameCube2Unity §§18.6–18.9](https://whackahack.com/foro/threads/gc-ingenieria-inversa-de-los-modelos-3d-de-pokemon-colosseum-y-pokemon-xd-gamecube2unity-game-cube.69324/#post-505545) ·
[Referencia de StarsMmd](https://github.com/StarsMmd/Blender-Addon-Gamecube-Models/blob/dc71de837978a6a2fe8c5082f2840cfafb135235/docs/fsys-tool.html) ·
[Storer y Szymanski, JACM 29(4), 1982, DOI 10.1145/322344.322346](https://dblp.org/rec/journals/jacm/StorerS82.html)

En los datos propios se verificaron firma, bit y tamaños. La inicialización, la interpretación
de tokens, la terminación de flujo, el significado de `+0x0c` y el comportamiento con referencias
solapadas quedan pendientes de pruebas futuras. La fuente GameCube2Unity tolera ciertos tamaños
incoherentes mediante un límite alternativo. Una futura política debe decidir de forma explícita
cómo diagnosticar esas inconsistencias.

## Validación futura

- Delimitar primero el rango de miembro dentro de la zona de datos, con límite exclusivo en
  `S − 0x20` para el layout observado. Exigir la cabecera completa si hay indicador y
  documentar el error si firma o tamaños discrepan. Acotar la lectura al intervalo almacenado.
  Comprobar el tamaño mínimo antes de restar 16 y cualquier suma o conversión antes de reservar
  o leer.
- Imponer límites de salida, memoria y tiempo independientes de los tamaños declarados. La
  razón de expansión observada sirve como dato de investigación. El presupuesto de memoria de
  consola requiere mediciones de necesidades reales y decisión de arquitectura.
- Para verificación futura con material sintético, variar literales, referencias envolventes
  y solapadas, estado inicial, truncamientos, errores de longitud y salidas al límite.
  Después contrastar un conjunto autorizado con hashes, tamaños y lectura independiente.
  Mantener el error estructural separado del error de descompresión y del límite defensivo.
- Las pruebas actuales cubrieron tamaños o firmas truncadas, incoherencia cabecera–descriptor
  y tamaño de salida excesivo. El flujo comprimido se mantuvo opaco durante el hito.

Las referencias para la variante de FSYS y sus licencias están fijadas en el
[documento de estructura](06_fsys_container.md#fuentes). La referencia bibliográfica general se
consultó el 7 de diciembre de 2026, con derechos de publicación ACM. No se empleó código externo.
