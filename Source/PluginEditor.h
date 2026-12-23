#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class NEXUSEQAudioProcessorEditor : public juce::AudioProcessorEditor
{
public:
    explicit NEXUSEQAudioProcessorEditor(NEXUSEQAudioProcessor&);
    ~NEXUSEQAudioProcessorEditor() override = default;
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    class CurveView : public juce::Component
    {
    public:
        explicit CurveView(NEXUSEQAudioProcessor& p) : processor(p) {}
        void paint(juce::Graphics&) override;
    private:
        NEXUSEQAudioProcessor& processor;
    };

    NEXUSEQAudioProcessor& audioProcessor;
    CurveView curve;
    std::array<std::unique_ptr<juce::Slider>, 8> frequency, gain, q;
    std::array<std::unique_ptr<juce::ComboBox>, 8> type;
    std::array<std::unique_ptr<juce::ToggleButton>, 8> enabled;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, 24> sliderAttachments;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>, 8> comboAttachments;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>, 8> buttonAttachments;
    juce::Label title, subtitle;
    juce::Slider output;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> outputAttachment;
    juce::ToggleButton hpOn, lpOn;
    juce::Slider hpFreq, lpFreq;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> hpOnAttachment, lpOnAttachment;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> hpFreqAttachment, lpFreqAttachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(NEXUSEQAudioProcessorEditor)
};
