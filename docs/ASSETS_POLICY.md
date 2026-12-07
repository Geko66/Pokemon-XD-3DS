# Política de recursos del juego

Esta política es obligatoria para cualquier contribución: commits, pull requests, issues, adjuntos y
artefactos de CI.

## 1. Lo que NUNCA debe entrar en el repositorio

- **Imágenes de disco y volcados:** ISO, GCM, RVZ, WIA, WBFS, CISO, GCZ, NFS, TGC, NKit, y también volcados
  de cartuchos o títulos de 3DS (`.3ds`, `.cci`, `.cxi`, `.cia`, tickets, TMD).
- **Ejecutables originales:** `main.dol`, módulos `.rel`.
- **Archivos extraídos del juego, tal cual o convertidos:** archivos FSYS, texturas, modelos, animaciones,
  escenarios, scripts, textos y mensajes, música, efectos de sonido, bancos de MusyX, vídeos THP y fuentes.
- **Recursos derivados:** texturas reconvertidas a formatos de 3DS, modelos exportados, capturas de memoria de
  la consola con datos del juego, y tablas de datos del juego copiadas byte a byte.
- **Partidas guardadas** (`.gci`, `.gcs`, `.sav`, `.raw`): contienen datos del juego y pueden contener datos
  personales.
- **Código de la decompilación copiado en el repositorio.** El decomp se usa como instantánea local que genera
  cada desarrollador (ver `docs/legal/LICENSING_ANALYSIS.md`).
- **Credenciales y datos personales:** tokens, claves, `.env`, rutas con nombres de usuario y correos ajenos.

`.gitignore` bloquea las extensiones más comunes, pero **es una red de seguridad, no un permiso**: revisa
siempre `git status` y `git diff --cached` antes de hacer commit.

## 2. Lo que sí se acepta

- Código fuente propio (C/C++/Python/shaders) escrito para este proyecto.
- Documentación propia, incluidos análisis de formatos con referencias a fuentes públicas (decomp, PC Port)
  que **describan** estructuras sin incluir datos del juego.
- Recursos originales creados para el proyecto (iconos de la app, fuentes libres, recursos de prueba), con su
  licencia indicada.
- Datos de prueba sintéticos generados por el propio proyecto, por ejemplo un FSYS de juguete creado por un test.

## 3. Cómo obtendrá cada usuario los recursos (diseño previsto, hito M2)

1. El usuario aporta su propia copia del juego, obtenida legalmente. Europa (`GXXP01`) es el objetivo
   inicial del port. Estados Unidos (`GXXE01`) es la referencia prioritaria para contrastar la
   decompilación cuando la revisión sea compatible. Japón (`GXXJ01`) es referencia regional adicional.
   Las tres regiones son objetivos de compatibilidad futura del extractor.
2. Una herramienta de `tools/` para PC identificará la región y revisión, y comprobará el hash con
   referencias compatibles cuando estén disponibles. Extraerá o convertirá los recursos **en el equipo
   del usuario**, en una carpeta ignorada por git (`user_assets/` o `extracted/`).
3. El resultado se copia a la tarjeta SD del usuario (`sdmc:/3ds/xd3ds/`). No se distribuye.

El proyecto utilizará un único motor. Las diferencias regionales se resolverán mediante datos,
configuraciones o adaptaciones justificadas. [Estrategia regional](formats/03_regional_disc_comparison.md)

Tener una copia del juego **no autoriza** a redistribuir sus recursos ni versiones transformadas de ellos.

## 4. Si se sube algo prohibido por error

1. No lo "arregles" con otro commit: el fichero seguiría en el historial.
2. Avisa a los mantenedores en el pull request o por un canal privado; no abras un issue público con el fichero.
3. Los mantenedores eliminarán el contenido del historial y, si se ha publicado, de las ramas y los artefactos
   afectados.

## 5. Artefactos de CI

La CI solo publica el resultado de compilar código propio (`xd3ds.3dsx`, `.smdh`, `.elf`, el mapa del enlazador
y los logs). Ningún job de CI debe descargar, extraer ni empaquetar recursos del juego.
