# Pruebas del editor del Zombatar (host)

Cada prueba compila sola desde la raíz del repo. No usa el framework de PopCap: todo el dibujo es `src/zombatar_raster/`.

    F="-std=c++20 -Wall -Wextra -Isrc/zombatar_portable -Isrc/zombatar_render -Isrc/zombatar -Isrc -Isrc/zombatar_raster"

    # estado del editor: reglas de piezas, colores y registro
    g++ $F -o t_draft tests/zombatar_draft/test_draft.cpp src/zombatar_render/zombatar_draft.cpp src/zombatar_portable/Zombatar.cpp src/zombatar_raster/raster.cpp src/zombatar_raster/stb_image_impl.cpp && ./t_draft

    # geometría y paso de toque a acción
    g++ $F -o t_layout tests/zombatar_draft/test_layout.cpp src/zombatar_render/zombatar_layout.cpp src/zombatar_render/zombatar_draft.cpp src/zombatar_portable/Zombatar.cpp src/zombatar_raster/raster.cpp src/zombatar_raster/stb_image_impl.cpp && ./t_layout

    # flujo de la pantalla: toques, guardado en un archivo y lectura de vuelta
    g++ $F -o t_screen tests/zombatar_draft/test_screen.cpp src/zombatar_render/zombatar_screen.cpp src/zombatar_render/zombatar_layout.cpp src/zombatar_render/zombatar_draft.cpp src/zombatar/zombatar_core.cpp src/zombatar/zombatar_store.cpp src/zombatar_portable/Zombatar.cpp src/zombatar_raster/raster.cpp src/zombatar_raster/stb_image_impl.cpp && ./t_screen

    # pantallas Lista, Creación y Confirmación: botones, guardado, borrado y límite de 100
    g++ $F -o t_flow tests/zombatar_draft/test_flow.cpp src/zombatar_render/zombatar_flow.cpp src/zombatar_render/zombatar_screen.cpp src/zombatar_render/zombatar_layout.cpp src/zombatar_render/zombatar_draft.cpp src/zombatar/zombatar_core.cpp src/zombatar/zombatar_store.cpp src/zombatar_portable/Zombatar.cpp src/zombatar_raster/raster.cpp src/zombatar_raster/stb_image_impl.cpp && ./t_flow

    # condiciones de uso: aceptar exige la casilla, y se guarda
    g++ -std=c++20 -Wall -Wextra -Isrc/zombatar_render -o t_terms tests/zombatar_draft/test_terms.cpp src/zombatar_render/zombatar_terms.cpp && ./t_terms
