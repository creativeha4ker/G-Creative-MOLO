#include "PluginEditor.h"

GCreativeAIChoir100AudioProcessorEditor::GCreativeAIChoir100AudioProcessorEditor(
    GCreativeAIChoir100AudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p), controls(p)
{
    setSize(460, 430);
    addAndMakeVisible(controls);
}

void GCreativeAIChoir100AudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff171322));
    g.setColour(juce::Colour(0xffa78bfa));
    g.setFont(juce::Font(juce::FontOptions(24.0f, juce::Font::bold)));
    g.drawFittedText("G-CREATIVE AI CHOIR 100", 16, 10, getWidth() - 32, 34,
                     juce::Justification::centred, 1);
    g.setColour(juce::Colours::white.withAlpha(0.65f));
    g.setFont(juce::Font(12.0f));
    g.drawFittedText("REAL-TIME VOCAL ENSEMBLE ENGINE", 16, 43, getWidth() - 32, 20,
                     juce::Justification::centred, 1);
}

void GCreativeAIChoir100AudioProcessorEditor::resized()
{
    controls.setBounds(12, 72, getWidth() - 24, getHeight() - 84);
}
