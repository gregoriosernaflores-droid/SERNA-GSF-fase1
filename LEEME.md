# SERNA - GSF (fase 1)

## Compilar en tu PC
Necesitas Visual Studio 2022 (carga "Desarrollo para el escritorio con C++"), CMake 3.22+ y Git.
En una terminal, dentro de la carpeta del proyecto (la primera vez descarga JUCE):

    cmake -S . -B build -G "Visual Studio 17 2022" -A x64
    cmake --build build --config Release

Resultado: build\GSF_artefacts\Release\VST3\GSF.vst3

## Compilar en GitHub (sin Visual Studio)
Sube todo a un repositorio (incluida la carpeta .github). En la pestaña Actions abre
"Compilar GSF" y, al terminar en verde, descarga GSF-VST3. Si sale en rojo, envía el error.

## Instalar en FL Studio
1. Copia la carpeta GSF.vst3 completa a C:\Program Files\Common Files\VST3\
2. FL Studio > Options > Manage plugins > Find installed plugins
3. Ponlo como efecto en un canal del Mixer (no en el Channel Rack).

Guitarra virtual: envía RealStrat a ese canal del Mixer.
Guitarra real: elige tu driver ASIO y selecciona la entrada de la interfaz en el canal.

Presets propios: botón Save (Documentos\SERNA\GSF Presets, extensión .gsf).

## Licencia
JUCE tiene licencia propia (AGPLv3 o comercial). Revísala antes de vender el plugin.

## Pendiente para la fase 2
Oversampling en overdrive/amp, gráficos fotorrealistas, ajuste fino de presets escuchando tu guitarra.
