#include "PluginEditor.h"
GCreativeAutoMixAudioProcessorEditor::GCreativeAutoMixAudioProcessorEditor(GCreativeAutoMixAudioProcessor& p)
 : AudioProcessorEditor(&p), processor(p), controls(p)
{ setSize(480, 470); addAndMakeVisible(controls); }
void GCreativeAutoMixAudioProcessorEditor::paint(juce::Graphics& g)
{
 g.fillAll(juce::Colour(0xff15121f));
 g.setColour(juce::Colour(0xffa78bfa));
 g.setFont(juce::Font(juce::FontOptions(25.0f, juce::Font::bold)));
 g.drawFittedText("G-CREATIVE AUTO MIX", 12, 10, getWidth()-24, 34, juce::Justification::centred, 1);
 g.setColour(juce::Colours::white.withAlpha(0.7f));
 g.setFont(juce::Font(12.0f));
 g.drawFittedText("ONE-CLICK VOCAL LEVEL • EQ • COMPRESSION • DE-ESS", 12, 44, getWidth()-24, 20, juce::Justification::centred, 1);
}
void GCreativeAutoMixAudioProcessorEditor::resized()
{ controls.setBounds(12, 76, getWidth()-24, getHeight()-88); }
