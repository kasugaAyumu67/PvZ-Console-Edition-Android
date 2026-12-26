# Pruebas del editor del Zombatar (host)

Cada prueba compila sola desde la raíz del repo (no necesita SDL ni el framework completo, salvo lo que
incluye `Zombatar.h`, que usa `Common.h` y `Color.h` del framework).

    F="-std=c++20 -Wall -Wextra -DPVZ_NULL_AUDIO -Isrc/zombatar_portable -Isrc/zombatar_render -Isrc/zombatar -Isrc/SexyAppFramework -Isrc/SexyAppFramework/graphics -Isrc/SexyAppFramework/misc -Isrc/SexyAppFramework/.."

    # estado del editor: reglas de piezas, colores y registro
    g++ $F -o t_draft tests/zombatar_draft/test_draft.cpp src/zombatar_render/zombatar_draft.cpp src/zombatar_portable/Zombatar.cpp && ./t_draft

    # geometría y paso de toque a acción
    g++ $F -o t_layout tests/zombatar_draft/test_layout.cpp src/zombatar_render/zombatar_layout.cpp src/zombatar_render/zombatar_draft.cpp src/zombatar_portable/Zombatar.cpp && ./t_layout

    # flujo de la pantalla: toques, guardado en un archivo y lectura de vuelta
    g++ $F -o t_screen tests/zombatar_draft/test_screen.cpp src/zombatar_render/zombatar_screen.cpp src/zombatar_render/zombatar_layout.cpp src/zombatar_render/zombatar_draft.cpp src/zombatar/zombatar_core.cpp src/zombatar/zombatar_store.cpp src/zombatar_portable/Zombatar.cpp && ./t_screen

    # condiciones de uso: aceptar exige la casilla, y se guarda
    g++ -std=c++20 -Wall -Wextra -Isrc/zombatar_render -o t_terms tests/zombatar_draft/test_terms.cpp src/zombatar_render/zombatar_terms.cpp && ./t_terms
