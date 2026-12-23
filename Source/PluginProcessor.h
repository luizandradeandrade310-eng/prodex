#pragma once
#include <JuceHeader.h>
#include <array>

class NEXUSEQAudioProcessor : public juce::AudioProcessor
{
public:
    NEXUSEQAudioProcessor();
    ~NEXUSEQAudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "NEXUS EQ"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    juce::AudioProcessorValueTreeState parameters;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    struct Biquad
    {
        double b0=1.0, b1=0.0, b2=0.0, a1=0.0, a2=0.0;
        double z1=0.0, z2=0.0;
        void reset() noexcept { z1=z2=0.0; }
        float process(float x) noexcept
        {
            const double y = b0*x + z1;
            z1 = b1*x - a1*y + z2;
            z2 = b2*x - a2*y;
            return (float)y;
        }
    };

    struct BandState { Biquad left, right; };
    std::array<BandState, 8> bands;
    Biquad hpLeft, hpRight, lpLeft, lpRight;
    double currentSampleRate = 44100.0;

    static float getParam(juce::AudioProcessorValueTreeState&, const juce::String&);
    static void makePeak(Biquad&, double, double, double, double);
    static void makeShelf(Biquad&, double, double, double, double, bool);
    static void makeHighPass(Biquad&, double, double);
    static void makeLowPass(Biquad&, double, double);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(NEXUSEQAudioProcessor)
};
