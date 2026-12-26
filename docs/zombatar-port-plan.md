# Plan para portar el Zombatar (PvZ-Portable → PvZ Console Edition, Android)

Estado (2026-12-26): **la lógica y el dibujo de las pantallas están probados en host; la integración en el juego
todavía no está hecha.** El Zombatar no está en `CMakeLists.txt` ni en `native-android/`, así que el APK aún no lo
incluye.

Decisión del usuario: el Zombatar se abre **dentro del juego**, como pantalla nativa del propio menú (no como una
Activity aparte de Android con un `Bitmap`, que era el enfoque de las primeras fases).

## Hecho y probado en host
Todo se compila sin SDK de ReXGlue y sin framework de PopCap. Los datos de arte salen del `main.pak` de GOTY con
`tests/zombatar_compose/extract_pieces.py`.

| Parte | Código | Prueba |
|---|---|---|
| Núcleo de datos (registro de 18 slots, paleta, remapeo de accesorios) | `src/zombatar/zombatar_core.*` | `tests/zombatar/test_core.cpp` |
| Almacén de zombatars en fichero (máx. 100, guardado atómico) | `src/zombatar/zombatar_store.*` | `tests/zombatar/test_store.cpp` |
| Estado del editor (piezas y colores por página) | `src/zombatar_render/zombatar_draft.*` | `tests/zombatar_draft/test_draft.cpp` |
| Geometría y paso de toque a acción | `src/zombatar_render/zombatar_layout.*` | `tests/zombatar_draft/test_layout.cpp` |
| Controlador de la pantalla de creación | `src/zombatar_render/zombatar_screen.*` | `tests/zombatar_draft/test_screen.cpp` |
| Pantallas Lista, Creación y Confirmación (botones, guardar, borrar, límite) | `src/zombatar_render/zombatar_flow.*` | `tests/zombatar_draft/test_flow.cpp` |
| Términos de uso (casilla obligatoria) | `src/zombatar_render/zombatar_terms.*` | `tests/zombatar_draft/test_terms.cpp` |
| Dibujo de la pantalla de creación (render completo) | `src/zombatar_render/zombatar_screen_draw.*`, `zombatar_compose.*` | `tests/zombatar_compose/run_screen.cpp` |

Corregido en esta fase: `extract_pieces.py` no escribía `widget_bg.png`, `clothes1.png`, `hair1.png` ni
`hair1_mask.png`, porque una entrada del diccionario se sobrescribía. Ahora cada entrada del pak puede tener varios
destinos (`EXTRA_TARGETS`), y el informe de faltantes es correcto.

## Pendiente
1. **Lista y confirmación con dibujo:** la lista (`DrawList` de la referencia) y el paso de confirmación necesitan
   textos y fuentes del juego (`FONT_BRIANNETOD12`, `FONT_DWARVENTODCRAFT12`), así que no se pueden probar en host.
2. **Entrada en el menú del juego:** elegir el punto de entrada dentro de los menús del juego de Xbox.
3. **Widgets nativos del juego:** la pantalla debe usar el sistema de widgets del juego (botones y paneles guest),
   con ratón y mando. Esto requiere las direcciones del `default.xex` (no está en los uploads) y el SDK de ReXGlue
   (solo se descarga en CI). Sin eso no se puede compilar ni probar esta parte.
4. **Cargar el arte desde el pak del juego** en el ejecutable de Android (hoy solo lo lee el extractor de host).
5. **CMake y CI:** añadir `src/zombatar*` a la compilación de Android y ejecutar `android.yml`.
6. **Términos y primera vez:** conectar `zombatar_terms` al flujo de entrada.

## Licencias
El dibujo del Zombatar usa `src/zombatar_raster/` (GPL-3.0) y stb_image (dominio público). El código derivado de
PvZ-Portable (LGPL-3.0-or-later) está en `NOTICE.md`. El framework de PopCap se quitó del repositorio.

Punto abierto: la PopCap Games Framework License 1.1 tiene una cláusula de reconocimiento en la documentación. La FSF
considera que las licencias tipo BSD con cláusula de publicidad no son compatibles con GPL-3. Antes de distribuir la
app con código de ese framework, alguien con criterio jurídico debe revisarlo, o PopCap debe aclarar su licencia.

## Decisiones técnicas vigentes
- **Gráficos:** renderizado por software (`zraster`). No se usa OpenGL ni Vulkan del framework.
- **JPG:** `stb_image`.
- **Sonido:** `NullSoundManager` (`PVZ_NULL_AUDIO`) hasta conectar el audio del port.
- **Estados:** `zombatar_flow` sigue a `ZombatarWidget` sin su animación: el cambio de estado es inmediato.
