#include "PluginEditor.h"

GCreativeAutoMixAudioProcessorEditor::GCreativeAutoMixAudioProcessorEditor(GCreativeAutoMixAudioProcessor& p)
 : AudioProcessorEditor(&p), processor(p), controls(p)
{
    setSize(480, 540);
    addAndMakeVisible(controls);
    addAndMakeVisible(loadMatchButton);
    addAndMakeVisible(statusLabel);

    loadMatchButton.onClick = [this]
    {
        // Keep one asynchronous chooser alive at a time.
        loadMatchButton.setEnabled(false);
        statusLabel.setText("Choose a reference-match JSON file...", juce::dontSendNotification);

        fileChooser = std::make_unique<juce::FileChooser>(
            "Select G-Creative reference-match JSON",
            juce::File{},
            "*.json");

        juce::Component::SafePointer<GCreativeAutoMixAudioProcessorEditor> safeThis(this);
        fileChooser->launchAsync(
            juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [safeThis](const juce::FileChooser& chooser)
            {
                if (safeThis == nullptr)
                    return;

                safeThis->loadMatchButton.setEnabled(true);
                const auto selectedFile = chooser.getResult();
                if (!selectedFile.existsAsFile())
                {
                    safeThis->statusLabel.setText(
                        "No file selected. Current settings are unchanged.",
                        juce::dontSendNotification);
                    return;
                }

                juce::String error;
                if (safeThis->processor.loadMatchJson(selectedFile, error))
                    safeThis->statusLabel.setText("Reference match loaded.", juce::dontSendNotification);
                else
                    safeThis->statusLabel.setText(error, juce::dontSendNotification);
                safeThis->statusLabel.setTooltip(error);
            });
    };

    statusLabel.setText("Load a version-1 G-Creative match JSON file.", juce::dontSendNotification);
    statusLabel.setColour(juce::Label::textColourId, juce::Colours::white.withAlpha(0.75f));
    statusLabel.setJustificationType(juce::Justification::centred);
}

void GCreativeAutoMixAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff15121f));
    g.setColour(juce::Colour(0xffa78bfa));
    g.setFont(juce::Font(juce::FontOptions(25.0f, juce::Font::bold)));
    g.drawFittedText("G-CREATIVE AUTO MIX", 12, 10, getWidth()-24, 34, juce::Justification::centred, 1);
    g.setColour(juce::Colours::white.withAlpha(0.7f));
    g.setFont(12.0f);
    g.drawFittedText("VOCAL LEVEL • COMPRESSION • GATE • DE-ESS • 3-BAND EQ", 12, 44, getWidth()-24, 20, juce::Justification::centred, 1);
}

void GCreativeAutoMixAudioProcessorEditor::resized()
{
    controls.setBounds(12, 76, getWidth()-24, getHeight()-166);
    loadMatchButton.setBounds(12, getHeight()-78, getWidth()-24, 30);
    statusLabel.setBounds(12, getHeight()-44, getWidth()-24, 24);
}
