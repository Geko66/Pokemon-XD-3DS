# Propuesta 0001 — Actualizar las referencias de CLAUDE.md §5

Estado: **aprobada y aplicada** (cierre de M1, 2026-12-06). El responsable del proyecto la aprobó con las
precauciones de procedencia. Se aplicó en CLAUDE.md §5 con una regla 10 adicional (no atribuir MIT a código
externo) y la firma DCO en §9. **El riesgo de procedencia sigue abierto.**

## 1. Verificación del segundo decomp

| Comprobación | Resultado | Evidencia |
|---|---|---|
| El repositorio existe y es el descrito en la auditoría | Sí: `imyourhuckleberryponcho/Pokemon-XD-Decomp`, descripción "Pokemon XD Decomp", no es un fork | `gh api repos/imyourhuckleberryponcho/Pokemon-XD-Decomp` |
| Licencia | CC0-1.0 (`LICENSE` y API coinciden). Excepción: `extern/musyx` es MIT (2023, Axiomatic Data Laboratories) | Clone local y API |
| Es la base del PC Port | Sí: el README del PC Port enlaza este repositorio y su paso de compilación clona y sincroniza este decomp (`tools/sync_decomp.py`) | README del PC Port |
| Mismo autor que el PC Port | Sí: misma cuenta propietaria | URLs de GitHub |
| Actividad | Creado el 2026-10-15, último push el 2026-12-03, 12 estrellas, 32 commits, 1 contribuidor | API |
| Progreso declarado | 85,9 % del código coincide, 83,6 % del código de juego (README, 2026-12-03). `configure.py`: 614 líneas `MatchingFor` y 125 `NonMatching` | Clone local |
| Progreso verificado de forma independiente | **No.** Para verificarlo hay que compilarlo con el `main.dol` del usuario (la compilación compara el hash con el original). Las cifras son autodeclaradas | — |
| Procedencia | **Riesgo:** el primer commit añade 355.626 líneas en 300 ficheros, sin historial anterior, con mensajes genéricos ("Decompilation progress") y sin créditos a otros proyectos | API de commits |

## 2. Comparación de utilidad

| Criterio | TeamOrre/xd-decomp | Pokemon-XD-Decomp |
|---|---|---|
| Código de juego disponible | ~3.500 líneas (3 de 235 objetos de `xd_app` coinciden) | ~254.000 líneas |
| Utilidad para M3 (compilar el juego para ARM11) | Baja | **Alta**: es lo único que existe en cantidad suficiente |
| Documentación para ports | No | Sí (`docs/port/`: punteros, reloj, guardado, scripts y tablas) |
| Comunidad y revisión | 4 contribuidores, ~81 commits, 50 estrellas, proceso de matching con objdiff | 1 contribuidor, 32 commits |
| Versiones | USA y demo JP | USA |
| Valor complementario | Símbolos y particiones independientes para contrastar nombres; demo JP | — |

**Conclusión:** Pokemon-XD-Decomp debe ser la referencia principal de código, con dos condiciones: verificar el
matching localmente antes de depender de un fichero y tratar su procedencia como riesgo abierto. TeamOrre se
mantiene como referencia secundaria para contrastar.

## 3. Texto propuesto para CLAUDE.md §5

Sustituir la lista de proyectos por:

```markdown
Estudia los siguientes proyectos:

* https://github.com/imyourhuckleberryponcho/Pokemon-XD-Decomp — decompilación usada por el PC Port;
  referencia principal de código del juego (CC0; extern/musyx con licencia MIT).
* https://github.com/TeamOrre/xd-decomp — decompilación alternativa (CC0); referencia secundaria
  para contrastar símbolos y nombres.
* https://github.com/imyourhuckleberryponcho/Pokemon-XD-PC-Port — referencia de arquitectura,
  formatos y correcciones de endianness (MIT).
* https://github.com/devkitPro/libctru — plataforma 3DS (zlib).

Reglas adicionales para el código del decomp:

7. No copies código del decomp en el repositorio: se usa como instantánea local (decomp_snapshot/).
8. Antes de depender de un fichero del decomp, comprueba su estado de matching compilándolo
   localmente con el main.dol del usuario; los porcentajes de los README son autodeclarados.
9. Trata como riesgo abierto la procedencia del decomp (docs/legal/LICENSING_ANALYSIS.md §2.2).
```

(Las reglas 7 a 9 continúan la numeración 1 a 6 que ya existe en CLAUDE.md §5.)
