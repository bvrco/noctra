#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class NoctraVoxAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit NoctraVoxAudioProcessorEditor(NoctraVoxAudioProcessor&);
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    struct Knob {
        std::unique_ptr<juce::Slider> slider;
        std::unique_ptr<juce::Label> label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };
    NoctraVoxAudioProcessor& processor;
    juce::OwnedArray<Knob> knobs;
    juce::Label brand, subtitle;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(NoctraVoxAudioProcessorEditor)
};
