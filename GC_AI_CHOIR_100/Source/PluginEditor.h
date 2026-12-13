#pragma once

#include <JuceHeader.h>
#include "PluginProcessor.h"

class GCreativeAIChoir100AudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit GCreativeAIChoir100AudioProcessorEditor(GCreativeAIChoir100AudioProcessor&);
    ~GCreativeAIChoir100AudioProcessorEditor() override = default;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    GCreativeAIChoir100AudioProcessor& processor;
    juce::GenericAudioProcessorEditor controls;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GCreativeAIChoir100AudioProcessorEditor)
};
