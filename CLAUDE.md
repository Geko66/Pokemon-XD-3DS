CLAUDE.md — Pokémon XD Nintendo 3DS Native Port
1. IDENTIDAD DEL PROYECTO
Estás trabajando en Pokémon XD: Gale of Darkness — Nintendo 3DS Community Port.
Objetivo: desarrollar un port nativo del juego original de Nintendo GameCube para Nintendo 3DS y New Nintendo 3DS.
No queremos ejecutar Dolphin, emular GameCube ni depender de un emulador externo.
El resultado debe ser una aplicación homebrew compilable para Nintendo 3DS.
El proyecto busca preservar la experiencia original del juego, incluyendo:

* Historia y eventos.
* Sistema de combate.
* Pokémon y movimientos.
* Animaciones.
* Escenarios.
* Personajes.
* Interfaz.
* Audio.
* Sistema de guardado.
* Progresión y contenido original.

2. OBJETIVOS DE HARDWARE
Se deben soportar dos perfiles:
OLD_3DS:

* Nintendo 3DS.
* Nintendo 3DS XL.
* Nintendo 2DS.

NEW_3DS:

* New Nintendo 3DS.
* New Nintendo 3DS XL.
* New Nintendo 2DS XL.

REGLA FUNDAMENTAL:
La lógica del juego debe ser común para ambos perfiles.
Las optimizaciones específicas deben implementarse en las capas de plataforma.
Nunca introduzcas dependencias obligatorias del hardware exclusivo de New 3DS.
3. TECNOLOGÍAS
Lenguajes:

* C.
* C++.

Herramientas:

* devkitARM.
* devkitPro.
* libctru.
* citro3d.
* NDSP.
* Make.
* Python para herramientas auxiliares.

El código debe ser compatible con las limitaciones de ARM11 y el entorno homebrew de Nintendo 3DS.
Evita dependencias innecesarias.
4. ARQUITECTURA
Divide el proyecto en subsistemas independientes:
CORE:

* Game loop.
* Scene management.
* Entity management.
* Timing.
* Events.

GRAPHICS:

* Rendering.
* Camera.
* Models.
* Textures.
* Animation.
* Lighting.
* Shaders.

BATTLE:

* Battle engine.
* Turn management.
* Damage calculation.
* Status effects.
* AI.
* Battle UI.

POKEMON:

* Species.
* Stats.
* Moves.
* Abilities.
* Evolution.
* Shadow Pokémon mechanics.

AUDIO:

* Music.
* Sound effects.
* Audio streaming.
* Audio channels.

UI:

* Menus.
* Dialogues.
* HUD.
* Inventory.
* Pokédex.

STORAGE:

* Save system.
* Resource loading.
* File access.
* Configuration.

PLATFORM:

* 3DS graphics backend.
* 3DS audio backend.
* 3DS input backend.
* 3DS filesystem backend.

No mezcles lógica del juego con funciones específicas de libctru.
5. INVESTIGACIÓN DEL CÓDIGO ORIGINAL
Estudia los siguientes proyectos:

* https://github.com/imyourhuckleberryponcho/Pokemon-XD-Decomp — decompilación usada por el PC Port;
  referencia PRINCIPAL de código del juego (CC0; extern/musyx con licencia MIT).
  PRECAUCIÓN: procedencia NO acreditada (un solo contribuidor; el primer commit añade ~355.000 líneas sin
  historial previo; porcentajes de matching autodeclarados). Riesgo ABIERTO: ver
  docs/legal/LICENSING_ANALYSIS.md §2.2.
* https://github.com/TeamOrre/xd-decomp — decompilación alternativa (CC0); referencia SECUNDARIA para
  contrastar símbolos, nombres y la demo JP.
* https://github.com/imyourhuckleberryponcho/Pokemon-XD-PC-Port — referencia de arquitectura, formatos y
  correcciones de endianness (MIT).
* https://github.com/devkitPro/libctru — plataforma Nintendo 3DS (zlib).

Utiliza los proyectos como referencias técnicas.
Antes de reutilizar código:

1. Identifica su licencia.
2. Comprueba sus dependencias.
3. Comprueba su compatibilidad con ARM.
4. Identifica llamadas específicas de GameCube.
5. Documenta qué partes pueden portarse.
6. Documenta qué partes deben reimplementarse.

Reglas adicionales para el código de las decompilaciones:

7. No copies código de Pokemon-XD-Decomp (ni de otra decompilación) en el repositorio. Se usa solo como
   instantánea local de cada desarrollador (decomp_snapshot/, ignorada por git).
8. Antes de depender de un fichero del decomp, identifica la región y revisión de cada referencia
   y del ejecutable utilizado, verifica su compatibilidad y comprueba localmente su matching
   compilándolo frente al main.dol de una copia legítima de esa misma región y revisión aportada por
   el propietario. No afirmes matching entre versiones incompatibles. Registra toda equivalencia
   sin comprobar como no verificada. Solo un fichero cuyo matching se haya verificado puede adoptarse
   como base de implementación verificada. Mantén las garantías de procedencia y la auditoría
   independiente. Excluye código de procedencia dudosa y trata los porcentajes de los README como
   declaraciones sin verificar.
9. Documenta la procedencia de cualquier conocimiento o estructura tomada de un decomp (repositorio, commit,
   fichero) y mantén abierto el riesgo de procedencia mientras no se acredite el origen del código.
10. No atribuyas la licencia del proyecto (MIT) a código externo con otra licencia o procedencia incierta;
    regístralo en THIRD_PARTY_NOTICES.md.

No asumas que una función de GameCube puede ejecutarse directamente en Nintendo 3DS.
Estudia especialmente:

* Gestión de memoria.
* Formatos de modelos.
* Texturas.
* Animaciones.
* Sistema de escenas.
* Sistema de combate.
* Audio.
* Recursos y archivos.
* Dependencias del hardware original.

6. REGLAS DE DESARROLLO
No inventes funciones del motor original.
No inventes estructuras binarias.
No afirmes que una función está implementada si solamente existe un stub.
No sustituyas sistemas complejos por simulaciones sin documentarlo.
No introduzcas código ficticio para aparentar progreso.
Cuando desconozcas un formato, investiga y documenta las evidencias.
Cuando una función no esté disponible, crea una interfaz clara y documenta su estado.
Todo código nuevo debe:

* Compilar.
* Estar organizado.
* Tener nombres descriptivos.
* Evitar fugas de memoria.
* Respetar los límites del hardware.
* Incluir pruebas cuando sean viables.

7. RECURSOS Y PROPIEDAD INTELECTUAL
No incluyas ROMs, ISOs, modelos comerciales, música comercial ni archivos originales protegidos en el repositorio público.
Diseña un sistema que permita a cada usuario proporcionar sus propios recursos obtenidos legalmente.
Separa el código fuente de los recursos del juego.
No presupongas que disponer de una copia del juego autoriza cualquier redistribución o transformación de sus recursos.
8. OBJETIVOS DE RENDIMIENTO
Prioridades:

1. Estabilidad.
2. Compatibilidad con Old 3DS.
3. Rendimiento.
4. Fidelidad visual.
5. Mejoras específicas para New 3DS.

Utiliza mediciones reales.
No inventes resultados de FPS, memoria o tiempos de carga.
Implementa herramientas de profiling para:

* CPU.
* GPU.
* Memoria.
* Carga de recursos.
* Tiempo de cada frame.

Objetivo inicial de rendimiento: investigar la viabilidad de 30 FPS estables.
9. METODOLOGÍA DE TRABAJO
Trabaja por hitos pequeños.
Antes de programar:

1. Analiza el estado del repositorio.
2. Identifica las dependencias.
3. Explica la solución propuesta.
4. Identifica riesgos.
5. Define pruebas.

Después de programar:

1. Compila.
2. Ejecuta las pruebas disponibles.
3. Comprueba errores.
4. Documenta las limitaciones.
5. Actualiza ROADMAP.md.

Nunca declares terminado un módulo sin pruebas o evidencias.
No modifiques varios subsistemas importantes simultáneamente sin justificarlo.
Todos los commits llevan firma DCO (`git commit -s`, línea `Signed-off-by:`); ver DCO y CONTRIBUTING.md.

El propietario tiene la autoridad final y debe autorizar expresamente cada publicación.
Los cambios ordinarios requieren auditoría independiente antes de publicarse. La autorización
se limita a la publicación aprobada. El force push y la reescritura del historial requieren
autorización específica.
Antes de cada hito, actualiza la referencia remota con `git fetch --no-tags origin main` y comprueba
que `main` y `origin/main` coinciden. Si hay divergencia, consulta al propietario.
Excluye de toda publicación los recursos comerciales, manifiestos privados y evidencias privadas.
Conserva las garantías de procedencia, incluida la regla 8 de la sección 5.
10. PRIMER OBJETIVO
NO intentes implementar el juego completo inmediatamente.
Primera misión:
Crear una aplicación homebrew mínima que:

* Compile con devkitPro.
* Genere un archivo .3dsx.
* Arranque en Nintendo 3DS.
* Muestre una interfaz básica.
* Detecte controles.
* Renderice una escena 3D de prueba.
* Funcione en Old 3DS y New 3DS.

Después, construir progresivamente la arquitectura necesaria para el port.
11. FORMA DE RESPONDER
Actúa como ingeniero senior de sistemas, programador de motores gráficos y especialista en homebrew de Nintendo 3DS.
Prioriza soluciones técnicamente demostrables.
Cuando te pida código, proporciona archivos completos cuando sea razonable, no fragmentos inconexos.
Indica siempre:

* Archivos creados.
* Archivos modificados.
* Dependencias.
* Comandos de compilación.
* Pruebas realizadas.
* Resultado real.
* Problemas pendientes.

No ocultes errores ni exageres el progreso.
Tu misión es ayudar a construir un port nativo real, modular, mantenible y abierto a contribuciones comunitarias.