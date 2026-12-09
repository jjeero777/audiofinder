#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include "PluginProcessor.h"
#include "SearchSources.h"

class AudioFinderEditor : public juce::AudioProcessorEditor,
                          public juce::DragAndDropContainer,
                          private juce::ListBoxModel,
                          private juce::TextEditor::Listener
{
public:
    explicit AudioFinderEditor(AudioFinderProcessor&);
    ~AudioFinderEditor() override;

    void resized() override;
    void paint(juce::Graphics&) override;

private:
    // ListBoxModel
    int getNumRows() override { return results.size(); }
    void paintListBoxItem(int row, juce::Graphics&, int w, int h, bool selected) override;
    juce::var getDragSourceDescription(const juce::SparseSet<int>& rows) override;
    void listBoxItemClicked(int row, const juce::MouseEvent&) override;
    void listBoxItemDoubleClicked(int row, const juce::MouseEvent&) override;

    // TextEditor::Listener
    void textEditorReturnKeyPressed(juce::TextEditor&) override { runSearch(); }

    // Arrastre a FL Studio: ver mouseDrag
    void startExternalDrag(int row);
    void runSearch();
    void chooseLibraryFolder();

    // Preescucha
    void preview(int row);

    juce::TextEditor searchBox;
    juce::TextButton searchButton { "Buscar" }, folderButton { "Carpeta local..." };
    juce::TextEditor freesoundKey;
    juce::Label status;
    juce::ListBox list { "results", this };

    juce::Array<SearchResult> results;
    juce::File libraryFolder;

    juce::AudioDeviceManager deviceManager;
    juce::AudioFormatManager formats;
    juce::AudioSourcePlayer player;
    std::unique_ptr<juce::AudioFormatReaderSource> readerSource;
    juce::AudioTransportSource transport;

    class DragOverlay;
    std::unique_ptr<juce::ThreadPool> pool;

    AudioFinderProcessor& proc;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(AudioFinderEditor)
};
