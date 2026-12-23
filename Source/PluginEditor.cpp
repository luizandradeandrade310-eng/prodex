#include "PluginEditor.h"

namespace
{
juce::String keyFor(int i, const juce::String& s) { return "B"+juce::String(i+1)+"_"+s; }
void styleSlider(juce::Slider& s, const juce::String& suffix)
{
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle(juce::Slider::TextBoxBelow,false,68,18);
    s.setTextValueSuffix(suffix);
    s.setColour(juce::Slider::rotarySliderFillColourId,juce::Colour(0xff56d6c9));
    s.setColour(juce::Slider::thumbColourId,juce::Colour(0xfff4f7fb));
    s.setColour(juce::Slider::textBoxTextColourId,juce::Colour(0xffe8edf5));
    s.setColour(juce::Slider::textBoxBackgroundColourId,juce::Colour(0xff202938));
    s.setColour(juce::Slider::textBoxOutlineColourId,juce::Colours::transparentBlack);
}
}

NEXUSEQAudioProcessorEditor::NEXUSEQAudioProcessorEditor(NEXUSEQAudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p), curve(p)
{
    setSize(1060,690);
    title.setText("NEXUS EQ",juce::dontSendNotification);
    title.setFont(juce::Font(juce::FontOptions(28.0f).withStyle("Bold")));
    title.setColour(juce::Label::textColourId,juce::Colour(0xfff4f7fb));
    addAndMakeVisible(title);
    subtitle.setText("8-BAND PARAMETRIC EQUALIZER  •  STEREO",juce::dontSendNotification);
    subtitle.setFont(juce::Font(juce::FontOptions(11.0f)));
    subtitle.setColour(juce::Label::textColourId,juce::Colour(0xff8996a8));
    addAndMakeVisible(subtitle);
    addAndMakeVisible(curve);

    for (int i=0;i<8;++i) {
        const auto k=keyFor(i,"");
        enabled[(size_t)i]=std::make_unique<juce::ToggleButton>("B"+juce::String(i+1));
        enabled[(size_t)i]->setColour(juce::ToggleButton::textColourId,juce::Colour(0xffe8edf5));
        addAndMakeVisible(*enabled[(size_t)i]);
        buttonAttachments[(size_t)i]=std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(p.parameters,k+"ON",*enabled[(size_t)i]);

        frequency[(size_t)i]=std::make_unique<juce::Slider>(); styleSlider(*frequency[(size_t)i]," Hz");
        addAndMakeVisible(*frequency[(size_t)i]);
        sliderAttachments[(size_t)i*3]=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(p.parameters,k+"FREQ",*frequency[(size_t)i]);

        gain[(size_t)i]=std::make_unique<juce::Slider>(); styleSlider(*gain[(size_t)i]," dB");
        addAndMakeVisible(*gain[(size_t)i]);
        sliderAttachments[(size_t)i*3+1]=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(p.parameters,k+"GAIN",*gain[(size_t)i]);

        q[(size_t)i]=std::make_unique<juce::Slider>(); styleSlider(*q[(size_t)i]," Q");
        addAndMakeVisible(*q[(size_t)i]);
        sliderAttachments[(size_t)i*3+2]=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(p.parameters,k+"Q",*q[(size_t)i]);

        type[(size_t)i]=std::make_unique<juce::ComboBox>();
        type[(size_t)i]->addItem("Bell",1); type[(size_t)i]->addItem("Low Shelf",2); type[(size_t)i]->addItem("High Shelf",3);
        type[(size_t)i]->setColour(juce::ComboBox::backgroundColourId,juce::Colour(0xff202938));
        type[(size_t)i]->setColour(juce::ComboBox::textColourId,juce::Colour(0xffe8edf5));
        addAndMakeVisible(*type[(size_t)i]);
        comboAttachments[(size_t)i]=std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(p.parameters,k+"TYPE",*type[(size_t)i]);
    }

    styleSlider(output," dB"); addAndMakeVisible(output);
    outputAttachment=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(p.parameters,"OUTPUT",output);

    hpOn.setButtonText("HP"); lpOn.setButtonText("LP");
    addAndMakeVisible(hpOn); addAndMakeVisible(lpOn);
    hpOnAttachment=std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(p.parameters,"HP_ON",hpOn);
    lpOnAttachment=std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(p.parameters,"LP_ON",lpOn);
    styleSlider(hpFreq," Hz"); styleSlider(lpFreq," Hz");
    addAndMakeVisible(hpFreq); addAndMakeVisible(lpFreq);
    hpFreqAttachment=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(p.parameters,"HP_FREQ",hpFreq);
    lpFreqAttachment=std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(p.parameters,"LP_FREQ",lpFreq);
}

void NEXUSEQAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff111722));
    g.setColour(juce::Colour(0xff202b3a)); g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(8),12.0f,1.0f);
    g.setColour(juce::Colour(0xff56d6c9)); g.fillRoundedRectangle(20.0f,22.0f,4.0f,34.0f,2.0f);
    g.setColour(juce::Colour(0xff8996a8)); g.setFont(11.0f);
    g.drawText("BAND CONTROLS",24,430,200,18,juce::Justification::left);
    g.drawText("OUTPUT",875,430,90,18,juce::Justification::centred);
    g.drawText("FILTERS",24,615,100,18,juce::Justification::left);
}
void NEXUSEQAudioProcessorEditor::resized()
{
    title.setBounds(34,18,260,42); subtitle.setBounds(36,57,350,20);
    curve.setBounds(24,92,1012,320);
    const int startX=22, totalW=1016, cell=totalW/8, top=452;
    for (int i=0;i<8;++i) {
        const int x=startX+i*cell;
        enabled[(size_t)i]->setBounds(x+4,top,cell-8,24);
        type[(size_t)i]->setBounds(x+4,top+28,cell-8,24);
        frequency[(size_t)i]->setBounds(x+2,top+52,cell-4,94);
        gain[(size_t)i]->setBounds(x+2,top+145,cell-4,94);
        q[(size_t)i]->setBounds(x+2,top+238,cell-4,94);
    }
    hpOn.setBounds(26,637,48,24); hpFreq.setBounds(76,620,120,68);
    lpOn.setBounds(215,637,48,24); lpFreq.setBounds(265,620,120,68);
    output.setBounds(875,452,130,150);
}

void NEXUSEQAudioProcessorEditor::CurveView::paint(juce::Graphics& g)
{
    auto r=getLocalBounds().toFloat();
    g.setColour(juce::Colour(0xff182230)); g.fillRoundedRectangle(r,9.0f);
    g.setColour(juce::Colour(0xff2c394a));
    for(int i=0;i<=10;++i) {
        const float x=r.getX()+r.getWidth()*i/10.0f;
        g.drawVerticalLine((int)x,r.getY(),r.getBottom());
    }
    for(int i=0;i<=6;++i) {
        const float y=r.getY()+r.getHeight()*i/6.0f;
        g.drawHorizontalLine((int)y,r.getX(),r.getRight());
    }
    g.setColour(juce::Colour(0xff718096)); g.setFont(10.0f);
    const juce::String labels[]={"20","50","100","200","500","1k","2k","5k","10k","20k"};
    for(int i=0;i<10;++i) g.drawText(labels[i],(int)(r.getX()+r.getWidth()*i/10.0f), (int)r.getBottom()-17,38,14,juce::Justification::left);
    const float mid=r.getCentreY();
    g.setColour(juce::Colour(0xff718096).withAlpha(0.55f));
    g.drawHorizontalLine((int)mid,r.getX(),r.getRight());
    juce::Path path;
    for(int x=0;x<500;++x) {
        const double norm=(double)x/499.0;
        double db=0.0;
        const double freq=20.0*std::pow(1000.0,norm);
        for(int b=0;b<8;++b) {
            const auto prefix="B"+juce::String(b+1)+"_";
            if(processor.parameters.getRawParameterValue(prefix+"ON")->load()<0.5f) continue;
            const double f=processor.parameters.getRawParameterValue(prefix+"FREQ")->load();
            const double gain=processor.parameters.getRawParameterValue(prefix+"GAIN")->load();
            const double q=processor.parameters.getRawParameterValue(prefix+"Q")->load();
            const double oct=std::log2(freq/f);
            db += gain/(1.0+std::pow(2.0*oct*q,2.0));
        }
        const float y=juce::jlimit(r.getY()+8.0f,r.getBottom()-22.0f,mid-(float)(db/36.0*r.getHeight()));
        const float px=r.getX()+(float)norm*r.getWidth();
        if(x==0) path.startNewSubPath(px,y); else path.lineTo(px,y);
    }
    g.setColour(juce::Colour(0xff56d6c9)); g.strokePath(path,juce::PathStrokeType(2.4f));
}
