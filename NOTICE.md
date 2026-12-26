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

## Datos del juego
Este repositorio no contiene recursos de PopCap Games ni de Electronic Arts. El Zombatar necesita el
`main.pak` del juego de PC del propio usuario.

## Módulo de datos del Zombatar
`src/zombatar/` está generado a partir de los encabezados de PvZ-Portable (LGPL-3.0-or-later).

## Framework SexyAppFramework (PvZ-Portable)
`src/SexyAppFramework/` es una copia sin cambios del framework de PvZ-Portable
(`src/SexyAppFramework/`, mismo autor). Sus archivos llevan `LGPL-3.0-or-later AND LicenseRef-PopCap`
(111 archivos) y algunos llevan `(WTFPL OR CC0-1.0) AND Apache-2.0`. Por eso se aplican también las
condiciones de la **PopCap Games Framework License 1.1**, cuyo texto completo está en
`src/SexyAppFramework/LICENSE` (condición 1: incluirlo en el código redistribuido).

Reconocimiento obligatorio (condición 2 de la licencia PopCap), para la documentación del usuario:

> This product includes portions of the PopCap Games Framework, © 2005-2009 PopCap Games, Inc.
> All rights reserved. (http://popcapframework.sourceforge.net/)

Condición 3: no usar los nombres "PopCap" ni "PopCap Games" para promocionar productos derivados.

## Cambios hechos en el framework para este port
- **JPEG:** la decodificación de JPG usa `src/SexyAppFramework/imagelib/stb_image.h` (stb_image v2.34, dominio
  público, https://github.com/nothings/stb). Ya no se usa libjpeg. Escribir JPG devuelve `false`.
- **Sonido:** el framework usa `NullSoundManager` (`sound/NullSoundManager.h`) cuando se compila con
  `PVZ_NULL_AUDIO`. No reproduce nada. SDL3_mixer y libopenmpt no se usan.
- Estos cambios están marcados con `PVZ_NULL_AUDIO` o con comentarios en `ImageLib.cpp`.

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
