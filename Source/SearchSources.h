#pragma once
#include <juce_core/juce_core.h>

struct SearchResult
{
    juce::String title;
    juce::String source;      // "Local", "Freesound", "Internet Archive"
    juce::String previewUrl;  // URL del preview (o vacío si es local)
    juce::String downloadUrl; // URL de descarga directa (o vacío si es local)
    juce::File   localFile;   // solo para resultados locales
    juce::String license;
};

// Todas las búsquedas son bloqueantes: llamalas desde un hilo de fondo.
namespace SearchSources
{
    juce::Array<SearchResult> searchLocal(const juce::File& rootFolder, const juce::String& query);
    juce::Array<SearchResult> searchFreesound(const juce::String& apiKey, const juce::String& query);
    juce::Array<SearchResult> searchInternetArchive(const juce::String& query);

    // Descarga a una carpeta temporal y devuelve el archivo (o File() si falla).
    juce::File downloadToTemp(const SearchResult& r, const juce::String& freesoundToken = {});
}
