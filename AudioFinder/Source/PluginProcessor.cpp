#include "PluginProcessor.h"
#include "PluginEditor.h"

juce::AudioProcessorEditor* AudioFinderProcessor::createEditor()
{
    return new AudioFinderEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new AudioFinderProcessor();
}
