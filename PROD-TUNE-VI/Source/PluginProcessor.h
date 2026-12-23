#pragma once
#include <JuceHeader.h>
class PRODTUNEVIProcessor final : public juce::AudioProcessor {
public:
 PRODTUNEVIProcessor();
 void prepareToPlay(double,int) override; void releaseResources() override {}
 bool isBusesLayoutSupported(const BusesLayout&) const override;
 void processBlock(juce::AudioBuffer<float>&,juce::MidiBuffer&) override;
 juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override{return true;}
 const juce::String getName() const override{return "PROD TUNE VI";}
 bool acceptsMidi() const override{return false;} bool producesMidi() const override{return false;} bool isMidiEffect() const override{return false;}
 double getTailLengthSeconds() const override{return 0.0;} int getNumPrograms() override{return 1;} int getCurrentProgram() override{return 0;}
 void setCurrentProgram(int) override{} const juce::String getProgramName(int) override{return {};} void changeProgramName(int,const juce::String&) override{}
 void getStateInformation(juce::MemoryBlock&) override; void setStateInformation(const void*,int) override;
 juce::AudioProcessorValueTreeState state; std::atomic<float> detectedHz{0},detectedMidi{0},inputPeak{0},outputPeak{0};
 static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
private: double sampleRate=44100.0; juce::AudioBuffer<float> analysisBuffer; int analysisCountdown=0;
 float estimatePitch(const float*,int,double) const;
 JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(PRODTUNEVIProcessor)
};