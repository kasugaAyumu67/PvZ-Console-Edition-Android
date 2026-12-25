# Plan para portar el Zombatar (PvZ-Portable → port de Xbox)

Estado: **sin compilar**. Los archivos de `src/zombatar_portable/` son copias sin cambios de PvZ-Portable.

## Estado de la fase 1
- `src/SexyAppFramework/` copiado completo (145 archivos) desde PvZ-Portable, sin modificar.
- Fuera de la compilación: necesita SDL3, SDL3_mixer, OpenGL y sus propios módulos de paquetes.

## Decisiones de la fase 2
- **Gráficos:** renderizado por software (`SWTri` y `MemoryImage`). La pantalla del Zombatar se muestra en Android
  con un `Bitmap`. No se usa OpenGL ni Vulkan del juego.
- **JPG:** `stb_image` en lugar de libjpeg.
- **Sonido:** `NullSoundManager` por ahora (`PVZ_NULL_AUDIO`). Más adelante se puede conectar al audio del port.

## Estado de compilación del framework (host, con `-DPVZ_NULL_AUDIO`)
- 49 de 56 `.cpp` compilan en sintaxis.
- Los 7 que fallan no entran en el build de Android: `platform/emscripten`, `platform/switch` y las clases de
  SDL_mixer y libopenmpt (`sound/SDLSoundInstance`, `SDLSoundManager`, `SDLMusicInterface`, `OpenMptMusic`).

## Punto legal pendiente
La PopCap Games Framework License 1.1 tiene una cláusula de reconocimiento en la documentación. La FSF considera
que las licencias tipo BSD con cláusula de publicidad no son compatibles con GPL-3. Antes de distribuir la app con
este framework, conviene que alguien con criterio jurídico lo revise (o que PopCap aclare su licencia).

## Dependencias que hay que resolver
Según el análisis de `ZombatarWidget.cpp`, `ZombatarTOS.cpp` y `Zombatar.cpp` (≈2260 líneas):

- **Framework de widgets:** `Widget`, `WidgetManager`, `ButtonListener`, `Slider`, `Checkbox`, `Dialog`
  (`src/SexyAppFramework/` de PvZ-Portable). Es la parte grande: hay que traerla o reemplazarla.
- **Gráficos:** `Graphics`, `Image`, `Font`, `Color`, `Rect`.
- **Recursos:** `IMAGE_ZOMBATAR_*`, `FONT_BRIANNETOD12`, `FONT_PICO129`, `FONT_HOUSEOFTERROR28`, `SOUND_BUTTONCLICK`.
  En PvZ-Portable son ficheros de `Resources`. Aquí vendrían del `main.pak` de GOTY del usuario.
- **Estado del juego:** `PlayerInfo`, `LawnApp`, `GameSelector` (donde se abre el Zombatar).
- **Textos:** `PvzpStringFile`.

## Fases propuestas
1. Resolver el framework: decidir si se trae `SexyAppFramework` completo o una capa mínima.
2. Hacer que `ZombatarWidget` compile fuera del juego, con un host de pruebas.
3. Conectar los recursos desde el `main.pak` de GOTY (lector ya hecho en `goty_pak_reader`).
4. Conectar la entrada en el menú de Extras del juego de Xbox (lo más difícil; el binario de Xbox no tiene Zombatar).
