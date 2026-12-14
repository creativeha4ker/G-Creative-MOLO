#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

namespace
{
using BiquadCoefficients = std::array<float, 5>;

BiquadCoefficients normaliseBiquad(float b0, float b1, float b2,
                                  float a0, float a1, float a2) noexcept
{
    const float invA0 = 1.0f / a0;
    return { b0 * invA0, b1 * invA0, b2 * invA0, a1 * invA0, a2 * invA0 };
}

BiquadCoefficients lowShelf(double sampleRate, float frequency, float gainDb) noexcept
{
    const float a = std::pow(10.0f, gainDb / 40.0f);
    const float w = juce::MathConstants<float>::twoPi * frequency / static_cast<float>(sampleRate);
    const float cs = std::cos(w), sn = std::sin(w);
    constexpr float q = 0.70710678f;
    const float alpha = sn / (2.0f * q);
    const float beta = 2.0f * std::sqrt(a) * alpha;
    return normaliseBiquad(a * ((a + 1.0f) - (a - 1.0f) * cs + beta),
                           2.0f * a * ((a - 1.0f) - (a + 1.0f) * cs),
                           a * ((a + 1.0f) - (a - 1.0f) * cs - beta),
                           (a + 1.0f) + (a - 1.0f) * cs + beta,
                           -2.0f * ((a - 1.0f) + (a + 1.0f) * cs),
                           (a + 1.0f) + (a - 1.0f) * cs - beta);
}

BiquadCoefficients peakFilter(double sampleRate, float frequency, float gainDb) noexcept
{
    const float a = std::pow(10.0f, gainDb / 40.0f);
    const float w = juce::MathConstants<float>::twoPi * frequency / static_cast<float>(sampleRate);
    const float cs = std::cos(w), alpha = std::sin(w) / (2.0f * 0.8f);
    return normaliseBiquad(1.0f + alpha * a, -2.0f * cs, 1.0f - alpha * a,
                           1.0f + alpha / a, -2.0f * cs, 1.0f - alpha / a);
}

BiquadCoefficients highShelf(double sampleRate, float frequency, float gainDb) noexcept
{
    const float a = std::pow(10.0f, gainDb / 40.0f);
    const float w = juce::MathConstants<float>::twoPi * frequency / static_cast<float>(sampleRate);
    const float cs = std::cos(w), sn = std::sin(w);
    constexpr float q = 0.70710678f;
    const float alpha = sn / (2.0f * q);
    const float beta = 2.0f * std::sqrt(a) * alpha;
    return normaliseBiquad(a * ((a + 1.0f) + (a - 1.0f) * cs + beta),
                           -2.0f * a * ((a - 1.0f) + (a + 1.0f) * cs),
                           a * ((a + 1.0f) + (a - 1.0f) * cs - beta),
                           (a + 1.0f) - (a - 1.0f) * cs + beta,
                           2.0f * ((a - 1.0f) - (a + 1.0f) * cs),
                           (a + 1.0f) - (a - 1.0f) * cs - beta);
}
}

GCreativeAutoMixAudioProcessor::GCreativeAutoMixAudioProcessor()
 : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true)
   .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
   parameters(*this, nullptr, "AUTO_MIX_STATE", createParameterLayout()) {}

juce::AudioProcessorValueTreeState::ParameterLayout GCreativeAutoMixAudioProcessor::createParameterLayout()
{
    using F = juce::AudioParameterFloat;
    using B = juce::AudioParameterBool;
    juce::AudioProcessorValueTreeState::ParameterLayout p;
    p.add(std::make_unique<B>("auto", "AUTO MIX", true));
    p.add(std::make_unique<F>("amount", "Mix Amount", juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.75f));
    p.add(std::make_unique<F>("target", "Target Level", juce::NormalisableRange<float>(-24.0f, -12.0f, 0.1f), -18.0f));
    p.add(std::make_unique<F>("compression", "Compression", juce::NormalisableRange<float>(1.0f, 6.0f, 0.1f), 3.0f));
    p.add(std::make_unique<F>("gate", "Noise Gate", juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.15f));
    p.add(std::make_unique<F>("deess", "De-Esser", juce::NormalisableRange<float>(0.0f, 1.0f, 0.01f), 0.35f));
    p.add(std::make_unique<F>("output", "Output", juce::NormalisableRange<float>(-12.0f, 6.0f, 0.1f), 0.0f));
    p.add(std::make_unique<F>("eq_low", "EQ Low", juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 0.0f));
    p.add(std::make_unique<F>("eq_mid", "EQ Mid", juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 0.0f));
    p.add(std::make_unique<F>("eq_high", "EQ High", juce::NormalisableRange<float>(-12.0f, 12.0f, 0.1f), 0.0f));
    return p;
}

void GCreativeAutoMixAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    juce::ignoreUnused(samplesPerBlock);
    for (auto* filter : { &eqLow[0], &eqLow[1], &eqMid[0], &eqMid[1], &eqHigh[0], &eqHigh[1] })
        filter->setIdentity();
    hpInput.fill(0.0f); hpOutput.fill(0.0f); essLowpass.fill(0.0f); levelEnvelope.fill(0.0f);
    deEssEnvelope.fill(0.0f); compressorEnvelope.fill(0.0f); autoGain = 1.0f; limiterGain = 1.0f;
}

bool GCreativeAutoMixAudioProcessor::isBusesLayoutSupported(const BusesLayout& l) const
{
    const auto in = l.getMainInputChannelSet(), out = l.getMainOutputChannelSet();
    return (in == out) && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

void GCreativeAutoMixAudioProcessor::processBlock(juce::AudioBuffer<float>& b, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals guard;
    const int channels = juce::jmin(2, b.getNumChannels());
    const int n = b.getNumSamples();
    const bool enabled = parameters.getRawParameterValue("auto")->load() > 0.5f;
    const float amount = parameters.getRawParameterValue("amount")->load();
    const float targetDb = parameters.getRawParameterValue("target")->load();
    const float ratio = parameters.getRawParameterValue("compression")->load();
    const float gate = parameters.getRawParameterValue("gate")->load();
    const float deEss = parameters.getRawParameterValue("deess")->load();
    const float outGain = juce::Decibels::decibelsToGain(parameters.getRawParameterValue("output")->load());
    const float lowDb = parameters.getRawParameterValue("eq_low")->load();
    const float midDb = parameters.getRawParameterValue("eq_mid")->load();
    const float highDb = parameters.getRawParameterValue("eq_high")->load();
    // Coefficients are plain stack values: no heap allocation or shared-pointer
    // replacement occurs on the audio thread. Coefficients glide per sample.
    const auto lowCoeffs = lowShelf(sr, 120.0f, lowDb);
    const auto midCoeffs = peakFilter(sr, 1200.0f, midDb);
    const auto highCoeffs = highShelf(sr, 8000.0f, highDb);
    const float eqSmoothing = 1.0f - std::exp(-1.0f / (0.020f * static_cast<float>(sr)));

    // AUTO MIX off bypasses dynamics, but the manual EQ, output trim and safety limiter remain active.
    if (!enabled)
    {
        constexpr float ceiling = 0.89125094f;
        const float limiterRelease = std::exp(-1.0f / (0.05f * static_cast<float>(sr)));
        for (int i = 0; i < n; ++i)
        {
            float peak = 0.0f;
            for (int c = 0; c < channels; ++c)
            {
                const auto k = static_cast<size_t>(c);
                float x = b.getSample(c, i) * outGain;
                x = eqHigh[k].process(eqMid[k].process(eqLow[k].process(x, lowCoeffs, eqSmoothing), midCoeffs, eqSmoothing), highCoeffs, eqSmoothing);
                b.setSample(c, i, x);
                peak = juce::jmax(peak, std::abs(x));
            }
            const float wantedLimiterGain = peak > ceiling ? ceiling / peak : 1.0f;
            if (wantedLimiterGain < limiterGain) limiterGain = wantedLimiterGain;
            else limiterGain = limiterRelease * limiterGain + (1.0f - limiterRelease) * wantedLimiterGain;
            for (int c = 0; c < channels; ++c)
                b.setSample(c, i, b.getSample(c, i) * limiterGain);
        }
        return;
    }

    double sumSq = 0.0;
    for (int c = 0; c < channels; ++c)
        for (int i = 0; i < n; ++i) { const float x = b.getSample(c, i); sumSq += x * x; }
    const float rms = std::sqrt(static_cast<float>(sumSq / juce::jmax(1, channels * n)));
    const float target = juce::Decibels::decibelsToGain(targetDb);
    const float wantedGain = rms > 1.0e-5f ? juce::jlimit(0.25f, 4.0f, target / rms) : 1.0f;
    // Smooth the target gain per sample to avoid block-boundary gain steps.
    const float gainSmooth = std::exp(-1.0f / (0.35f * static_cast<float>(sr)));

    const float hpAlpha = std::exp(-2.0f * juce::MathConstants<float>::pi * 75.0f / static_cast<float>(sr));
    const float essLowpassAlpha = std::exp(-2.0f * juce::MathConstants<float>::pi * 5500.0f / static_cast<float>(sr));
    const float envA = std::exp(-1.0f / (0.012f * static_cast<float>(sr)));
    const float releaseA = std::exp(-1.0f / (0.11f * static_cast<float>(sr)));
    const float compAttackA = std::exp(-1.0f / (0.008f * static_cast<float>(sr)));
    const float compReleaseA = std::exp(-1.0f / (0.10f * static_cast<float>(sr)));
    const float essAttackA = std::exp(-1.0f / (0.003f * static_cast<float>(sr)));
    const float essReleaseA = std::exp(-1.0f / (0.075f * static_cast<float>(sr)));
    const float gateFloor = juce::Decibels::decibelsToGain(-55.0f + gate * 25.0f);
    const float threshold = juce::Decibels::decibelsToGain(-20.0f);
    const float compAmount = juce::jlimit(0.0f, 1.0f, amount);

    for (int i = 0; i < n; ++i)
    {
        autoGain = gainSmooth * autoGain + (1.0f - gainSmooth) * wantedGain;
        for (int c = 0; c < channels; ++c)
        {
            const auto k = static_cast<size_t>(c);
            float x = b.getSample(c, i);
            // Gentle 75 Hz high-pass to reduce rumble.
            const float hp = hpAlpha * (hpOutput[k] + x - hpInput[k]);
            hpInput[k] = x; hpOutput[k] = hp;

            // A 5.5 kHz high-pass band drives the de-esser detector.
            // This avoids using a raw sample difference, which overreacts to transients.
            essLowpass[k] = essLowpassAlpha * essLowpass[k]
                          + (1.0f - essLowpassAlpha) * hp;
            const float high = hp - essLowpass[k];
            const float essLevel = std::abs(high);
            const float essCoeff = essLevel > deEssEnvelope[k] ? essAttackA : essReleaseA;
            deEssEnvelope[k] = essCoeff * deEssEnvelope[k] + (1.0f - essCoeff) * essLevel;
            const float essReduction = juce::jlimit(0.0f, 0.55f, (deEssEnvelope[k] - 0.035f) * 5.0f) * deEss;
            x = hp - high * essReduction;

            const float level = std::abs(x);
            const float coeff = level > levelEnvelope[k] ? envA : releaseA;
            levelEnvelope[k] = coeff * levelEnvelope[k] + (1.0f - coeff) * level;
            float gateGain = 1.0f;
            if (gate > 0.001f && levelEnvelope[k] < gateFloor)
                gateGain = juce::jlimit(0.12f, 1.0f, levelEnvelope[k] / juce::jmax(1.0e-5f, gateFloor));

            float compressed = x;
            const float effective = std::abs(compressed * autoGain);
            const float compCoeff = effective > compressorEnvelope[k] ? compAttackA : compReleaseA;
            compressorEnvelope[k] = compCoeff * compressorEnvelope[k]
                                  + (1.0f - compCoeff) * effective;
            if (compressorEnvelope[k] > threshold)
            {
                const float overDb = juce::Decibels::gainToDecibels(compressorEnvelope[k] / threshold);
                const float reductionDb = overDb * (1.0f - 1.0f / ratio);
                compressed *= juce::Decibels::decibelsToGain(-reductionDb * compAmount);
            }
            const float processed = compressed * autoGain * gateGain;
            const float dry = b.getSample(c, i);
            float mixed = (dry * (1.0f - amount) + processed * amount) * outGain;
            mixed = eqHigh[k].process(eqMid[k].process(eqLow[k].process(mixed, lowCoeffs, eqSmoothing), midCoeffs, eqSmoothing), highCoeffs, eqSmoothing);
            b.setSample(c, i, mixed);
        }

        // Linked stereo sample-peak safety limiter at -1 dBFS. The gain reduction
        // attacks immediately and releases smoothly to avoid abrupt recovery.
        float peak = 0.0f;
        for (int c = 0; c < channels; ++c)
            peak = juce::jmax(peak, std::abs(b.getSample(c, i)));
        constexpr float ceiling = 0.89125094f; // -1 dBFS
        const float wantedLimiterGain = peak > ceiling ? ceiling / peak : 1.0f;
        const float limiterRelease = std::exp(-1.0f / (0.05f * static_cast<float>(sr)));
        if (wantedLimiterGain < limiterGain)
            limiterGain = wantedLimiterGain;
        else
            limiterGain = limiterRelease * limiterGain + (1.0f - limiterRelease) * wantedLimiterGain;
        for (int c = 0; c < channels; ++c)
            b.setSample(c, i, b.getSample(c, i) * limiterGain);
    }
}


bool GCreativeAutoMixAudioProcessor::loadMatchJson(const juce::File& file, juce::String& error)
{
    if (!file.existsAsFile())
    {
        error = "The selected JSON file does not exist.";
        return false;
    }

    // Keep untrusted match files bounded before parsing them on the message thread.
    constexpr juce::int64 maxMatchFileBytes = 1024 * 1024;
    if (file.getSize() <= 0 || file.getSize() > maxMatchFileBytes)
    {
        error = "Invalid match JSON file size. Expected a file between 1 byte and 1 MiB.";
        return false;
    }

    const auto document = juce::JSON::parse(file);
    const auto* root = document.getDynamicObject();
    if (root == nullptr)
    {
        error = "Invalid JSON: expected a JSON object.";
        return false;
    }

    // Reject unknown top-level keys so the plugin follows the versioned contract.
    const auto& rootProperties = root->getProperties();
    for (int i = 0; i < rootProperties.size(); ++i)
    {
        const auto key = rootProperties.getName(i).toString();
        if (key != "schema_version" && key != "engine"
            && key != "analysis" && key != "parameters")
        {
            error = "Unknown top-level match JSON key: " + key;
            return false;
        }
    }

    const auto schemaVersion = root->getProperty("schema_version");
    const bool isNumericVersion = schemaVersion.isInt() || schemaVersion.isInt64();
    if (!isNumericVersion || static_cast<juce::int64>(schemaVersion) != 1)
    {
        error = "Unsupported match JSON schema_version. Expected numeric version 1.";
        return false;
    }

    if (root->getProperty("engine").toString() != "gcreative.reference-match")
    {
        error = "This file was not created by the G-Creative reference-match engine.";
        return false;
    }

    // Validate optional analysis metadata using the same basic contract as the Python validator.
    if (root->hasProperty("analysis"))
    {
        const auto analysisValue = root->getProperty("analysis");
        const auto* analysis = analysisValue.getDynamicObject();
        if (analysis == nullptr)
        {
            error = "Invalid JSON: analysis must be an object when present.";
            return false;
        }

        if (analysis->hasProperty("method") && !analysis->getProperty("method").isString())
        {
            error = "Invalid analysis.method: expected a string.";
            return false;
        }

        if (analysis->hasProperty("sample_rate"))
        {
            const auto rate = analysis->getProperty("sample_rate");
            if ((!rate.isInt() && !rate.isInt64())
                || static_cast<juce::int64>(rate) < 16000)
            {
                error = "Invalid analysis.sample_rate: expected an integer >= 16000.";
                return false;
            }
        }

        if (analysis->hasProperty("confidence"))
        {
            const auto confidence = analysis->getProperty("confidence");
            if (confidence.isBool()
                || (!confidence.isDouble() && !confidence.isInt() && !confidence.isInt64()))
            {
                error = "Invalid analysis.confidence: expected a number from 0 to 1.";
                return false;
            }

            const double confidenceValue = static_cast<double>(confidence);
            if (!std::isfinite(confidenceValue) || confidenceValue < 0.0 || confidenceValue > 1.0)
            {
                error = "Invalid analysis.confidence: expected a finite number from 0 to 1.";
                return false;
            }
        }
    }

    const auto values = root->getProperty("parameters");
    const auto* parameterObject = values.getDynamicObject();
    if (parameterObject == nullptr)
    {
        error = "Invalid JSON: the parameters field must be an object.";
        return false;
    }

    // The version-1 schema disallows unknown parameter keys.
    if (parameterObject->getProperties().size() != 6)
    {
        error = "Invalid parameters object: expected exactly six supported parameter keys.";
        return false;
    }

    const juce::StringArray requiredIds {
        "amount", "target", "compression", "gate", "deess", "output"
    };

    struct PendingValue
    {
        juce::RangedAudioParameter* parameter = nullptr;
        float normalised = 0.0f;
    };
    juce::Array<PendingValue> pending;

    // Validate every value before changing any host parameter.
    for (const auto& id : requiredIds)
    {
        const auto value = parameterObject->getProperty(id);
        if (value.isVoid() || (!value.isDouble() && !value.isInt() && !value.isInt64()))
        {
            error = "Missing or non-numeric parameter: " + id;
            return false;
        }

        const double numericValue = static_cast<double>(value);
        if (!std::isfinite(numericValue))
        {
            error = "Non-finite parameter value: " + id;
            return false;
        }

        auto* parameter = parameters.getParameter(id);
        if (parameter == nullptr)
        {
            error = "Plugin parameter is unavailable: " + id;
            return false;
        }

        const auto range = parameter->getNormalisableRange();
        if (numericValue < static_cast<double>(range.start)
            || numericValue > static_cast<double>(range.end))
        {
            error = "Out-of-range parameter value: " + id;
            return false;
        }

        const auto legalValue = range.snapToLegalValue(static_cast<float>(numericValue));
        pending.add({ parameter, parameter->convertTo0to1(legalValue) });
    }

    for (const auto& item : pending)
        item.parameter->setValueNotifyingHost(item.normalised);

    error.clear();
    return true;
}

juce::AudioProcessorEditor* GCreativeAutoMixAudioProcessor::createEditor()
{ return new GCreativeAutoMixAudioProcessorEditor(*this); }

void GCreativeAutoMixAudioProcessor::getStateInformation(juce::MemoryBlock& d)
{
    auto state = parameters.copyState();
    state.setProperty("selectedPresetId", selectedPresetId.load(), nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary(*xml, d);
}

void GCreativeAutoMixAudioProcessor::setStateInformation(const void* d, int size)
{
    if (auto xml = getXmlFromBinary(d, size))
    {
        if (xml->hasTagName(parameters.state.getType()))
        {
            auto state = juce::ValueTree::fromXml(*xml);
            const int restoredPreset = static_cast<int>(state.getProperty("selectedPresetId", 1));
            selectedPresetId.store(juce::jlimit(1, 4, restoredPreset));
            parameters.replaceState(state);
        }
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{ return new GCreativeAutoMixAudioProcessor(); }
