#pragma once
#include <JuceHeader.h>
#include <array>
#include <atomic>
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
    int getSelectedPresetId() const noexcept { return selectedPresetId.load(); }
    void setSelectedPresetId(int id) noexcept { selectedPresetId.store(juce::jlimit(1, 4, id)); }
private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    std::atomic<int> selectedPresetId { 1 };
    std::array<float, 2> hpInput{}, hpOutput{}, essLowpass{}, levelEnvelope{}, deEssEnvelope{}, compressorEnvelope{};
    float autoGain = 1.0f;
    float limiterGain = 1.0f;
    struct Biquad
    {
        float b0 = 1.0f, b1 = 0.0f, b2 = 0.0f, a1 = 0.0f, a2 = 0.0f;
        float z1 = 0.0f, z2 = 0.0f;
        void reset() noexcept { z1 = z2 = 0.0f; }
        void setIdentity() noexcept { b0 = 1.0f; b1 = b2 = a1 = a2 = 0.0f; reset(); }
        float process(float x, const std::array<float, 5>& target, float smoothing) noexcept
        {
            b0 += smoothing * (target[0] - b0);
            b1 += smoothing * (target[1] - b1);
            b2 += smoothing * (target[2] - b2);
            a1 += smoothing * (target[3] - a1);
            a2 += smoothing * (target[4] - a2);
            const float y = b0 * x + z1;
            z1 = b1 * x - a1 * y + z2;
            z2 = b2 * x - a2 * y;
            return y;
        }
    };
    std::array<Biquad, 2> eqLow, eqMid, eqHigh;
    double sr = 44100.0;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(GCreativeAutoMixAudioProcessor)
};
