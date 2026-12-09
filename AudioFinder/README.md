# AudioFinder (VST3 / Standalone)

Buscador de audio con arrastre directo a FL Studio.
Fuentes: biblioteca local, Freesound (API key propia), Internet Archive (dominio público / CC).

## Compilar (Windows, Visual Studio 2022)
    git init
    git submodule add https://github.com/juce-framework/JUCE.git JUCE
    cmake -B build -G "Visual Studio 17 2022"
    cmake --build build --config Release
El .vst3 queda en build/AudioFinder_artefacts/Release/VST3/. Copialo a
C:\Program Files\Common Files\VST3 y escaneá plugins en FL Studio.

## Notas
- La key de Freesound se pide gratis en https://freesound.org/apiv2/apply
- Freesound: el preview HQ (mp3) se descarga sin OAuth2; el original lo requiere.
- Archivos remotos se guardan en la carpeta temporal del sistema (AudioFinder/).
- Si el arrastre externo no responde dentro de FL, probá la versión Standalone
  (se arrastra igual a la Playlist) — algunos hosts limitan el drag desde plugins.
