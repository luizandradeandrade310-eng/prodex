#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
juce::String bandKey(int index, const juce::String& suffix)
{
    return "B" + juce::String(index + 1) + "_" + suffix;
}
}

NEXUSEQAudioProcessor::NEXUSEQAudioProcessor()
    : AudioProcessor(BusesProperties().withInput("Input", juce::AudioChannelSet::stereo(), true)
                                      .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "NEXUS_STATE", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout NEXUSEQAudioProcessor::createParameterLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (int i = 0; i < 8; ++i)
    {
        const auto prefix = "B" + juce::String(i + 1) + "_";
        layout.add(std::make_unique<juce::AudioParameterBool>(prefix + "ON", "Band " + juce::String(i + 1) + " On", i < 4));
        layout.add(std::make_unique<juce::AudioParameterFloat>(prefix + "FREQ", "Band " + juce::String(i + 1) + " Frequency",
            juce::NormalisableRange<float>(20.0f, 20000.0f, 1.0f, 0.25f), juce::jlimit(20.0f, 20000.0f, 80.0f * std::pow(2.0f, (float)i * 1.1f))));
        layout.add(std::make_unique<juce::AudioParameterFloat>(prefix + "GAIN", "Band " + juce::String(i + 1) + " Gain",
            juce::NormalisableRange<float>(-18.0f, 18.0f, 0.01f), 0.0f));
        layout.add(std::make_unique<juce::AudioParameterFloat>(prefix + "Q", "Band " + juce::String(i + 1) + " Q",
            juce::NormalisableRange<float>(0.1f, 10.0f, 0.01f, 0.5f), 0.707f));
        juce::StringArray types { "Bell", "Low Shelf", "High Shelf" };
        layout.add(std::make_unique<juce::AudioParameterChoice>(prefix + "TYPE", "Band " + juce::String(i + 1) + " Type", types, 0));
    }
    layout.add(std::make_unique<juce::AudioParameterBool>("HP_ON", "High Pass On", false));
    layout.add(std::make_unique<juce::AudioParameterFloat>("HP_FREQ", "High Pass Frequency",
        juce::NormalisableRange<float>(20.0f, 1000.0f, 1.0f, 0.35f), 25.0f));
    layout.add(std::make_unique<juce::AudioParameterBool>("LP_ON", "Low Pass On", false));
    layout.add(std::make_unique<juce::AudioParameterFloat>("LP_FREQ", "Low Pass Frequency",
        juce::NormalisableRange<float>(1000.0f, 20000.0f, 1.0f, 0.35f), 19000.0f));
    layout.add(std::make_unique<juce::AudioParameterFloat>("OUTPUT", "Output", juce::NormalisableRange<float>(-18.0f, 18.0f, 0.01f), 0.0f));
    return layout;
}

float NEXUSEQAudioProcessor::getParam(juce::AudioProcessorValueTreeState& state, const juce::String& id)
{
    if (auto* p = state.getRawParameterValue(id)) return p->load();
    return 0.0f;
}

void NEXUSEQAudioProcessor::makePeak(Biquad& f, double sr, double freq, double gain, double q)
{
    const double A = std::pow(10.0, gain / 40.0);
    const double w = juce::MathConstants<double>::twoPi * juce::jlimit(10.0, sr * 0.45, freq) / sr;
    const double alpha = std::sin(w) / (2.0 * juce::jmax(0.1, q));
    const double c = std::cos(w), a0 = 1.0 + alpha / A;
    f.b0 = (1.0 + alpha * A) / a0; f.b1 = (-2.0 * c) / a0; f.b2 = (1.0 - alpha * A) / a0;
    f.a1 = (-2.0 * c) / a0; f.a2 = (1.0 - alpha / A) / a0;
}
void NEXUSEQAudioProcessor::makeShelf(Biquad& f, double sr, double freq, double gain, double q, bool high)
{
    const double A = std::pow(10.0, gain / 40.0);
    const double w = juce::MathConstants<double>::twoPi * juce::jlimit(10.0, sr * 0.45, freq) / sr;
    const double c=std::cos(w), s=std::sin(w), alpha=s/(2.0*juce::jmax(0.1,q)), beta=2.0*std::sqrt(A)*alpha;
    double b0,b1,b2,a0,a1,a2;
    if (!high) {
        b0=A*((A+1)-(A-1)*c+beta); b1=2*A*((A-1)-(A+1)*c); b2=A*((A+1)-(A-1)*c-beta);
        a0=(A+1)+(A-1)*c+beta; a1=-2*((A-1)+(A+1)*c); a2=(A+1)+(A-1)*c-beta;
    } else {
        b0=A*((A+1)+(A-1)*c+beta); b1=-2*A*((A-1)+(A+1)*c); b2=A*((A+1)+(A-1)*c-beta);
        a0=(A+1)-(A-1)*c+beta; a1=2*((A-1)-(A+1)*c); a2=(A+1)-(A-1)*c-beta;
    }
    f.b0=b0/a0; f.b1=b1/a0; f.b2=b2/a0; f.a1=a1/a0; f.a2=a2/a0;
}
void NEXUSEQAudioProcessor::makeHighPass(Biquad& f, double sr, double freq)
{
    const double w=juce::MathConstants<double>::twoPi*juce::jlimit(10.0,sr*0.45,freq)/sr, c=std::cos(w), s=std::sin(w), a=s/(2.0*0.70710678), a0=1+a;
    f.b0=((1+c)/2)/a0; f.b1=-(1+c)/a0; f.b2=((1+c)/2)/a0; f.a1=(-2*c)/a0; f.a2=(1-a)/a0;
}
void NEXUSEQAudioProcessor::makeLowPass(Biquad& f, double sr, double freq)
{
    const double w=juce::MathConstants<double>::twoPi*juce::jlimit(10.0,sr*0.45,freq)/sr, c=std::cos(w), s=std::sin(w), a=s/(2.0*0.70710678), a0=1+a;
    f.b0=((1-c)/2)/a0; f.b1=(1-c)/a0; f.b2=((1-c)/2)/a0; f.a1=(-2*c)/a0; f.a2=(1-a)/a0;
}

void NEXUSEQAudioProcessor::prepareToPlay(double sampleRate, int)
{
    currentSampleRate = sampleRate;
    for (auto& b : bands) { b.left.reset(); b.right.reset(); }
    hpLeft.reset(); hpRight.reset(); lpLeft.reset(); lpRight.reset();
}

bool NEXUSEQAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();
    return in == out && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

void NEXUSEQAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int channels = juce::jmin(2, getTotalNumInputChannels());
    const int samples = buffer.getNumSamples();

    for (int ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear(ch, 0, samples);

    if (getParam(parameters, "HP_ON") > 0.5f) {
        makeHighPass(hpLeft,currentSampleRate,getParam(parameters,"HP_FREQ"));
        makeHighPass(hpRight,currentSampleRate,getParam(parameters,"HP_FREQ"));
    }
    if (getParam(parameters, "LP_ON") > 0.5f) {
        makeLowPass(lpLeft,currentSampleRate,getParam(parameters,"LP_FREQ"));
        makeLowPass(lpRight,currentSampleRate,getParam(parameters,"LP_FREQ"));
    }

    for (int i=0;i<8;++i) {
        const auto key="B"+juce::String(i+1)+"_";
        if (getParam(parameters,key+"ON") < 0.5f) continue;
        const float freq=getParam(parameters,key+"FREQ"), gain=getParam(parameters,key+"GAIN"), q=getParam(parameters,key+"Q");
        const int type=(int)getParam(parameters,key+"TYPE");
        for (int ch=0;ch<channels;++ch) {
            auto& f=(ch==0 ? bands[(size_t)i].left : bands[(size_t)i].right);
            if (type==1) makeShelf(f,currentSampleRate,freq,gain,q,false);
            else if (type==2) makeShelf(f,currentSampleRate,freq,gain,q,true);
            else makePeak(f,currentSampleRate,freq,gain,q);
        }
    }

    const float outputGain=juce::Decibels::decibelsToGain(getParam(parameters,"OUTPUT"));
    for (int ch=0;ch<channels;++ch) {
        auto* data=buffer.getWritePointer(ch);
        auto& hp=(ch==0?hpLeft:hpRight); auto& lp=(ch==0?lpLeft:lpRight);
        for (int n=0;n<samples;++n) {
            float x=data[n];
            if (getParam(parameters,"HP_ON")>0.5f) x=hp.process(x);
            for (int b=0;b<8;++b)
                if (getParam(parameters,"B"+juce::String(b+1)+"_ON")>0.5f)
                    x=(ch==0?bands[(size_t)b].left:bands[(size_t)b].right).process(x);
            if (getParam(parameters,"LP_ON")>0.5f) x=lp.process(x);
            data[n]=x*outputGain;
        }
    }
}

juce::AudioProcessorEditor* NEXUSEQAudioProcessor::createEditor() { return new NEXUSEQAudioProcessorEditor(*this); }

void NEXUSEQAudioProcessor::getStateInformation(juce::MemoryBlock& dest)
{
    auto state=parameters.copyState(); std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml,dest);
}
void NEXUSEQAudioProcessor::setStateInformation(const void* data, int size)
{
    // Hosts may provide empty, truncated, or outdated state chunks. Never pass
    // an unvalidated tree into APVTS: a malformed tree can make the wrapper fail
    // while the plugin is being instantiated.
    if (data == nullptr || size <= 0)
        return;

    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, size));
    if (xml == nullptr || !xml->hasTagName(parameters.state.getType().toString()))
        return;

    auto incoming = juce::ValueTree::fromXml(*xml);
    if (!incoming.isValid() || incoming.getType() != parameters.state.getType())
        return;

    // Validate every serialized parameter before replacing the live state.
    // Unknown IDs and non-finite values are rejected; missing parameters are
    // allowed so older presets can still load with defaults for new controls.
    for (int i = 0; i < incoming.getNumChildren(); ++i)
    {
        const auto child = incoming.getChild(i);
        if (!child.isValid() || child.getType() != juce::Identifier("PARAM"))
            return;

        const auto id = child.getProperty("id").toString();
        if (id.isEmpty() || parameters.getParameter(id) == nullptr)
            return;

        const auto value = child.getProperty("value");
        if (!value.isVoid())
        {
            const auto numericValue = value.toString().getDoubleValue();
            if (!std::isfinite(numericValue))
                return;
        }
    }

    parameters.replaceState(incoming);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new NEXUSEQAudioProcessor(); }
