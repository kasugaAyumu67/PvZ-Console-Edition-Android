# Prueba de composición del avatar (host)

Dibuja un Zombatar con piezas reales de GOTY: fondo, ropa, pelo coloreado con su máscara y lentes.

1. Extrae las piezas (necesita tu `main.pak`):

       python3 tests/zombatar_compose/extract_pieces.py /ruta/main.pak /tmp/zpieces

2. Compila (SDL3 headers y libz/libpng, desde la raíz del repo):

       SRCS=$(ls src/SexyAppFramework/graphics/*.cpp | grep -v "GL\|NativeDisplay"; \
              ls src/SexyAppFramework/misc/*.cpp src/SexyAppFramework/imagelib/*.cpp \
                 src/SexyAppFramework/FileSystem.cpp src/SexyAppFramework/Common.cpp | grep -v PropertiesParser; \
              ls src/SexyAppFramework/paklib/*.cpp)
       g++ -std=c++20 -DPVZ_NULL_AUDIO -Isrc/SexyAppFramework -Isrc/SexyAppFramework/graphics \
           -Isrc/SexyAppFramework/misc -Isrc/SexyAppFramework/imagelib -Isrc/SexyAppFramework/paklib \
           -Isrc/SexyAppFramework/sound -Isrc/SexyAppFramework/.. -Isrc/zombatar_portable \
           -Isrc/zombatar_render -I/ruta/a/SDL3/include -o compose \
           tests/zombatar_compose/compose.cpp src/zombatar_portable/Zombatar.cpp \
           src/zombatar_render/zombatar_compose.cpp tests/framework_host/stubs.cpp $SRCS -lz -lpng

3. Ejecuta: `./compose avatar.ppm /tmp/zpieces`. Convierte el PPM a PNG para verlo.

Nota: `compose.cpp` todavía dibuja la composición directamente; la versión del repo debe usar
`zombatar::DrawPart` de `src/zombatar_render/`.
