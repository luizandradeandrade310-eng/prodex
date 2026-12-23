#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
class PRODTUNEVIEditor final:public juce::AudioProcessorEditor,private juce::Timer{
public:explicit PRODTUNEVIEditor(PRODTUNEVIProcessor&);void paint(juce::Graphics&)override;void resized()override;
private:void timerCallback()override;PRODTUNEVIProcessor&proc;juce::ComboBox key,scale;juce::Slider speed,amount,mix,inputMeter,outputMeter;juce::ToggleButton autoKey{"AUTO KEY"};juce::TextButton bypass{"BYPASS"};juce::Label title,status,inLabel,outLabel;
JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PRODTUNEVIEditor)};