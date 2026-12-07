# Auditoría técnica inicial — Pokémon XD para Nintendo 3DS

Fecha: 2026-12-06. Alcance: análisis de las referencias, viabilidad, arquitectura y prototipo M0.

| Documento | Contenido |
|---|---|
| [01_analisis_decompilacion.md](01_analisis_decompilacion.md) | Estado real de las dos decompilaciones existentes |
| [02_gamecube_vs_pc_port.md](02_gamecube_vs_pc_port.md) | Cómo resuelve el PC Port cada dependencia de GameCube |
| [03_reutilizacion_subsistemas.md](03_reutilizacion_subsistemas.md) | Qué se puede reutilizar, qué adaptar y qué reimplementar |
| [04_incompatibilidades_arm11.md](04_incompatibilidades_arm11.md) | Lista de incompatibilidades con ARM11 y la 3DS |
| [05_arquitectura.md](05_arquitectura.md) | Arquitectura propuesta para Old 3DS y New 3DS, y decisiones abiertas |
| [06_presupuesto_memoria_grafico.md](06_presupuesto_memoria_grafico.md) | Memoria y presupuesto gráfico: qué está documentado y qué falta medir |
| [../../ROADMAP.md](../../ROADMAP.md) | Hoja de ruta por hitos |

## Resumen ejecutivo

1. **La decompilación útil es otra.** TeamOrre/xd-decomp solo tiene unas 3.500 líneas de juego (3 de 235
   objetos de `xd_app` coinciden). imyourhuckleberryponcho/Pokemon-XD-Decomp tiene unas 254.000 líneas de juego,
   con el 83,6 % del código de juego idéntico byte a byte, y es la base del PC Port.
2. **El PC Port valida la estrategia:** recompilar el código original y sustituir el hardware de GameCube. Sus
   backends (Aurora/WebGPU, intérprete del DSP, SDL3) no sirven en 3DS; sus datos, sus correcciones de
   endianness y sus lectores de formatos (MIT) sí.
3. **Ventaja de la 3DS frente al PC:** los punteros son de 32 bits, como en GameCube, así que los 97 sitios con
   punteros en `u32` y la ventana de direcciones bajas que necesita el PC Port dejan de ser un problema.
4. **Riesgos principales:** (a) CPU del Old 3DS: 268 MHz in-order frente a ~486 MHz del Gekko; (b) traducir el
   TEV de GX (16 etapas e indirectas) a las 6 etapas del PICA200; (c) presupuesto de memoria en Old 3DS
   (estimación de 55–70 MiB frente a 64 MiB [D]); (d) audio sin intérprete del DSP. A favor: NDSP reproduce
   DSP-ADPCM de GameCube de forma nativa [V].
5. **30 fps es un objetivo técnico provisional para el campo.** La frecuencia de presentación, la de VSync y
   la de actualización de la lógica del juego original se deben verificar por versión, región y modo de vídeo.
   [Temporización y presupuesto gráfico](06_presupuesto_memoria_grafico.md#1-lo-que-usa-el-juego-original-gamecube)
6. **Prototipo M0:** compila con devkitARM r68 y libctru 2.7.0 y genera `xd3ds.3dsx`. Las pruebas unitarias del
   core pasan en el PC (40 comprobaciones, 0 fallos). **Todavía no se ha ejecutado en consola ni en emulador.**
