#include "PluginEditor.h"

GCreativeAutoMixAudioProcessorEditor::GCreativeAutoMixAudioProcessorEditor(GCreativeAutoMixAudioProcessor& p)
 : AudioProcessorEditor(&p), processor(p), controls(p)
{
    setSize(480, 580);
    addAndMakeVisible(controls);
    addAndMakeVisible(presetSelector);
    presetSelector.addItem("Choose vocal preset...", 1);
    presetSelector.addItem("Gospel Vocal", 2);
    presetSelector.addItem("Hausa Afro Vocal", 3);
    presetSelector.addItem("Choir Vocal", 4);
    presetSelector.setSelectedId(processor.getSelectedPresetId(), juce::dontSendNotification);
    presetSelector.onChange = [this]
    {
        struct PresetValues { float amount, target, compression, gate, deess, output, low, mid, high; };
        PresetValues values{};
        const int selected = presetSelector.getSelectedId();
        processor.setSelectedPresetId(selected);
        if (selected == 2) values = { 0.72f, -18.0f, 3.0f, 0.12f, 0.32f, -1.0f, -1.0f, 0.8f, 1.0f };
        else if (selected == 3) values = { 0.68f, -18.0f, 2.6f, 0.08f, 0.28f, -1.0f, 0.8f, 0.4f, 0.8f };
        else if (selected == 4) values = { 0.58f, -20.0f, 2.2f, 0.05f, 0.22f, -2.0f, -0.8f, 0.5f, -0.5f };
        else return;

        const std::array<std::pair<const char*, float>, 9> settings {{
            { "amount", values.amount }, { "target", values.target },
            { "compression", values.compression }, { "gate", values.gate },
            { "deess", values.deess }, { "output", values.output },
            { "eq_low", values.low }, { "eq_mid", values.mid }, { "eq_high", values.high }
        }};
        for (const auto& setting : settings)
            if (auto* parameter = processor.parameters.getParameter(setting.first))
                parameter->setValueNotifyingHost(parameter->convertTo0to1(setting.second));
        statusLabel.setText(presetSelector.getText() + " loaded. Adjust by listening.", juce::dontSendNotification);
    };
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
    presetSelector.setBounds(12, 72, getWidth()-24, 30);
    controls.setBounds(12, 112, getWidth()-24, getHeight()-202);
    loadMatchButton.setBounds(12, getHeight()-78, getWidth()-24, 30);
    statusLabel.setBounds(12, getHeight()-44, getWidth()-24, 24);
}
