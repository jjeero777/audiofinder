#include "SearchSources.h"

using namespace juce;

static var getJson(const URL& url, StringPairArray headers = {})
{
    String hdr;
    for (auto& k : headers.getAllKeys())
        hdr << k << ": " << headers[k] << "\r\n";

    auto opts = URL::InputStreamOptions(URL::ParameterHandling::inAddress)
                    .withExtraHeaders(hdr)
                    .withConnectionTimeoutMs(10000);
    if (auto s = url.createInputStream(opts))
        return JSON::parse(s->readEntireStreamAsString());
    return {};
}

Array<SearchResult> SearchSources::searchLocal(const File& root, const String& query)
{
    Array<SearchResult> out;
    if (!root.isDirectory() || query.isEmpty())
        return out;

    for (auto& f : root.findChildFiles(File::findFiles, true, "*.wav;*.mp3;*.flac;*.aif;*.aiff;*.ogg"))
    {
        if (f.getFileNameWithoutExtension().containsIgnoreCase(query))
        {
            SearchResult r;
            r.title = f.getFileNameWithoutExtension();
            r.source = "Local";
            r.localFile = f;
            out.add(r);
            if (out.size() >= 100) break;
        }
    }
    return out;
}

Array<SearchResult> SearchSources::searchFreesound(const String& apiKey, const String& query)
{
    Array<SearchResult> out;
    if (apiKey.isEmpty()) return out;

    // Docs: https://freesound.org/docs/api/
    auto url = URL("https://freesound.org/apiv2/search/text/")
                   .withParameter("query", query)
                   .withParameter("fields", "id,name,license,previews")
                   .withParameter("page_size", "20")
                   .withParameter("token", apiKey);

    auto json = getJson(url);
    if (auto* results = json["results"].getArray())
        for (auto& item : *results)
        {
            SearchResult r;
            r.title = item["name"].toString();
            r.source = "Freesound";
            r.license = item["license"].toString();
            r.previewUrl = item["previews"]["preview-hq-mp3"].toString();
            // Para simplificar usamos el preview HQ como archivo arrastrable.
            // El original requiere OAuth2 (ver docs de Freesound).
            r.downloadUrl = r.previewUrl;
            out.add(r);
        }
    return out;
}

Array<SearchResult> SearchSources::searchInternetArchive(const String& query)
{
    Array<SearchResult> out;
    // Solo material de dominio público / licencias abiertas
    auto q = "(" + query + ") AND mediatype:(audio OR movies) AND (licenseurl:*creativecommons* OR collection:opensource_audio)";
    auto url = URL("https://archive.org/advancedsearch.php")
                   .withParameter("q", q)
                   .withParameter("fl[]", "identifier,title,licenseurl")
                   .withParameter("rows", "20")
                   .withParameter("output", "json");

    auto json = getJson(url);
    if (auto* docs = json["response"]["docs"].getArray())
        for (auto& d : *docs)
        {
            SearchResult r;
            auto id = d["identifier"].toString();
            r.title = d["title"].toString();
            r.source = "Internet Archive";
            r.license = d["licenseurl"].toString();
            // Página del item; la descarga del archivo concreto se resuelve en downloadToTemp
            r.downloadUrl = "https://archive.org/metadata/" + id;
            out.add(r);
        }
    return out;
}

File SearchSources::downloadToTemp(const SearchResult& r, const String&)
{
    if (r.localFile.existsAsFile())
        return r.localFile;

    auto dir = File::getSpecialLocation(File::tempDirectory).getChildFile("AudioFinder");
    dir.createDirectory();

    String url = r.downloadUrl;

    // Internet Archive: buscamos el primer archivo de audio en la metadata
    if (url.startsWith("https://archive.org/metadata/"))
    {
        auto meta = getJson(URL(url));
        auto id = url.fromLastOccurrenceOf("/", false, false);
        if (auto* files = meta["files"].getArray())
            for (auto& f : *files)
            {
                auto name = f["name"].toString();
                if (name.endsWithIgnoreCase(".mp3") || name.endsWithIgnoreCase(".wav")
                    || name.endsWithIgnoreCase(".flac") || name.endsWithIgnoreCase(".ogg"))
                {
                    url = "https://archive.org/download/" + id + "/" + URL::addEscapeChars(name, false);
                    break;
                }
            }
    }

    auto ext = url.fromLastOccurrenceOf(".", true, false);
    if (ext.length() > 5 || ext.isEmpty()) ext = ".mp3";
    auto dest = dir.getChildFile(File::createLegalFileName(r.title).substring(0, 80) + ext);

    if (auto in = URL(url).createInputStream(URL::InputStreamOptions(URL::ParameterHandling::inAddress)
                                                 .withConnectionTimeoutMs(15000)))
    {
        FileOutputStream out(dest);
        if (out.openedOk())
        {
            out.setPosition(0);
            out.truncate();
            out.writeFromInputStream(*in, -1);
            return dest;
        }
    }
    return {};
}
