#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
class GCreativeAutoMixAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
 explicit GCreativeAutoMixAudioProcessorEditor(GCreativeAutoMixAudioProcessor&);
 void paint(juce::Graphics&) override;
 void resized() override;
private:
 GCreativeAutoMixAudioProcessor& processor;
 juce::GenericAudioProcessorEditor controls;
 juce::ComboBox presetSelector;
 juce::TextButton loadMatchButton { "LOAD MATCH JSON" };
 juce::TextButton saveMatchButton { "SAVE MATCH JSON" };
 juce::Label statusLabel;
 std::unique_ptr<juce::FileChooser> fileChooser;
 JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GCreativeAutoMixAudioProcessorEditor)
};
