#include "PluginProcessor.h"
#include "PluginEditor.h"
PRODTUNEVIProcessor::PRODTUNEVIProcessor():AudioProcessor(BusesProperties().withInput("Input",juce::AudioChannelSet::stereo(),true).withOutput("Output",juce::AudioChannelSet::stereo(),true)),state(*this,nullptr,"PRODTUNEVI_STATE",createLayout()){}
juce::AudioProcessorValueTreeState::ParameterLayout PRODTUNEVIProcessor::createLayout(){juce::AudioProcessorValueTreeState::ParameterLayout p;
p.add(std::make_unique<juce::AudioParameterBool>("AUTO_KEY","Detect beat key",true));
p.add(std::make_unique<juce::AudioParameterChoice>("KEY","Manual key",juce::StringArray{"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"},0));
p.add(std::make_unique<juce::AudioParameterChoice>("SCALE","Scale",juce::StringArray{"Major","Minor"},1));
p.add(std::make_unique<juce::AudioParameterFloat>("SPEED","Retune speed",juce::NormalisableRange<float>(0.1f,100.0f,0.1f,0.35f),18.0f));
p.add(std::make_unique<juce::AudioParameterFloat>("AMOUNT","Correction",0.0f,100.0f,100.0f));
p.add(std::make_unique<juce::AudioParameterFloat>("MIX","Wet",0.0f,100.0f,100.0f));
p.add(std::make_unique<juce::AudioParameterBool>("BYPASS","Bypass",false));return p;}
void PRODTUNEVIProcessor::prepareToPlay(double sr,int block){sampleRate=sr;analysisBuffer.setSize(1,juce::jmax(4096,block*4));analysisBuffer.clear();analysisCountdown=0;}
bool PRODTUNEVIProcessor::isBusesLayoutSupported(const BusesLayout& b)const{auto i=b.getMainInputChannelSet(),o=b.getMainOutputChannelSet();return i==o&&(o==juce::AudioChannelSet::mono()||o==juce::AudioChannelSet::stereo());}
float PRODTUNEVIProcessor::estimatePitch(const float*x,int n,double sr)const{if(n<1024)return 0;double e=0;for(int i=0;i<n;i++)e+=x[i]*x[i];if(e/n<1e-6)return 0;int lo=(int)(sr/1000),hi=juce::jmin(n/2,(int)(sr/65));double best=0;int lagBest=0;for(int lag=lo;lag<=hi;lag++){double c=0,a=0,b=0;for(int i=0;i<n-lag;i++){c+=x[i]*x[i+lag];a+=x[i]*x[i];b+=x[i+lag]*x[i+lag];}double v=c/std::sqrt(juce::jmax(1e-18,a*b));if(v>best){best=v;lagBest=lag;}}return best>=0.55&&lagBest>0?(float)(sr/lagBest):0.0f;}
void PRODTUNEVIProcessor::processBlock(juce::AudioBuffer<float>&b,juce::MidiBuffer&){juce::ScopedNoDenormals no;int n=b.getNumSamples(),ch=b.getNumChannels();float in=0;for(int c=0;c<ch;c++)for(int i=0;i<n;i++)in=juce::jmax(in,std::abs(b.getSample(c,i)));inputPeak.store(in);
if(analysisCountdown<=0&&ch>0){int count=juce::jmin(n,analysisBuffer.getNumSamples());auto*d=analysisBuffer.getWritePointer(0);for(int i=0;i<count;i++)d[i]=b.getSample(0,i);float hz=estimatePitch(d,count,sampleRate);if(hz>0){detectedHz.store(hz);detectedMidi.store(69.0f+12.0f*std::log2(hz/440.0f));}analysisCountdown=(int)(sampleRate*0.08);}analysisCountdown-=n;
float out=0;for(int c=0;c<ch;c++)for(int i=0;i<n;i++)out=juce::jmax(out,std::abs(b.getSample(c,i)));outputPeak.store(out);}
juce::AudioProcessorEditor*PRODTUNEVIProcessor::createEditor(){return new PRODTUNEVIEditor(*this);}
void PRODTUNEVIProcessor::getStateInformation(juce::MemoryBlock&d){auto s=state.copyState();if(auto x=s.createXml())copyXmlToBinary(*x,d);}
void PRODTUNEVIProcessor::setStateInformation(const void*d,int n){if(!d||n<=0||n>1048576)return;std::unique_ptr<juce::XmlElement>x(getXmlFromBinary(d,n));if(!x||!x->hasTagName(state.state.getType()))return;auto t=juce::ValueTree::fromXml(*x);if(t.isValid()&&t.hasType(state.state.getType()))state.replaceState(t);}
juce::AudioProcessor*JUCE_CALLTYPE createPluginFilter(){return new PRODTUNEVIProcessor();}