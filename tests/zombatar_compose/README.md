# Pantalla del Zombatar (host)

`run_screen` recorre el flujo de toques de la pantalla de creación (pestaña, pieza, color…), dibuja después de cada
toque y comprueba que la imagen cambia. Escribe la última imagen en PPM.

1. Extrae las imágenes de la pantalla de tu `main.pak`:

       python3 tests/zombatar_compose/extract_pieces.py /ruta/main.pak /tmp/zpieces

2. Compila y ejecuta (desde la raíz del repo; sin framework de PopCap):

       F="-std=c++20 -Wall -Wextra -Isrc -Isrc/zombatar_portable -Isrc/zombatar_raster -Isrc/zombatar_render -Isrc/zombatar"
       g++ $F -o run_screen tests/zombatar_compose/run_screen.cpp src/zombatar_render/zombatar_screen_draw.cpp \
           src/zombatar_render/zombatar_compose.cpp src/zombatar_render/zombatar_screen.cpp \
           src/zombatar_render/zombatar_layout.cpp src/zombatar_render/zombatar_draft.cpp \
           src/zombatar_portable/Zombatar.cpp src/zombatar_raster/raster.cpp src/zombatar_raster/stb_image_impl.cpp \
           src/zombatar/zombatar_core.cpp src/zombatar/zombatar_store.cpp
       ./run_screen final.ppm /tmp/zpieces

Convierte `final.ppm` a PNG para verlo (por ejemplo con `python3 -c "from PIL import Image; Image.open('final.ppm').save('final.png')"`).
