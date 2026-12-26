# Avisos de licencia y origen

## Licencia del proyecto
Este proyecto se distribuye bajo la **GNU General Public License v3.0** (ver `LICENSE`).

## Código tomado de PvZ-Portable
Los archivos de `src/zombatar_portable/` vienen de **PvZ-Portable**
(https://github.com/wszqkzqk/PvZ-Portable), copyright (C) 2026 Zhou Qiankang <wszqkzqk@qq.com>.
Su código está bajo **LGPL-3.0-or-later** (ver `LICENSES/LGPL-3.0.txt`; cada archivo lleva su
cabecera SPDX). LGPL-3.0 puede incluirse en un proyecto GPL-3.0.

Estos archivos se copiaron **sin modificar** y todavía no se compilan. Cualquier cambio posterior debe
anotarse aquí, con la fecha y el motivo.

## Decisión de licencia: sin framework de PopCap
El framework de PopCap (PopCap Games Framework License 1.1, con su cláusula de reconocimiento) ya no está en el
repositorio. El Zombatar se dibuja con `src/zombatar_raster/` (código propio, GPL-3.0), y la decodificación de imágenes
usa `third_party/stb/stb_image.h` (dominio público). Así no hay código con cláusulas que choquen con GPL-3.
Los archivos de `src/zombatar_portable/` (`Zombatar.h`, `Zombatar.cpp`) son de PvZ-Portable (LGPL-3.0-or-later),
con las rutas de include y los tipos adaptados a `zraster` (ver abajo).

## Datos del juego
Este repositorio no contiene recursos de PopCap Games ni de Electronic Arts. El Zombatar necesita el
`main.pak` del juego de PC del propio usuario.

## Módulo de datos del Zombatar
`src/zombatar/` está generado a partir de los encabezados de PvZ-Portable (LGPL-3.0-or-later).



## Cambios en el código de PvZ-Portable copiado
- `src/zombatar_portable/Zombatar.h`: las rutas de `#include` del framework pasan de `../../SexyAppFramework/` a
  `../SexyAppFramework/` porque el archivo está ahora en `src/zombatar_portable/`. No hay cambios de lógica.

## Código nuevo derivado de la lógica de PvZ-Portable
- `src/zombatar_render/zombatar_compose.*`: reproduce `DrawPartImage` y `DrawImageColorized` de
  `ZombatarWidget.cpp` (PvZ-Portable, LGPL-3.0-or-later). Es código nuevo, escrito a partir de esas reglas.
- `src/zombatar_render/zombatar_draft.*`: estado del editor (piezas y colores elegidos por página), con las
  reglas de `ZombatarWidget` (`ResetDraft`, `DecodeRecord`, `EncodeRecord`, `HandleGridClick`, `HandleColorClick`,
  `GetPartColorMode`, `SlotForPart`, `SlotForColor`). Código nuevo derivado de esas reglas (PvZ-Portable, LGPL-3.0-or-later).
- `src/zombatar_render/zombatar_layout.*`: geometría de la pantalla de creación (celdas, pestañas, muestrario,
  botones de página) y el paso de un toque a una acción, con las fórmulas de `ZombatarWidget`
  (`GetItemRect`, `GetColorRect`, `GetCategoryRect`, `HandleGridClick`). Código nuevo (PvZ-Portable, LGPL-3.0-or-later).
- `tests/zombatar_compose/draw_screen.cpp`: prueba que dibuja la pantalla de creación con las imágenes de GOTY
  (usa `zombatar_layout` y `zombatar_draft`). Código nuevo.
- `src/zombatar_render/zombatar_screen.*` y `zombatar_terms.*`: controlador de la pantalla y condiciones de uso,
  con las reglas de `ZombatarWidget` y `ZombatarTOS` (PvZ-Portable, LGPL-3.0-or-later). Código nuevo.

## Cambios en Zombatar.h (PvZ-Portable)
- Se quitaron los `#include` del framework de PopCap: `Common.h` y `graphics/Color.h` se sustituyen por
  `zraster` (`src/zombatar_raster/raster.h`). `Sexy::Color` pasa a `zraster::Color`, y `Sexy::FromLE32/ToLE32` a
  `zraster::FromLE32/ToLE32`. No hay cambios de lógica.
- Se quitaron `ZombatarWidget.*` y `ZombatarTOS.*`: dependían del framework. Su comportamiento se reproduce en
  `src/zombatar_render/` (ver `docs/zombatar-port-plan.md`).

## Código nuevo derivado de la lógica de PvZ-Portable
- `src/zombatar_render/` (`zombatar_compose`, `zombatar_draft`, `zombatar_flow`, `zombatar_layout`, `zombatar_screen`,
  `zombatar_screen_draw`, `zombatar_terms`): reglas de `ZombatarWidget` y `ZombatarTOS` (LGPL-3.0-or-later).
  `zombatar_flow` son los estados Lista, Creación y Confirmación de `ZombatarWidget`, sin su animación.
- `src/zombatar_raster/`: capa de dibujo propia (GPL-3.0).
