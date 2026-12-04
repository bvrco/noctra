#include "PluginProcessor.h"
#include "PluginEditor.h"

NoctraVoxAudioProcessor::NoctraVoxAudioProcessor()
: AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true)
                                .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
  parameters(*this, nullptr, "PARAMETERS", createParameterLayout())
{}

NoctraVoxAudioProcessor::APVTS::ParameterLayout NoctraVoxAudioProcessor::createParameterLayout()
{
    APVTS::ParameterLayout p;
    auto add = [&p](const char* id, const char* name, float lo, float hi, float def, float step = 0.01f) {
        p.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{id, 1}, name,
            juce::NormalisableRange<float>(lo, hi, step), def));
    };
    auto toggle = [&p](const char* id, const char* name, bool def) {
        p.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{id, 1}, name, def));
    };

    toggle("tuneOn", "Tune", false); add("retune", "Retune", 0, 100, 35);
    add("human", "Humanize", 0, 100, 25); add("vibrato", "Vibrato", 0, 100, 0);
    add("preOn", "Preamp", 0, 1, 1); add("drive", "Drive", 0, 24, 3);
    add("air", "Air", 0, 12, 0);
    add("eqLow", "Low", -12, 12, 0); add("eqLowMid", "Low Mid", -12, 12, 0);
    add("eqMid", "Mid", -12, 12, 0); add("eqHighMid", "High Mid", -12, 12, 0);
    add("eqHigh", "High", -12, 12, 0); add("eqTrim", "EQ Trim", -12, 12, 0);
    add("comp", "Compression", 0, 100, 25); add("deess", "De-esser", 0, 100, 0);
    add("gate", "Gate", 0, 100, 0);
    add("reverbMix", "Reverb Mix", 0, 100, 12); add("reverbSize", "Reverb Size", 0, 100, 45);
    add("delayMix", "Delay Mix", 0, 100, 0); add("delayTime", "Delay Time", 30, 1200, 280);
    add("duck", "FX Duck", 0, 100, 0);
    add("formant", "Formant", -12, 12, 0); add("chorus", "Chorus", 0, 100, 0);
    add("autopan", "Auto Pan", 0, 100, 0); add("sat", "Saturation", 0, 100, 0);
    add("input", "Input", -24, 24, 0); add("output", "Output", -24, 24, 0);
    return p;
}

float NoctraVoxAudioProcessor::value(const char* id) const
{
    if (auto* v = parameters.getRawParameterValue(id)) return v->load();
    return 0.0f;
}

void NoctraVoxAudioProcessor::prepareToPlay(double sr, int samplesPerBlock)
{
    currentSampleRate = sr;
    delayBuffer.setSize(2, juce::jmax(1, (int)(sr * 2.0)));
    delayBuffer.clear();
    delayWrite = 0;
    gainSmooth.reset(sr, 0.02);
    reverb.reset();
    reverbParams.roomSize = 0.45f;
    reverbParams.damping = 0.55f;
    reverbParams.wetLevel = 0.25f;
    reverbParams.dryLevel = 0.75f;
    reverbParams.width = 1.0f;
    reverb.setParameters(reverbParams);
}

void NoctraVoxAudioProcessor::releaseResources() {}

void NoctraVoxAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int channels = buffer.getNumChannels();
    const int n = buffer.getNumSamples();
    const float inGain = juce::Decibels::decibelsToGain(value("input"));
    const float outGain = juce::Decibels::decibelsToGain(value("output"));
    const float drive = 1.0f + value("drive") * 0.16f + value("sat") * 0.035f;
    const float comp = value("comp") * 0.01f;
    const float gate = value("gate") * 0.00022f;
    const float deess = value("deess") * 0.0025f;
    const float wet = value("reverbMix") * 0.01f;
    const float dWet = value("delayMix") * 0.01f;
    const int delaySamples = juce::jlimit(1, delayBuffer.getNumSamples() - 1,
        (int)(currentSampleRate * value("delayTime") * 0.001f));
    const float duck = value("duck") * 0.01f;
    const float panDepth = value("autopan") * 0.01f;
    const float chorus = value("chorus") * 0.01f;
    const float eqGain = juce::Decibels::decibelsToGain(value("eqTrim") * 0.5f);
    const float tone = (value("eqLow") + value("eqLowMid") + value("eqMid") +
                        value("eqHighMid") + value("eqHigh") + value("air")) / 72.0f;
    const bool tuneEnabled = value("tuneOn") > 0.5f;
    juce::ignoreUnused(tuneEnabled); // Pitch correction engine is a future DSP milestone.

    for (int i = 0; i < n; ++i)
    {
        float mono = 0.0f;
        for (int ch = 0; ch < channels; ++ch) mono += buffer.getSample(ch, i);
        mono /= (float)juce::jmax(1, channels);
        const float duckGain = 1.0f - duck * juce::jlimit(0.0f, 0.85f, std::abs(mono) * 2.0f);

        for (int ch = 0; ch < channels; ++ch)
        {
            float x = buffer.getSample(ch, i) * inGain;
            x = std::tanh(x * drive) / std::tanh(drive);
            x *= eqGain * juce::jlimit(0.5f, 1.5f, 1.0f + tone);
            const float absx = std::abs(x);
            if (gate > 0.0f && absx < gate) x *= absx / juce::jmax(gate, 0.00001f);
            if (comp > 0.001f) {
                const float threshold = 0.75f - comp * 0.55f;
                if (absx > threshold) x = std::copysign(threshold + (absx - threshold) * (1.0f - comp * 0.72f), x);
            }
            if (deess > 0.0f && absx > 0.45f) x *= 1.0f - deess * 0.35f;
            const int read = (delayWrite - delaySamples + delayBuffer.getNumSamples()) % delayBuffer.getNumSamples();
            const float delayed = delayBuffer.getSample(ch % 2, read);
            delayBuffer.setSample(ch % 2, delayWrite, x + delayed * 0.22f);
            float y = x * (1.0f - dWet) + delayed * dWet * duckGain;
            if (channels == 2 && panDepth > 0.001f) {
                const float phase = (float)(2.0 * juce::MathConstants<double>::pi * (double)i / juce::jmax(1.0, currentSampleRate * 1.8));
                const float pan = 1.0f + (ch == 0 ? -1.0f : 1.0f) * panDepth * 0.45f * std::sin(phase);
                y *= pan;
            }
            if (chorus > 0.001f) y = y * (1.0f - chorus * 0.22f) + delayed * chorus * 0.22f;
            buffer.setSample(ch, i, y * outGain);
        }
        delayWrite = (delayWrite + 1) % delayBuffer.getNumSamples();
    }

    if (wet > 0.001f) {
        reverbParams.wetLevel = wet * 0.65f;
        reverbParams.dryLevel = 1.0f - wet * 0.35f;
        reverbParams.roomSize = value("reverbSize") * 0.01f;
        reverb.setParameters(reverbParams);
        if (channels >= 2)
            reverb.processStereo(buffer.getWritePointer(0), buffer.getWritePointer(1), n);
        else if (channels == 1)
            reverb.processMono(buffer.getWritePointer(0), n);
    }
}

juce::AudioProcessorEditor* NoctraVoxAudioProcessor::createEditor()
{
    return new NoctraVoxAudioProcessorEditor(*this);
}

void NoctraVoxAudioProcessor::getStateInformation(juce::MemoryBlock& dest)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, dest);
}

void NoctraVoxAudioProcessor::setStateInformation(const void* data, int size)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, size));
    if (xml && xml->hasTagName(parameters.state.getType()))
        parameters.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new NoctraVoxAudioProcessor();
}
