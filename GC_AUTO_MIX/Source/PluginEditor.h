#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include <array>
#include <memory>

class GCreativeAutoMixAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit GCreativeAutoMixAudioProcessorEditor(GCreativeAutoMixAudioProcessor&);
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    void styleButton(juce::TextButton&);
    GCreativeAutoMixAudioProcessor& processor;
    juce::Label title, subtitle, statusLabel;
    juce::ComboBox presetSelector;
    std::array<juce::Slider, 9> sliders;
    std::array<juce::Label, 9> labels;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, 9> attachments;
    juce::TextButton loadMatchButton { "LOAD MATCH JSON" };
    juce::TextButton saveMatchButton { "SAVE MATCH JSON" };
    std::unique_ptr<juce::FileChooser> fileChooser;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GCreativeAutoMixAudioProcessorEditor)
};

// Custom G-Creative Auto Mix editor: all nine controls are attached to APVTS parameters.
