#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

namespace
{
    constexpr float pi = 3.14159265358979323846f;
    float readInterpolated(const std::vector<float>& memory, double position)
    {
        const auto size = static_cast<int>(memory.size());
        while (position < 0.0)
            position += size;
        while (position >= size)
            position -= size;

        const int indexA = static_cast<int>(position);
        const int indexB = (indexA + 1) % size;
        const float fraction = static_cast<float>(position - indexA);
        return memory[static_cast<size_t>(indexA)] * (1.0f - fraction)
             + memory[static_cast<size_t>(indexB)] * fraction;
    }
}

GCreativeAIChoir100AudioProcessor::GCreativeAIChoir100AudioProcessor()
    : AudioProcessor(BusesProperties()
          .withInput("Input", juce::AudioChannelSet::stereo(), true)
          .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "CHOIR_STATE", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout
GCreativeAIChoir100AudioProcessor::createParameterLayout()
{
    using Float = juce::AudioParameterFloat;
    using Int = juce::AudioParameterInt;
    using Bool = juce::AudioParameterBool;

    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    layout.add(std::make_unique<Bool>("bypass", "Bypass", false));
    layout.add(std::make_unique<Int>("voices", "Voices", 1, 100, 48));
    layout.add(std::make_unique<Float>("mix", "Choir Mix",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.42f));
    layout.add(std::make_unique<Float>("width", "Stereo Width",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.85f));
    layout.add(std::make_unique<Float>("detune", "Detune",
        juce::NormalisableRange<float>(0.0f, 25.0f, 0.01f), 9.0f));
    layout.add(std::make_unique<Float>("humanize", "Humanize",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.65f));
    layout.add(std::make_unique<Float>("depth", "Movement",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.55f));
    return layout;
}

void GCreativeAIChoir100AudioProcessor::prepareToPlay(double sampleRate, int)
{
    currentSampleRate = sampleRate;
    delayMemorySize = juce::jmax(8, static_cast<int>(sampleRate * 0.09) + 8);
    delayMemory.assign(static_cast<size_t>(getTotalNumOutputChannels()),
                       std::vector<float>(static_cast<size_t>(delayMemorySize), 0.0f));
    writePosition = 0;

    for (int i = 0; i < maxVoices; ++i)
        phases[static_cast<size_t>(i)] = (static_cast<double>(i) * 2.399963229728653) ;
}

void GCreativeAIChoir100AudioProcessor::releaseResources()
{
    delayMemory.clear();
}

bool GCreativeAIChoir100AudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto output = layouts.getMainOutputChannelSet();
    const auto input = layouts.getMainInputChannelSet();
    if (output != juce::AudioChannelSet::stereo() && output != juce::AudioChannelSet::mono())
        return false;
    return input == output;
}

void GCreativeAIChoir100AudioProcessor::processBlock(juce::AudioBuffer<float>& buffer,
                                                       juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int channels = buffer.getNumChannels();
    const int samples = buffer.getNumSamples();

    auto* bypassParam = parameters.getRawParameterValue("bypass");
    const bool bypass = bypassParam != nullptr && bypassParam->load() > 0.5f;
    if (bypass || delayMemory.empty())
        return;

    const int voiceCount = juce::jlimit(1, maxVoices,
        static_cast<int>(parameters.getRawParameterValue("voices")->load()));
    const float mix = parameters.getRawParameterValue("mix")->load();
    const float width = parameters.getRawParameterValue("width")->load();
    const float detune = parameters.getRawParameterValue("detune")->load();
    const float humanize = parameters.getRawParameterValue("humanize")->load();
    const float movement = parameters.getRawParameterValue("depth")->load();

    const double baseDelay = currentSampleRate * 0.012;
    const double detuneDepth = currentSampleRate * (0.00012 + detune * 0.000025);
    const double movementDepth = currentSampleRate * (0.00015 + movement * 0.0022);

    for (int sample = 0; sample < samples; ++sample)
    {
        std::array<float, 2> dry { 0.0f, 0.0f };
        std::array<float, 2> wet { 0.0f, 0.0f };

        for (int channel = 0; channel < channels; ++channel)
        {
            dry[static_cast<size_t>(channel)] = buffer.getSample(channel, sample);
            delayMemory[static_cast<size_t>(channel)][static_cast<size_t>(writePosition)] =
                dry[static_cast<size_t>(channel)];
        }

        for (int voice = 0; voice < voiceCount; ++voice)
        {
            const double voiceIndex = static_cast<double>(voice);
            const double spread = voiceCount > 1 ? voiceIndex / (voiceCount - 1.0) : 0.5;
            const double phase = phases[static_cast<size_t>(voice)];
            const double rate = 0.11 + std::fmod(voiceIndex * 0.037, 0.31);
            const double lfo = std::sin(phase + (writePosition / currentSampleRate) * rate * 2.0 * pi);
            const double slowLfo = std::sin(phase * 1.73 + (writePosition / currentSampleRate) * 0.071);
            const double personalDelay = baseDelay
                + (spread - 0.5) * currentSampleRate * 0.018
                + lfo * movementDepth
                + slowLfo * humanize * currentSampleRate * 0.0008
                + std::sin(phase * 0.61) * detuneDepth;
            const double safeDelay = juce::jlimit(2.0, static_cast<double>(delayMemorySize - 3),
                                                    personalDelay);
            const double readPosition = static_cast<double>(writePosition) - safeDelay;

            const float pan = static_cast<float>((spread * 2.0 - 1.0) * width);
            const float leftGain = std::sqrt(0.5f * (1.0f - pan));
            const float rightGain = std::sqrt(0.5f * (1.0f + pan));

            for (int channel = 0; channel < channels; ++channel)
            {
                const float voiceSample = readInterpolated(
                    delayMemory[static_cast<size_t>(channel)], readPosition);
                if (channels == 1)
                    wet[0] += voiceSample;
                else if (channel == 0)
                    wet[0] += voiceSample * leftGain;
                else
                    wet[1] += voiceSample * rightGain;
            }
        }

        const float normalise = 1.0f / std::sqrt(static_cast<float>(voiceCount));
        for (int channel = 0; channel < channels; ++channel)
        {
            const auto index = static_cast<size_t>(channel);
            const float choir = wet[index] * normalise * 0.72f;
            const float output = dry[index] * (1.0f - mix) + choir * mix;
            buffer.setSample(channel, sample, output);
        }

        writePosition = (writePosition + 1) % delayMemorySize;
    }
}

juce::AudioProcessorEditor* GCreativeAIChoir100AudioProcessor::createEditor()
{
    return new GCreativeAIChoir100AudioProcessorEditor(*this);
}

void GCreativeAIChoir100AudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    if (auto state = parameters.copyState(); auto xml = state.createXml())
        copyXmlToBinary(*xml, destData);
}

void GCreativeAIChoir100AudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary(data, sizeInBytes))
        if (xml->hasTagName(parameters.state.getType()))
            parameters.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new GCreativeAIChoir100AudioProcessor();
}
