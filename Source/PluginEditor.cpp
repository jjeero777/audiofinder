#include "PluginEditor.h"

using namespace juce;

AudioFinderEditor::AudioFinderEditor(AudioFinderProcessor& p)
    : AudioProcessorEditor(&p), proc(p)
{
    setSize(640, 480);
    formats.registerBasicFormats();

    pool = std::make_unique<ThreadPool>(2);

    searchBox.setTextToShowWhenEmpty("Escribí un título o palabra clave...", Colours::grey);
    searchBox.addListener(this);
    addAndMakeVisible(searchBox);

    freesoundKey.setTextToShowWhenEmpty("API key de Freesound (opcional)", Colours::grey);
    addAndMakeVisible(freesoundKey);

    searchButton.onClick = [this] { runSearch(); };
    folderButton.onClick = [this] { chooseLibraryFolder(); };
    addAndMakeVisible(searchButton);
    addAndMakeVisible(folderButton);

    addAndMakeVisible(status);
    status.setText("Doble clic = preescucha. Arrastrá un resultado a la Playlist de FL.", dontSendNotification);

    list.setRowHeight(28);
    addAndMakeVisible(list);

    deviceManager.initialiseWithDefaultDevices(0, 2);
    deviceManager.addAudioCallback(&player);
    player.setSource(&transport);
}

AudioFinderEditor::~AudioFinderEditor()
{
    pool->removeAllJobs(true, 2000);
    transport.setSource(nullptr);
    player.setSource(nullptr);
    deviceManager.removeAudioCallback(&player);
}

void AudioFinderEditor::paint(Graphics& g) { g.fillAll(Colour(0xff1e1e24)); }

void AudioFinderEditor::resized()
{
    auto r = getLocalBounds().reduced(10);
    auto top = r.removeFromTop(28);
    searchButton.setBounds(top.removeFromRight(80));
    top.removeFromRight(6);
    searchBox.setBounds(top);
    r.removeFromTop(6);

    auto second = r.removeFromTop(28);
    folderButton.setBounds(second.removeFromRight(130));
    second.removeFromRight(6);
    freesoundKey.setBounds(second);
    r.removeFromTop(6);

    status.setBounds(r.removeFromBottom(24));
    list.setBounds(r);
}

void AudioFinderEditor::chooseLibraryFolder()
{
    auto chooser = std::make_shared<FileChooser>("Elegí tu carpeta de audio", libraryFolder);
    chooser->launchAsync(FileBrowserComponent::openMode | FileBrowserComponent::canSelectDirectories,
                         [this, chooser](const FileChooser& fc)
                         {
                             if (fc.getResult().isDirectory())
                             {
                                 libraryFolder = fc.getResult();
                                 status.setText("Biblioteca: " + libraryFolder.getFullPathName(), dontSendNotification);
                             }
                         });
}

void AudioFinderEditor::runSearch()
{
    auto query = searchBox.getText().trim();
    if (query.isEmpty()) return;

    status.setText("Buscando...", dontSendNotification);
    auto key = freesoundKey.getText().trim();
    auto folder = libraryFolder;
    Component::SafePointer<AudioFinderEditor> safe(this);

    pool->addJob([safe, query, key, folder]
    {
        Array<SearchResult> all;
        all.addArray(SearchSources::searchLocal(folder, query));
        all.addArray(SearchSources::searchFreesound(key, query));
        all.addArray(SearchSources::searchInternetArchive(query));

        MessageManager::callAsync([safe, all]
        {
            if (safe == nullptr) return;
            safe->results = all;
            safe->list.updateContent();
            safe->list.repaint();
            safe->status.setText(String(all.size()) + " resultados", dontSendNotification);
        });
    });
}

void AudioFinderEditor::paintListBoxItem(int row, Graphics& g, int w, int h, bool selected)
{
    if (!isPositiveAndBelow(row, results.size())) return;
    if (selected) g.fillAll(Colour(0xff3a3a4a));
    g.setColour(Colours::white);
    g.setFont(14.0f);
    auto& r = results.getReference(row);
    g.drawText(r.title, 8, 0, w - 160, h, Justification::centredLeft, true);
    g.setColour(Colours::grey);
    g.drawText(r.source, w - 150, 0, 142, h, Justification::centredRight);
}

var AudioFinderEditor::getDragSourceDescription(const SparseSet<int>& rows)
{
    // Disparamos el arrastre EXTERNO (hacia FL) desde aquí.
    if (rows.size() > 0)
    {
        int row = rows[0];
        // Se hace en el próximo ciclo para no bloquear el mouse-drag mientras se descarga.
        MessageManager::callAsync([this, row] { startExternalDrag(row); });
    }
    return {}; // vacío: cancela el drag interno de JUCE
}

void AudioFinderEditor::startExternalDrag(int row)
{
    if (!isPositiveAndBelow(row, results.size())) return;
    auto r = results[row];

    // Local: arrastrar directo. Remoto: ya debería estar en caché por el preview.
    auto file = SearchSources::downloadToTemp(r);
    if (!file.existsAsFile())
    {
        status.setText("No se pudo obtener el archivo", dontSendNotification);
        return;
    }
    DragAndDropContainer::performExternalDragDropOfFiles({ file.getFullPathName() }, false);
}

void AudioFinderEditor::listBoxItemClicked(int row, const MouseEvent&)
{
    // Pre-descarga en segundo plano para que el arrastre sea instantáneo
    if (!isPositiveAndBelow(row, results.size())) return;
    auto r = results[row];
    if (r.source == "Local") return;
    pool->addJob([r] { SearchSources::downloadToTemp(r); });
}

void AudioFinderEditor::listBoxItemDoubleClicked(int row, const MouseEvent&) { preview(row); }

void AudioFinderEditor::preview(int row)
{
    if (!isPositiveAndBelow(row, results.size())) return;
    auto r = results[row];
    Component::SafePointer<AudioFinderEditor> safe(this);

    pool->addJob([safe, r]
    {
        auto file = SearchSources::downloadToTemp(r);
        MessageManager::callAsync([safe, file]
        {
            if (safe == nullptr || !file.existsAsFile()) return;
            safe->transport.stop();
            safe->transport.setSource(nullptr);
            if (auto* reader = safe->formats.createReaderFor(file))
            {
                safe->readerSource = std::make_unique<AudioFormatReaderSource>(reader, true);
                safe->transport.setSource(safe->readerSource.get(), 0, nullptr, reader->sampleRate);
                safe->transport.start();
            }
        });
    });
}
