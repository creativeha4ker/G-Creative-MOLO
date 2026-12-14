#include "PluginEditor.h"

namespace
{
    const juce::Colour bg(0xff100d19), panel(0xff1b1628), panel2(0xff211a32);
    const juce::Colour purple(0xffa855f7), violet(0xff7c3aed), white(0xfff7f3ff);
}

GCreativeAutoMixAudioProcessorEditor::GCreativeAutoMixAudioProcessorEditor(GCreativeAutoMixAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setSize(900, 620);
    setResizable(true, true);
    setResizeLimits(720, 540, 1200, 820);

    title.setText("G-Creative Auto Mix", juce::dontSendNotification);
    title.setFont(juce::Font(juce::FontOptions(30.0f, juce::Font::bold)));
    title.setColour(juce::Label::textColourId, white);
    title.setJustificationType(juce::Justification::centredLeft);
    addAndMakeVisible(title);

    subtitle.setText("SMART VOCAL & CHOIR MIXER  •  G-BEST SOUND", juce::dontSendNotification);
    subtitle.setFont(juce::Font(juce::FontOptions(12.0f, juce::Font::bold)));
    subtitle.setColour(juce::Label::textColourId, juce::Colour(0xffc4b5fd));
    addAndMakeVisible(subtitle);

    presetSelector.addItem("Choose Preset", 1);
    presetSelector.addItem("Gospel Vocal", 2);
    presetSelector.addItem("Hausa Afro Vocal", 3);
    presetSelector.addItem("Choir Vocal", 4);
    presetSelector.setSelectedId(processor.getSelectedPresetId(), juce::dontSendNotification);
    presetSelector.setColour(juce::ComboBox::backgroundColourId, panel2);
    presetSelector.setColour(juce::ComboBox::textColourId, white);
    presetSelector.setColour(juce::ComboBox::outlineColourId, purple);
    addAndMakeVisible(presetSelector);

    const std::array<const char*, 9> ids {
        "amount", "target", "compression", "gate", "deess", "output",
        "eq_low", "eq_mid", "eq_high"
    };
    const std::array<const char*, 9> names {
        "AUTO MIX", "TARGET LEVEL", "COMPRESSION", "GATE", "DE-ESSER", "OUTPUT",
        "LOW EQ", "MID EQ", "HIGH EQ"
    };

    for (int i = 0; i < (int) sliders.size(); ++i)
    {
        auto& s = sliders[(size_t)i];
        s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 84, 22);
        s.setColour(juce::Slider::rotarySliderFillColourId, purple);
        s.setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff514568));
        s.setColour(juce::Slider::thumbColourId, white);
        s.setColour(juce::Slider::textBoxTextColourId, white);
        s.setColour(juce::Slider::textBoxBackgroundColourId, panel);
        s.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        s.setName(names[(size_t)i]);
        addAndMakeVisible(s);

        labels[(size_t)i].setText(names[(size_t)i], juce::dontSendNotification);
        labels[(size_t)i].setFont(juce::Font(juce::FontOptions(11.0f, juce::Font::bold)));
        labels[(size_t)i].setColour(juce::Label::textColourId, juce::Colour(0xffe9ddff));
        labels[(size_t)i].setJustificationType(juce::Justification::centred);
        addAndMakeVisible(labels[(size_t)i]);

        attachments[(size_t)i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(
            processor.parameters, ids[(size_t)i], s);
    }

    styleButton(loadMatchButton);
    styleButton(saveMatchButton);
    addAndMakeVisible(loadMatchButton);
    addAndMakeVisible(saveMatchButton);
    addAndMakeVisible(statusLabel);
    statusLabel.setColour(juce::Label::textColourId, juce::Colour(0xffc4b5fd));
    statusLabel.setFont(juce::Font(juce::FontOptions(11.0f)));
    statusLabel.setJustificationType(juce::Justification::centred);

    presetSelector.onChange = [this]
    {
        struct Values { float amount, target, comp, gate, deess, output, low, mid, high; };
        Values v {};
        const int id = presetSelector.getSelectedId();
        processor.setSelectedPresetId(id);
        if (id == 2) v = { .72f, -18.0f, 3.0f, .12f, .32f, -1.0f, -1.0f, .8f, 1.0f };
        else if (id == 3) v = { .68f, -18.0f, 2.6f, .08f, .28f, -1.0f, .8f, .4f, .8f };
        else if (id == 4) v = { .58f, -20.0f, 2.2f, .05f, .22f, -2.0f, -.8f, .5f, -.5f };
        else return;

        const std::array<std::pair<const char*, float>, 9> values {{
            { "amount", v.amount }, { "target", v.target }, { "compression", v.comp },
            { "gate", v.gate }, { "deess", v.deess }, { "output", v.output },
            { "eq_low", v.low }, { "eq_mid", v.mid }, { "eq_high", v.high }
        }};
        for (const auto& item : values)
            if (auto* param = processor.parameters.getParameter(item.first))
                param->setValueNotifyingHost(param->convertTo0to1(item.second));
        statusLabel.setText(presetSelector.getText() + " preset loaded", juce::dontSendNotification);
    };

    loadMatchButton.onClick = [this]
    {
        loadMatchButton.setEnabled(false);
        saveMatchButton.setEnabled(false);
        statusLabel.setText("Select a reference-match JSON file...", juce::dontSendNotification);
        fileChooser = std::make_unique<juce::FileChooser>("Load G-Creative Match", juce::File{}, "*.json");
        juce::Component::SafePointer<GCreativeAutoMixAudioProcessorEditor> safe(this);
        fileChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [safe](const juce::FileChooser& chooser)
            {
                if (safe == nullptr) return;
                safe->loadMatchButton.setEnabled(true);
                safe->saveMatchButton.setEnabled(true);
                const auto file = chooser.getResult();
                if (!file.existsAsFile()) { safe->statusLabel.setText("Load cancelled", juce::dontSendNotification); return; }
                juce::String error;
                const bool ok = safe->processor.loadMatchJson(file, error);
                safe->statusLabel.setText(ok ? "Reference match loaded" : error, juce::dontSendNotification);
            });
    };

    saveMatchButton.onClick = [this]
    {
        auto root = juce::var(new juce::DynamicObject());
        auto* obj = root.getDynamicObject();
        obj->setProperty("schema_version", 1);
        obj->setProperty("engine", "gcreative.reference-match");
        auto params = juce::var(new juce::DynamicObject());
        auto* values = params.getDynamicObject();
        for (const auto* id : { "amount", "target", "compression", "gate", "deess", "output" })
            if (const auto* value = processor.parameters.getRawParameterValue(id))
                values->setProperty(id, value->load());
        obj->setProperty("parameters", params);
        const auto json = juce::JSON::toString(root, true);
        loadMatchButton.setEnabled(false);
        saveMatchButton.setEnabled(false);
        fileChooser = std::make_unique<juce::FileChooser>("Save G-Creative Match",
            juce::File::getSpecialLocation(juce::File::userDocumentsDirectory).getChildFile("G-Creative-Match.json"), "*.json");
        juce::Component::SafePointer<GCreativeAutoMixAudioProcessorEditor> safe(this);
        fileChooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
            | juce::FileBrowserComponent::warnAboutOverwriting,
            [safe, json](const juce::FileChooser& chooser)
            {
                if (safe == nullptr) return;
                safe->loadMatchButton.setEnabled(true);
                safe->saveMatchButton.setEnabled(true);
                auto file = chooser.getResult();
                if (file == juce::File{}) { safe->statusLabel.setText("Save cancelled", juce::dontSendNotification); return; }
                file = file.withFileExtension("json");
                safe->statusLabel.setText(file.replaceWithText(json) ? "Match JSON saved" : "Could not save JSON", juce::dontSendNotification);
            });
    };
    statusLabel.setText("Ready • Select a preset or adjust controls by listening", juce::dontSendNotification);
}

void GCreativeAutoMixAudioProcessorEditor::styleButton(juce::TextButton& b)
{
    b.setColour(juce::TextButton::buttonColourId, violet);
    b.setColour(juce::TextButton::buttonOnColourId, purple);
    b.setColour(juce::TextButton::textColourOffId, white);
    b.setColour(juce::TextButton::textColourOnId, white);
}

void GCreativeAutoMixAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(bg);
    g.setGradientFill(juce::ColourGradient(juce::Colour(0xff2b1744), 0, 0, bg, 0, (float)getHeight(), false));
    g.fillRoundedRectangle(getLocalBounds().toFloat().reduced(8), 18.0f);

    g.setColour(purple.withAlpha(.85f));
    g.fillRoundedRectangle(18.0f, 18.0f, (float)getWidth()-36.0f, 4.0f, 2.0f);

    g.setColour(panel.withAlpha(.96f));
    g.fillRoundedRectangle(20.0f, 112.0f, (float)getWidth()-40.0f, 260.0f, 15.0f);
    g.setColour(panel2.withAlpha(.98f));
    g.fillRoundedRectangle(20.0f, 386.0f, (float)getWidth()-40.0f, 154.0f, 15.0f);

    g.setColour(purple.withAlpha(.35f));
    g.drawRoundedRectangle(20.0f, 112.0f, (float)getWidth()-40.0f, 260.0f, 15.0f, 1.2f);
    g.drawRoundedRectangle(20.0f, 386.0f, (float)getWidth()-40.0f, 154.0f, 15.0f, 1.2f);

    g.setColour(white.withAlpha(.82f));
    g.setFont(juce::Font(juce::FontOptions(12.0f, juce::Font::bold)));
    g.drawText("VOCAL PROCESSING", 34, 120, 180, 20, juce::Justification::left);
    g.drawText("3-BAND EQUALIZER", 34, 394, 180, 20, juce::Justification::left);
    g.setColour(juce::Colour(0xffbda7df));
    g.setFont(juce::Font(juce::FontOptions(11.0f)));
    g.drawText("G-BEST SOUND STUDIO     •     AUTO VOCAL MIXING     •     VOCAL CLARITY     •     CHOIR BALANCE",
        26, getHeight()-30, getWidth()-52, 18, juce::Justification::centred);
}

void GCreativeAutoMixAudioProcessorEditor::resized()
{
    const int w = getWidth();
    const int h = getHeight();
    title.setBounds(30, 28, w-330, 42);
    subtitle.setBounds(34, 70, w-340, 22);
    presetSelector.setBounds(w-270, 42, 238, 34);

    const int topX = 34, topY = 148, topW = w-68;
    const int knobW = topW / 6;
    for (int i = 0; i < 6; ++i)
    {
        const int x = topX + i * knobW;
        labels[(size_t)i].setBounds(x, topY, knobW, 22);
        sliders[(size_t)i].setBounds(x + 5, topY + 22, knobW - 10, 180);
    }

    const int eqY = 420, eqW = (w-100)/3;
    for (int i = 0; i < 3; ++i)
    {
        const int x = 50 + i * eqW;
        labels[(size_t)(i+6)].setBounds(x, eqY, eqW, 20);
        sliders[(size_t)(i+6)].setBounds(x+10, eqY+20, eqW-20, 105);
    }

    const int buttonY = h-82;
    loadMatchButton.setBounds(w-300, buttonY, 126, 30);
    saveMatchButton.setBounds(w-164, buttonY, 132, 30);
    statusLabel.setBounds(30, h-80, w-330, 28);
}
