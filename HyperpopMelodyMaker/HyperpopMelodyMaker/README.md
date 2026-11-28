# Hyperpop Melody Maker (VST3)

Generador de melodias hyperpop / hypertrap para FL Studio. Es un VST3 que
emite MIDI sincronizado con el transporte del host y permite arrastrar el
patron como archivo .mid al Piano Roll.

## Compilar
Requiere CMake 3.22+ y un compilador C++17 (Visual Studio 2022 en Windows, Xcode en macOS).

    cmake -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release --target HyperpopMelodyMaker_VST3

El .vst3 queda en `build/HyperpopMelodyMaker_artefacts/Release/VST3/`.
Copialo a `C:\Program Files\Common Files\VST3\` (Windows) y reescanea plugins en FL Studio.

## Sin instalar nada: GitHub Actions
Sube esta carpeta a un repositorio de GitHub. En la pestana *Actions* se compila
solo para Windows y macOS; descarga el .vst3 desde los *Artifacts*.

## Uso en FL Studio
Opcion 1 (arrastrar MIDI, la mas simple): carga el plugin en un canal, pulsa
GENERAR hasta que te guste y arrastra el boton "ARRASTRA EL MIDI" al Piano Roll
de tu synth.

Opcion 2 (en directo): en el wrapper del plugin ve a Settings > Processing y
pon un "MIDI out port" (p. ej. 1). En el synth de destino pon el mismo puerto
en "MIDI input port". Al dar Play suena la melodia en bucle.
