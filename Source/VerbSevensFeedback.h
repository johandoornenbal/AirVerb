#pragma once

#include "VerbSevensEngine.h"
#include <juce_audio_basics/juce_audio_basics.h>
#include <algorithm>
#include <cmath>
#include <type_traits>

// Stereo return around the unmodified Airwindows engine, before wrapper output processing.
class VerbSevensFeedback {
public:
    void reset(double sampleRate) {
        engine.reset(sampleRate);
        amount.reset(sampleRate,.02);
        previousLeft=previousRight=0.;
        firstParameter=true;
    }

    void setParameter(int,float value) {
        if(firstParameter) {
            amount.setCurrentAndTargetValue(value);
            firstParameter=false;
        } else amount.setTargetValue(value);
    }

    void processReplacing(float** input,float** output,int count) { process(input,output,count); }
    void processDoubleReplacing(double** input,double** output,int count) { process(input,output,count); }

private:
    template<class T> void render(T** input,T** output,int count) {
        if constexpr(std::is_same_v<T,float>) engine.processReplacing(input,output,count);
        else engine.processDoubleReplacing(input,output,count);
    }

    static double boundedReturn(double sample) {
        return std::isfinite(sample)?std::clamp(sample,-1.,1.):0.;
    }

    template<class T> void process(T** input,T** output,int count) {
        if(count<=0) return;
        if(!amount.isSmoothing() && amount.getTargetValue()<=0.) {
            render(input,output,count);
            previousLeft=boundedReturn(output[0][count-1]);
            previousRight=boundedReturn(output[1][count-1]);
            return;
        }
        for(int i=0;i<count;++i) {
            const auto gain=amount.getNextValue();
            T left=static_cast<T>(input[0][i]+gain*previousLeft);
            T right=static_cast<T>(input[1][i]+gain*previousRight);
            T* sample[]{&left,&right};
            render(sample,sample,1);
            output[0][i]=left;
            output[1][i]=right;
            previousLeft=boundedReturn(left);
            previousRight=boundedReturn(right);
        }
    }

    VerbSevensEngine engine;
    juce::SmoothedValue<double> amount{0.};
    double previousLeft=0.,previousRight=0.;
    bool firstParameter=true;
};
