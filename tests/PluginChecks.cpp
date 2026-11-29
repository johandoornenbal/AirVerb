#include <juce_audio_utils/juce_audio_utils.h>
#include "../Source/VerbControls.h"
#include "../Source/kRockstar2Engine.h"
#include "../Source/kRockstarEngine.h"
#include "../Source/kCyberCityEngine.h"
#include "../Source/VerbThicEngine.h"
#include "../Source/kWoodRoomEngine.h"
#include "../Source/MV2Engine.h"
#include "../Source/VerbSevensEngine.h"
#include "../Source/kStationEngine.h"
#include "../Source/kGuitarHall2Engine.h"
#include "../Source/kCathedral5Engine.h"
#include "../Source/kBeyondEngine.h"
#include "../Source/kPlate140Engine.h"
#include "../Source/kPlate240Engine.h"
#include "../Source/EchojamEngine.h"
#include "../Source/ClearCoatEngine.h"
#include "../Source/WoodenChestEngine.h"
#include "../Source/Srsly3Engine.h"

#include "../Source/OutputMeter.h"
#include "../Source/MeterBallistics.h"
#include <iostream>
#include <stdexcept>
void require(bool ok,const char* message) { if(!ok) throw std::runtime_error(message); }
juce::RangedAudioParameter& parameter(juce::AudioProcessor& p,const juce::String& id) {
    for(auto* v:p.getParameters()) if(auto* r=dynamic_cast<juce::RangedAudioParameter*>(v);r && r->paramID==id) return *r;
    throw std::runtime_error("Missing parameter "+id.toStdString());
}
void select(juce::AudioProcessor& p,int model) { parameter(p,"model").setValueNotifyingHost(parameter(p,"model").convertTo0to1(static_cast<float>(model))); }
template<class Engine,class T> void compare(juce::AudioProcessor& p,int model,double rate,bool widthOn=false,bool reverbOn=true) {
    parameter(p,"srsly3Enabled").setValueNotifyingHost(widthOn?1.f:0.f);
    parameter(p,"reverbEnabled").setValueNotifyingHost(reverbOn?1.f:0.f);
    select(p,model);
    p.setProcessingPrecision(std::is_same_v<T,float>?juce::AudioProcessor::singlePrecision:juce::AudioProcessor::doublePrecision);
    p.setRateAndBufferSizeDetails(rate,513); p.prepareToPlay(rate,513);
    auto referenceInstance=std::make_unique<Engine>(); auto& reference=*referenceInstance; reference.reset(rate);
    for(int i=0;i<controls::count(model);++i) {
        const auto value=model==controls::verbSevens?0.f:static_cast<float>((i*3+4)%11)*.1f;
        parameter(p,controls::id(model,i)).setValueNotifyingHost(value); reference.setParameter(i,parameter(p,controls::id(model,i)).getValue());
    }
    auto width=std::make_unique<Srsly3Engine>(); width->reset(rate);
    for(int i=0;i<6;++i) { const float value=static_cast<float>(i+2)/9.f;
        parameter(p,controls::widthId(i)).setValueNotifyingHost(value); width->setParameter(i,value); }
    juce::MidiBuffer midi;
    for(int block=0;block<20;++block) {
        const auto n=std::array<int,4>{1,37,257,513}[static_cast<size_t>(block%4)];
        juce::AudioBuffer<T> b(2,n),expected(2,n);
        for(int c=0;c<2;++c) for(int i=0;i<n;++i) {
            const auto value=static_cast<T>(.3*std::sin((block*513+i)*.05*(c+1)));
            b.setSample(c,i,value); expected.setSample(c,i,value);
        }
        p.processBlock(b,midi);
        T* ptr[]{expected.getWritePointer(0),expected.getWritePointer(1)};
        for(int offset=0;offset<n;offset+=256) {
            const int count=std::min(256,n-offset); T* data[]{ptr[0]+offset,ptr[1]+offset};
            if(reverbOn) {
                if constexpr(std::is_same_v<T,float>) reference.processReplacing(data,data,count);
                else reference.processDoubleReplacing(data,data,count);
            }
            if(widthOn) {
                if constexpr(std::is_same_v<T,float>) width->processReplacing(data,data,count);
                else width->processDoubleReplacing(data,data,count);
            }
        }
        for(int c=0;c<2;++c) for(int i=0;i<n;++i)
            require(std::isfinite(b.getSample(c,i)) && b.getSample(c,i)==expected.getSample(c,i),"Wrapper altered engine output at unity trims");
    }
    require(p.getLatencySamples()==controls::latency(model),"Wrong host latency"); p.releaseResources();
}
template<class T> void feedbackCheck(juce::AudioProcessor& p) {
    constexpr auto model=controls::verbSevens;
    select(p,model);
    auto& feedback=parameter(p,controls::id(model,0));
    feedback.setValueNotifyingHost(1.f);
    parameter(p,"reverbEnabled").setValueNotifyingHost(1.f);
    parameter(p,"srsly3Enabled").setValueNotifyingHost(0.f);
    p.setProcessingPrecision(std::is_same_v<T,float>?juce::AudioProcessor::singlePrecision:juce::AudioProcessor::doublePrecision);
    p.prepareToPlay(48000.,513);
    auto expected=std::make_unique<VerbSevensEngine>();
    auto dryLoop=std::make_unique<VerbSevensEngine>();
    expected->reset(48000.); dryLoop->reset(48000.);
    double previousL=0.,previousR=0.,difference=0.;
    juce::MidiBuffer midi;
    int sample=0;
    for(int block=0;block<200;++block) {
        const int n=block%2==0?513:37;
        juce::AudioBuffer<T> audio(2,n);
        for(int i=0;i<n;++i,++sample) {
            const T inputL=sample<6000?static_cast<T>(.6*std::sin(.04*sample)):T{};
            const T inputR=sample<6000?static_cast<T>(.3*std::sin(.07*sample)):T{};
            audio.setSample(0,i,inputL); audio.setSample(1,i,inputR);
        }
        auto input=audio;
        p.processBlock(audio,midi);
        for(int i=0;i<n;++i) {
            T plainL=input.getSample(0,i),plainR=input.getSample(1,i);
            T left=static_cast<T>(plainL+previousL),right=static_cast<T>(plainR+previousR);
            T* wet[]{&left,&right};
            T* plain[]{&plainL,&plainR};
            if constexpr(std::is_same_v<T,float>) {
                expected->processReplacing(wet,wet,1);
                dryLoop->processReplacing(plain,plain,1);
            } else {
                expected->processDoubleReplacing(wet,wet,1);
                dryLoop->processDoubleReplacing(plain,plain,1);
            }
            require(std::isfinite(left) && std::isfinite(right),"VerbSevens feedback became non-finite");
            require(left==audio.getSample(0,i) && right==audio.getSample(1,i),"VerbSevens feedback did not return the previous stereo output");
            previousL=std::clamp(static_cast<double>(left),-1.,1.);
            previousR=std::clamp(static_cast<double>(right),-1.,1.);
            difference=std::max(difference,std::abs(static_cast<double>(left)-plainL));
        }
    }
    require(difference>1.e-5,"VerbSevens feedback did not change the signal");
    p.releaseResources();
    feedback.setValueNotifyingHost(0.f);
}
struct HostObserver:juce::AudioProcessorParameter::Listener {
    int values=0,begins=0,ends=0;
    void parameterValueChanged(int,float) override { ++values; }
    void parameterGestureChanged(int,bool start) override { start?++begins:++ends; }
};
struct UI {
    std::unique_ptr<juce::AudioProcessorEditor> editor;
    explicit UI(juce::AudioProcessor& p):editor(p.createEditor()) {}
    juce::Component& panel() { return *editor->getChildComponent(0); }
    juce::Component& component(const char* id) {
        for(auto* c:panel().getChildren()) if(c->getComponentID()==id) return *c;
        throw std::runtime_error("Missing UI component");
    }
    juce::Slider& slider(const juce::String& name) {
        for(auto* c:panel().getChildren()) if(auto* v=dynamic_cast<juce::Slider*>(c);v && v->getName()==name) return *v;
        throw std::runtime_error("Missing slider "+name.toStdString());
    }
    juce::ComboBox& selector() {
        for(auto* c:panel().getChildren()) if(auto* v=dynamic_cast<juce::ComboBox*>(c);v && v->getName()=="Reverb model") return *v;
        throw std::runtime_error("Missing selector");
    }
    juce::ToggleButton& link() {
        for(auto* c:panel().getChildren()) if(auto* v=dynamic_cast<juce::ToggleButton*>(c)) return *v;
        throw std::runtime_error("Missing link");
    }
    void selectModel(int model) { selector().setSelectedId(model+1,juce::sendNotificationSync); }
    void preview(int model,int size) {
        juce::Image image(juce::Image::ARGB,editor->getWidth(),editor->getHeight(),true);
        juce::Graphics g(image); editor->paintEntireComponent(g,true);
        auto name="ui-"+controls::modelName(model)+"-"+juce::String(size)+".png";
        auto out=juce::File::getCurrentWorkingDirectory().getChildFile(name).createOutputStream();
        require(out!=nullptr,"Cannot create preview"); out->setPosition(0); out->truncate();
        require(juce::PNGImageFormat().writeImageToStream(image,*out),"Preview rendering failed");
    }
};
bool close(double a,double b) { return std::abs(a-b)<1.e-5; }
template<class Engine> void defaultOutput(double** data) {
    auto engine=std::make_unique<Engine>(); engine->reset(48000);
    engine->processDoubleReplacing(data,data,256);
}
void trimChecks() {
    std::unique_ptr<juce::AudioProcessor> p(createPluginFilter()); UI ui(*p);
    for(int model=0;model<controls::modelCount;++model) {
        ui.selectModel(model);
        auto& input=ui.slider("Input trim"); auto& output=ui.slider("Output trim");
        require(close(input.getValue(),0) && close(output.getValue(),0) && !ui.link().getToggleState(),"Trim/link defaults wrong");
        ui.link().setToggleState(true,juce::sendNotificationSync);
        HostObserver a,b;
        auto& in=parameter(*p,controls::inputId(model)); auto& out=parameter(*p,controls::outputId(model));
        in.addListener(&a); out.addListener(&b);
        input.setValue(6,juce::sendNotificationSync);
        in.removeListener(&a); out.removeListener(&b);
        require(close(output.getValue(),-6),"Link failed to compensate in dB");
        require(a.values && b.values && a.begins==1 && a.ends==1 && b.begins==1 && b.ends==1,"Host gestures unbalanced");
        output.setValue(22,juce::sendNotificationSync);
        input.setValue(-10,juce::sendNotificationSync); require(close(output.getValue(),24),"Link failed to clamp");
        input.setValue(6,juce::sendNotificationSync); require(close(output.getValue(),22),"Clamping lost reference");
        in.setValueNotifyingHost(in.convertTo0to1(3));
        require(close(output.getValue(),22),"Automation caused extra compensation");
        input.setValue(input.getValueFromText("5 dB"),juce::sendNotificationSync);
        require(close(output.getValue(),20),"Typed trim after automation used stale reference");
        ui.link().setToggleState(false,juce::sendNotificationSync);
        input.setValue(0,juce::sendNotificationSync); output.setValue(0,juce::sendNotificationSync);
        // A known output trim must be applied exactly once after the original reverb.
        out.setValueNotifyingHost(out.convertTo0to1(-6));
        p->setProcessingPrecision(juce::AudioProcessor::doublePrecision); p->prepareToPlay(48000,256);
        juce::AudioBuffer<double> audio(2,256),expected(2,256); juce::MidiBuffer midi;
        for(int i=0;i<256;++i) for(int c=0;c<2;++c) audio.setSample(c,i,.1*std::sin(i*.05*(c+1)));
        expected.makeCopyOf(audio); double* ptr[]{expected.getWritePointer(0),expected.getWritePointer(1)};
        switch(model) {
            case 0: defaultOutput<kRockstar2Engine>(ptr); break;
            case 1: defaultOutput<kRockstarEngine>(ptr); break;
            case 2: defaultOutput<kCyberCityEngine>(ptr); break;
            case 3: defaultOutput<VerbThicEngine>(ptr); break;
            case 4: defaultOutput<kWoodRoomEngine>(ptr); break;
            case 5: defaultOutput<MV2Engine>(ptr); break;
            case 6: defaultOutput<VerbSevensEngine>(ptr); break;
            case 7: defaultOutput<kStationEngine>(ptr); break;
            case 8: defaultOutput<kGuitarHall2Engine>(ptr); break;
            case 9: defaultOutput<kCathedral5Engine>(ptr); break;
            case 10: defaultOutput<kBeyondEngine>(ptr); break;
            case 11: defaultOutput<kPlate140Engine>(ptr); break;
            case 12: defaultOutput<kPlate240Engine>(ptr); break;
            case 13: defaultOutput<EchojamEngine>(ptr); break;
            case 14: defaultOutput<ClearCoatEngine>(ptr); break;
            case controls::woodenChest: defaultOutput<WoodenChestEngine>(ptr); break;
        }
        p->processBlock(audio,midi);
        for(int c=0;c<2;++c) for(int i=0;i<256;++i) require(std::abs(audio.getSample(c,i)-expected.getSample(c,i)*std::pow(10.,-6./20.))<1.e-12,"Output trim applied incorrectly");
        p->releaseResources(); out.setValueNotifyingHost(out.getDefaultValue());
    }
}
template<class T> void bypassChecks(juce::AudioProcessor& p,int model,double rate) {
    select(p,model); p.prepareToPlay(rate,37);
    std::array<std::array<T,2>,2> history{};
    juce::AudioBuffer<T> b(2,37); juce::MidiBuffer midi;
    for(int block=0;block<4;++block) {
        const auto frames=block%3==0?1:block%3==1?2:37; b.setSize(2,frames);
        for(int c=0;c<2;++c) for(int i=0;i<frames;++i) b.setSample(c,i,static_cast<T>((block*37+i+1)*.001*(c+1)));
        juce::AudioBuffer<T> dry; dry.makeCopyOf(b); p.processBlockBypassed(b,midi);
        const auto delay=controls::latency(model);
        for(int i=0;i<frames;++i) {
            for(int c=0;c<2;++c) require(b.getSample(c,i)==(delay?history[static_cast<size_t>(delay-1)][static_cast<size_t>(c)]:dry.getSample(c,i)),"Host bypass latency is wrong");
            history[1]=history[0]; history[0]={dry.getSample(0,i),dry.getSample(1,i)};
        }
    }
    p.releaseResources();
}
void meterChecks() {
    MeterBallistics meter;
    require(meter.advance(1.f,1./60)<-40,"Meter attack jumps");
    for(int i=0;i<90;++i) meter.advance(.5f,1./60);
    require(std::abs(meter.getLevelDb()+6.0206f)<.05f,"Meter calibration wrong");
    for(int i=0;i<360;++i) meter.advance(0,1./60);
    require(meter.getLevelDb()<=-60,"Meter never rests");
    MeterBallistics a,b;
    for(int i=0;i<60;++i) a.advance(.5f,1./60);
    for(int i=0;i<20;++i) { b.advance(.5f,.01); b.advance(.5f,.04); }
    require(std::abs(a.getLevelDb()-b.getLevelDb())<.001,"Meter depends on timer jitter");
}
int main() try {
    juce::ScopedJuceInitialiser_GUI init;
    std::unique_ptr<juce::AudioProcessor> p(createPluginFilter());
    require(parameter(*p,"model").getValue()==0,"kRockstar2 is not the default");
    require(p->getParameters().size()==161,"Unexpected parameter layout");
    require(parameter(*p,"reverbEnabled").getValue()==1.f && parameter(*p,"srsly3Enabled").getValue()==0.f,"Wrong stage defaults");
    juce::StringArray originalIds;
    for(int model:{0,1}) for(int i=0;i<controls::count(model);++i) originalIds.add(controls::id(model,i));
    originalIds.add("model");
    for(int model:{0,1}) originalIds.add(controls::linkId(model));
    for(int model:{0,1}) { originalIds.add(controls::matchId(model)); originalIds.add(controls::originalId(model)); }
    for(int model:{0,1}) { originalIds.add(controls::inputId(model)); originalIds.add(controls::outputId(model)); }
    for(int i=0;i<controls::count(2);++i) originalIds.add(controls::id(2,i));
    originalIds.add(controls::linkId(2)); originalIds.add(controls::matchId(2)); originalIds.add(controls::originalId(2));
    originalIds.add(controls::inputId(2)); originalIds.add(controls::outputId(2));
    for(int model=3;model<13;++model) {
        if(model!=controls::verbSevens)
            for(int i=0;i<controls::count(model);++i) originalIds.add(controls::id(model,i));
        originalIds.add(controls::linkId(model)); originalIds.add(controls::matchId(model)); originalIds.add(controls::originalId(model));
        originalIds.add(controls::inputId(model)); originalIds.add(controls::outputId(model));
    }
    require(originalIds.size()==128,"Old layout fixture incomplete");
    for(int i=0;i<originalIds.size();++i) require(dynamic_cast<juce::RangedAudioParameter*>(p->getParameters()[i])->paramID==originalIds[i],"Existing parameter index changed");
    require(dynamic_cast<juce::RangedAudioParameter*>(p->getParameters()[151])->paramID==controls::widthId(5),
            "WoodenChest changed the previous Srsly3 parameter indices");
    require(p->getParameters().getLast()==&parameter(*p,controls::id(controls::verbSevens,0)),"Feedback must append to the parameter layout");
    require(parameter(*p,controls::id(controls::woodenChest,0)).getNumSteps()==17,"WoodenChest Model is not stepped");
    // All native defaults and the public parameter layout are explicit.
    require(p->getName()=="AirVerb Studio","Wrong plugin identity");
    require(p->getTailLengthSeconds()>=30.,"Reverb tail not reported to the host");
    for(int model=0;model<controls::modelCount;++model)
        for(int i=0;i<controls::count(model);++i)
            require(close(parameter(*p,controls::id(model,i)).getValue(),controls::defaultValue(model,i)),"Native default changed");
    for(double rate:{44100.,48000.,96000.,192000.}) {
        for(int model=0;model<controls::modelCount;++model) { bypassChecks<float>(*p,model,rate); bypassChecks<double>(*p,model,rate); }
        compare<kRockstar2Engine,float>(*p,0,rate); compare<kRockstar2Engine,double>(*p,0,rate);
        compare<kRockstarEngine,float>(*p,1,rate); compare<kRockstarEngine,double>(*p,1,rate);
        compare<kCyberCityEngine,float>(*p,2,rate); compare<kCyberCityEngine,double>(*p,2,rate);
        compare<VerbThicEngine,float>(*p,3,rate); compare<VerbThicEngine,double>(*p,3,rate);
        compare<kWoodRoomEngine,float>(*p,4,rate); compare<kWoodRoomEngine,double>(*p,4,rate);
        compare<MV2Engine,float>(*p,5,rate); compare<MV2Engine,double>(*p,5,rate);
        compare<VerbSevensEngine,float>(*p,6,rate); compare<VerbSevensEngine,double>(*p,6,rate);
        compare<kStationEngine,float>(*p,7,rate); compare<kStationEngine,double>(*p,7,rate);
        compare<kGuitarHall2Engine,float>(*p,8,rate); compare<kGuitarHall2Engine,double>(*p,8,rate);
        compare<kCathedral5Engine,float>(*p,9,rate); compare<kCathedral5Engine,double>(*p,9,rate);
        compare<kBeyondEngine,float>(*p,10,rate); compare<kBeyondEngine,double>(*p,10,rate);
        compare<kPlate140Engine,float>(*p,11,rate); compare<kPlate140Engine,double>(*p,11,rate);
        compare<ClearCoatEngine,float>(*p,14,rate); compare<ClearCoatEngine,double>(*p,14,rate);
        compare<WoodenChestEngine,float>(*p,controls::woodenChest,rate); compare<WoodenChestEngine,double>(*p,controls::woodenChest,rate);
        compare<EchojamEngine,float>(*p,13,rate); compare<EchojamEngine,double>(*p,13,rate);
        compare<kPlate240Engine,float>(*p,12,rate); compare<kPlate240Engine,double>(*p,12,rate);

    }
    for(double rate:{44100.,96000.}) {
        compare<kRockstar2Engine,float>(*p,0,rate,true); compare<kRockstar2Engine,double>(*p,0,rate,true);
        compare<kRockstarEngine,float>(*p,1,rate,true); compare<kRockstarEngine,double>(*p,1,rate,true);
        compare<kCyberCityEngine,float>(*p,2,rate,true); compare<kCyberCityEngine,double>(*p,2,rate,true);
        compare<VerbThicEngine,float>(*p,3,rate,true); compare<VerbThicEngine,double>(*p,3,rate,true);
        compare<kWoodRoomEngine,float>(*p,4,rate,true); compare<kWoodRoomEngine,double>(*p,4,rate,true);
        compare<MV2Engine,float>(*p,5,rate,true); compare<MV2Engine,double>(*p,5,rate,true);
        compare<VerbSevensEngine,float>(*p,6,rate,true); compare<VerbSevensEngine,double>(*p,6,rate,true);
        compare<kStationEngine,float>(*p,7,rate,true); compare<kStationEngine,double>(*p,7,rate,true);
        compare<kGuitarHall2Engine,float>(*p,8,rate,true); compare<kGuitarHall2Engine,double>(*p,8,rate,true);
        compare<kCathedral5Engine,float>(*p,9,rate,true); compare<kCathedral5Engine,double>(*p,9,rate,true);
        compare<kBeyondEngine,float>(*p,10,rate,true); compare<kBeyondEngine,double>(*p,10,rate,true);
        compare<kPlate140Engine,float>(*p,11,rate,true); compare<kPlate140Engine,double>(*p,11,rate,true);
        compare<kPlate240Engine,float>(*p,12,rate,true); compare<kPlate240Engine,double>(*p,12,rate,true);
        compare<EchojamEngine,float>(*p,13,rate,true); compare<EchojamEngine,double>(*p,13,rate,true);
        compare<ClearCoatEngine,float>(*p,14,rate,true); compare<ClearCoatEngine,double>(*p,14,rate,true);
        compare<WoodenChestEngine,float>(*p,controls::woodenChest,rate,true); compare<WoodenChestEngine,double>(*p,controls::woodenChest,rate,true);

        compare<EchojamEngine,float>(*p,13,rate,true,false);
        compare<ClearCoatEngine,double>(*p,14,rate,true,false);
        compare<kRockstar2Engine,double>(*p,0,rate,false,false);
    }
    parameter(*p,"reverbEnabled").setValueNotifyingHost(1.f); parameter(*p,"srsly3Enabled").setValueNotifyingHost(0.f);
    feedbackCheck<float>(*p); feedbackCheck<double>(*p);
    meterChecks(); trimChecks();
    for(int i=0;i<6;++i) parameter(*p,controls::widthId(i)).setValueNotifyingHost(controls::widthDefaults[static_cast<size_t>(i)]);
    UI ui(*p);
    for(int model:{0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,controls::woodenChest,0}) {
        ui.selectModel(model);
        require(close(parameter(*p,"model").convertFrom0to1(parameter(*p,"model").getValue()),model),"Selector not bound");
        int visible=0;
        for(auto* child:ui.panel().getChildren()) if(auto* slider=dynamic_cast<juce::Slider*>(child);slider && slider->isVisible()) ++visible;
        require(visible==controls::count(model)+8,"Wrong visible parameter bank");
        for(int i=0;i<controls::count(model);++i) {
            auto& slider=ui.slider(controls::name(model,i));
            if(controls::isStepped(model,i)){
                slider.setValue(6.6,juce::sendNotificationSync);
                require(close(slider.getValue(),7) && close(parameter(*p,controls::id(model,i)).getValue(),7./16),"WoodenChest Model did not snap");
                require(close(slider.getValueFromText("16"),16) && slider.getTextFromValue(16)=="16","WoodenChest uses the wrong units");
            }else{
                slider.setValue(.31,juce::sendNotificationSync);
                require(close(parameter(*p,controls::id(model,i)).getValue(),.31),"Knob not bound to selected bank");
                require(close(slider.getValueFromText("75 %"),.75),"Typed value mapping wrong");
            }
            require(slider.isDoubleClickReturnEnabled() && close(slider.getDoubleClickReturnValue(),controls::defaultValue(model,i)),"Double click default wrong");
        }
        for(auto* child:ui.panel().getChildren()) if(child->isVisible()) require(ui.panel().getLocalBounds().contains(child->getBounds()),"Control outside editor");
        // Render neutral settings for documentation after exercising the bindings.
        for(int i=0;i<controls::count(model);++i) ui.slider(controls::name(model,i)).setValue(controls::defaultValue(model,i),juce::sendNotificationSync);
        auto& sizes=dynamic_cast<juce::ComboBox&>(ui.component("uiSize"));
        for(int size:{1,2,3}) {
            sizes.setSelectedId(size,juce::sendNotificationSync);
            const auto scale=size==1?.75:size==3?1.25:1.;
            require(ui.editor->getWidth()==juce::roundToInt(1320*scale) && ui.editor->getHeight()==juce::roundToInt(830*scale),"Size choice failed");
            ui.preview(model,size);
        }
        for(int i=0;i<controls::count(model);++i) ui.slider(controls::name(model,i)).setValue(.31,juce::sendNotificationSync);
    }
    require(ui.selector().getNumItems()==controls::modelCount && ui.selector().getItemText(controls::woodenChest)=="WoodenChest","Srsly3 exposed as a reverb choice");
    auto& widthSlider=ui.slider("Srsly3 Space"); widthSlider.setValue(.73,juce::sendNotificationSync);
    require(close(parameter(*p,controls::widthId(1)).getValue(),.73),"Srsly3 knob attachment");
    dynamic_cast<juce::TextButton&>(ui.component("srsly3Enabled")).setToggleState(true,juce::sendNotificationSync);
    require(parameter(*p,"srsly3Enabled").getValue()==1.f,"Srsly3 switch attachment");
    dynamic_cast<juce::TextButton&>(ui.component("reverbEnabled")).setToggleState(false,juce::sendNotificationSync);
    require(parameter(*p,"reverbEnabled").getValue()==0.f,"Reverb switch attachment");
    // Reset only the selected reverb, including trims, while preserving the other bank.
    ui.selectModel(1); ui.slider("Input trim").setValue(3,juce::sendNotificationSync);
    dynamic_cast<juce::TextButton&>(ui.component("resetParameters")).onClick();
    for(int i=0;i<controls::count(1);++i) require(close(parameter(*p,controls::id(1,i)).getValue(),controls::defaultValue(1,i)),"Reset missed reverb parameter");
    require(close(parameter(*p,controls::inputId(1)).convertFrom0to1(parameter(*p,controls::inputId(1)).getValue()),0),"Reset missed trim");
    require(close(parameter(*p,controls::id(0,0)).getValue(),.31),"Reset changed other bank");
    for(int model=0;model<controls::modelCount;++model) {
        ui.selectModel(model);
        for(int i=0;i<controls::count(model);++i) ui.slider(controls::name(model,i)).setValue(controls::isStepped(model,i)?12:.12,juce::sendNotificationSync);
        dynamic_cast<juce::TextButton&>(ui.component("resetParameters")).onClick();
        for(int i=0;i<controls::count(model);++i) require(close(parameter(*p,controls::id(model,i)).getValue(),controls::defaultValue(model,i)),"New model reset missed original default");
    }
    ui.selectModel(1);
    parameter(*p,controls::id(controls::woodenChest,0)).setValueNotifyingHost(11.f/16.f);
    juce::MemoryBlock bytes; p->getStateInformation(bytes);
    std::unique_ptr<juce::AudioProcessor> restored(createPluginFilter()); restored->setStateInformation(bytes.getData(),static_cast<int>(bytes.getSize()));
    for(auto* raw:p->getParameters()) if(auto* v=dynamic_cast<juce::RangedAudioParameter*>(raw)) require(close(parameter(*restored,v->paramID).getValue(),v->getValue()),"Session lost parameter");
    UI recalled(*restored); require(recalled.editor->getWidth()==1650,"Session lost UI size");
    juce::MemoryBlock legacyBytes;
    auto legacyXml=juce::AudioProcessor::getXmlFromBinary(bytes.getData(),static_cast<int>(bytes.getSize()));
    for(int i=legacyXml->getNumChildElements()-1;i>=0;--i) {
        auto* child=legacyXml->getChildElement(i); const auto id=child->getStringAttribute("id");
        if(id=="reverbEnabled" || id=="srsly3Enabled" || id.startsWith("srsly3_")) legacyXml->removeChildElement(child,true);
    }
    juce::AudioProcessor::copyXmlToBinary(*legacyXml,legacyBytes);
    restored->setStateInformation(legacyBytes.getData(),static_cast<int>(legacyBytes.getSize()));
    require(parameter(*restored,"reverbEnabled").getValue()==1.f && parameter(*restored,"srsly3Enabled").getValue()==0.f,"Old session stage defaults");
    for(int i=0;i<6;++i) require(close(parameter(*restored,controls::widthId(i)).getValue(),controls::widthDefaults[static_cast<size_t>(i)]),"Old session Srsly3 default");
    const char invalid[]{'b','a','d'}; restored->setStateInformation(invalid,3);
    require(close(parameter(*restored,"model").convertFrom0to1(parameter(*restored,"model").getValue()),1),"Invalid state damaged session");
    std::cout<<"Default model, float/double routing, per-model latency, UI banks/sizes, trims/link gestures, meters, reset and session recall passed\n";
} catch(const std::exception& e) { std::cerr<<e.what()<<'\n'; return 1; }
