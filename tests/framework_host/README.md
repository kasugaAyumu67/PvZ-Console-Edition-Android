# Prueba del framework en el host (sin Android)

Comprueba la ruta gráfica por software del framework: decodificar una imagen (PNG o JPG, con stb_image), dibujarla
en un `MemoryImage` con `Graphics` y volcar el resultado (PPM).

Compilar desde la raíz del repo (necesita las cabeceras de SDL3 y libz/libpng):

    SRCS=$(ls src/SexyAppFramework/graphics/*.cpp | grep -v "GL\|NativeDisplay"; \
           ls src/SexyAppFramework/misc/*.cpp src/SexyAppFramework/imagelib/*.cpp src/SexyAppFramework/FileSystem.cpp \
              src/SexyAppFramework/Common.cpp | grep -v PropertiesParser; ls src/SexyAppFramework/paklib/*.cpp)
    g++ -std=c++20 -DPVZ_NULL_AUDIO -Isrc/SexyAppFramework -Isrc/SexyAppFramework/graphics \
        -Isrc/SexyAppFramework/misc -Isrc/SexyAppFramework/imagelib -Isrc/SexyAppFramework/paklib \
        -Isrc/SexyAppFramework/sound -Isrc/SexyAppFramework/.. -I/ruta/a/SDL3/include \
        -o framework_test tests/framework_host/main.cpp tests/framework_host/stubs.cpp $SRCS -lz -lpng
    ./framework_test imagen.png salida.ppm

`stubs.cpp` solo sustituye lo que la prueba no ejecuta (SDL, `SexyAppBase`, `GLInterface`).
