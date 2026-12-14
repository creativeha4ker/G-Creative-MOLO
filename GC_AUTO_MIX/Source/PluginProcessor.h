#pragma once
#include <JuceHeader.h>
#include <array>
#include <juce_dsp/juce_dsp.h>

class GCreativeAutoMixAudioProcessor final : public juce::AudioProcessor
{
public:
    GCreativeAutoMixAudioProcessor();
    ~GCreativeAutoMixAudioProcessor() override = default;
    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;
    juce::AudioProcessorValueTreeState parameters;
    bool loadMatchJson(const juce::File& file, juce::String& error);
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    std::array<float, 2> hpInput{}, hpOutput{}, essLowpass{}, levelEnvelope{}, deEssEnvelope{}, compressorEnvelope{};
    float autoGain = 1.0f;
    float limiterGain = 1.0f;
    std::array<juce::dsp::IIR::Filter<float>, 2> eqLow, eqMid, eqHigh;
    double sr = 44100.0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GCreativeAutoMixAudioProcessor)
};
