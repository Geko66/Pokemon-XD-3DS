## Qué cambia

<!-- Descripción breve y subsistema afectado (CORE, GRAPHICS, BATTLE, POKEMON, AUDIO, UI, STORAGE, PLATFORM). -->

## Cómo se ha probado

- [ ] `bash tools/check_core_isolation.sh`
- [ ] `make test`
- [ ] `make` (sin warnings)
- [ ] Probado en hardware: <!-- modelo (Old/New 3DS), firmware, lanzador; o escribe "NO probado en hardware" -->

## Lista de comprobación

- [ ] Todos los commits llevan `Signed-off-by:` (`git commit -s`, ver [DCO](../DCO) y CONTRIBUTING.md §8).
- [ ] Los ficheros nuevos propios llevan la cabecera `SPDX-License-Identifier: MIT`; el código ajeno, si lo hay, está en THIRD_PARTY_NOTICES.md y **no** lleva la cabecera MIT.
- [ ] No incluye imágenes de disco, ficheros extraídos o convertidos del juego, `main.dol`/`.rel` ni partidas guardadas ([docs/ASSETS_POLICY.md](../docs/ASSETS_POLICY.md)).
- [ ] No copia código externo (decomp, PC Port u otros) o, si lo hace, está aprobado y con su aviso de licencia.
- [ ] Los stubs y las limitaciones están documentados; no se afirman resultados de hardware sin medirlos.
- [ ] ROADMAP.md actualizado si cambia el estado de un hito.
