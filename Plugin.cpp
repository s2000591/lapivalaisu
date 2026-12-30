#include <juce_audio_utils/juce_audio_utils.h>
#include "Lapivalaisu.h"

class Processor final : public juce::AudioProcessor {
    using Layout=juce::AudioProcessorValueTreeState::ParameterLayout;
    static Layout layout() {
        Layout list;
        list.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"p0",1},juce::String::fromUTF8("Sample"),juce::StringArray{"Crystal","Ice","Water","Vapour"},0));
        list.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"p1",1},juce::String::fromUTF8("Temperature"),float(0),float(1),float(0.2)));
        list.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"p2",1},juce::String::fromUTF8("Brightness"),float(0),float(1),float(0.65)));
        list.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"p3",1},juce::String::fromUTF8("Memory"),float(0),float(1),float(0.6)));
        list.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"p4",1},juce::String::fromUTF8("Molecular echo"),float(0),float(1),float(0.3)));
        list.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"p5",1},juce::String::fromUTF8("Disorder"),float(0),float(1),float(0.05)));
        list.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"p6",1},juce::String::fromUTF8("Residual"),float(0),float(1),float(0)));
        list.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"p7",1},juce::String::fromUTF8("Space"),float(0),float(1),float(0.23)));
        list.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"p8",1},juce::String::fromUTF8("Period s"),float(0.04),float(3),float(0.42)));
        list.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"p9",1},juce::String::fromUTF8("Attack s"),float(0.001),float(10),float(0.15)));
        list.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"p10",1},juce::String::fromUTF8("Release s"),float(0.005),float(30),float(2)));
        list.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"p11",1},juce::String::fromUTF8("Offset Hz"),float(-100),float(100),float(0)));
        list.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"p12",1},juce::String::fromUTF8("Calibrate (rising edge)"),false));
        list.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID{"p13",1},juce::String::fromUTF8("Anneal (rising edge)"),false));
        list.add(std::make_unique<juce::AudioParameterChoice>(juce::ParameterID{"medium",1},"Material",
            juce::StringArray{"Use Sample","Mica","Aerogel","Permafrost","Ceramic","Ferrofluid","Opal","Glass","Fossil"},0));
        list.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"pressure",1},"Pressure",0.f,1.f,.4f));
        list.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"motion",1},"Motion",0.f,1.f,.5f));
        list.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID{"depth",1},"Depth",0.f,1.f,.55f));
        return list;
    }
    juce::AudioProcessorValueTreeState state{*this,nullptr,"Parameters",layout()};
    std::array<std::atomic<float>*,14> values{};
    std::atomic<float>* medium=state.getRawParameterValue("medium");
    std::atomic<float>* pressure=state.getRawParameterValue("pressure");
    std::atomic<float>* motion=state.getRawParameterValue("motion");
    std::atomic<float>* depth=state.getRawParameterValue("depth");
    lapi::Engine engine{48000};
    bool wasCal=false, wasReset=false;
    juce::Reverb room;
public:
    Processor(): AudioProcessor(BusesProperties()
            .withOutput("Out",juce::AudioChannelSet::stereo(),true)) {
        for(int i=0;i<int(values.size());++i) values[i]=state.getRawParameterValue(juce::String("p")+juce::String(i));
    }
    const juce::String getName() const override { return "Lapivalaisu"; }
    bool acceptsMidi() const override {return true;}
    bool producesMidi() const override {return false;}
    bool isMidiEffect() const override {return false;}
    double getTailLengthSeconds() const override {return 30.;}
    int getNumPrograms() override {return 1;}
    int getCurrentProgram() override {return 0;}
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override {return "Init";}
    void changeProgramName(int,const juce::String&) override {}
    bool hasEditor() const override {return true;}
    juce::AudioProcessorEditor* createEditor() override {return new juce::GenericAudioProcessorEditor(*this);}
    void getStateInformation(juce::MemoryBlock& b) override {
        if(auto xml=state.copyState().createXml()) copyXmlToBinary(*xml,b);
    }
    void setStateInformation(const void* data,int bytes) override {
        if(auto xml=getXmlFromBinary(data,bytes))
            if(xml->hasTagName("Parameters")) state.replaceState(juce::ValueTree::fromXml(*xml));
    }
    bool isBusesLayoutSupported(const BusesLayout& b) const override {
        return b.getMainOutputChannelSet()==juce::AudioChannelSet::stereo();
    }
    void prepareToPlay(double sr,int) override {
        engine=lapi::Engine(sr); room.setSampleRate(sr); room.reset(); wasCal=wasReset=false;
    }
    void releaseResources() override {}
    void processBlock(juce::AudioBuffer<float>& audio,juce::MidiBuffer& midi) override {
        juce::ScopedNoDenormals noDenormals;
        lapi::Params p; bool cal,resetMemory;
        p.sample = values[0]->load();
        p.temperature = values[1]->load();
        p.brightness = values[2]->load();
        p.memory = values[3]->load();
        p.echo = values[4]->load();
        p.disorder = values[5]->load();
        p.residual = values[6]->load();
        p.space = values[7]->load();
        p.period = values[8]->load();
        p.attack = values[9]->load();
        p.release = values[10]->load();
        p.offsetHz = values[11]->load();
        cal = values[12]->load();
        resetMemory = values[13]->load();
        p.medium=int(medium->load());
        p.pressure=pressure->load();p.motion=motion->load();p.depth=depth->load();
        engine.setParams(p);
        if(resetMemory && !wasReset) engine.anneal();
        if(cal && !wasCal) engine.calibrate();
        wasReset=resetMemory; wasCal=cal;
        juce::Reverb::Parameters rp;
        rp.roomSize=.84f; rp.damping=.55f; rp.wetLevel=.24f*p.space; rp.dryLevel=.5f-.15f*p.space;
        room.setParameters(rp);
        auto* l=audio.getWritePointer(0);
        auto* r=audio.getWritePointer(1);
        int start=0;
        auto render=[&](int end) {
            engine.render(l+start,r+start,end-start);
            room.processStereo(l+start,r+start,end-start);
            start=end;
        };
        for(auto event:midi) {
            if(event.numBytes>3) continue;
            render(std::clamp(event.samplePosition,start,audio.getNumSamples()));
            auto m=event.getMessage();
            if(m.isNoteOn()) engine.noteOn(m.getNoteNumber(),m.getFloatVelocity());
            if(m.isNoteOff()) engine.noteOff(m.getNoteNumber());
            if(m.isAllNotesOff() || m.isAllSoundOff()) {
                for(int k=0;k<128;k++) engine.noteOff(k);
                if(m.isAllSoundOff()) {engine.panic(); room.reset();}
            }
        }
        render(audio.getNumSamples());
        midi.clear();
    }
};
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Processor(); }
