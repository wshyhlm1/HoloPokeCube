#pragma once
#include <stdint.h>

// The approach and departure gestures have deliberately different thresholds.
// A turn of the wrist can be as useful as lateral acceleration for entry.
struct GuideShake {
    static constexpr uint32_t entryMs=5000;
    static constexpr uint32_t settleMs=320;
    float base[3]={},axis[6]={};
    uint32_t last=0,start=0,stroke=0,quietAt=0,activeMs=0;
    bool initialized=false,moving=false,locked=false;
    unsigned phase=0;
    bool sustained()const{return moving && activeMs>=80;}
    void clear(bool lock=false){ *this=GuideShake{}; locked=lock; }
    uint32_t progress()const{
        if(!moving || locked || phase<2)return 0;
        uint32_t elapsed=last-start;
        return elapsed<entryMs?elapsed:entryMs;
    }
    bool read(uint32_t ms,const float *a,const float *g,bool inside){
        if(!initialized || ms-last>140){
            clear(locked || inside);initialized=true;quietAt=last=ms;
            for(int i=0;i<3;i++)base[i]=a[i];
            return false;
        }
        uint32_t dt=ms-last;
        last=ms;
        float v[6],energy=0,spin=0,dot=0;
        for(int i=0;i<3;i++){
            v[i]=a[i]-base[i];base[i]+=.05f*v[i];
            v[i+3]=g[i]/355.f;
            energy+=v[i]*v[i];spin+=g[i]*g[i];
            dot+=axis[i]*v[i]+axis[i+3]*v[i+3];
        }
        if(locked){
            if(energy>.021f || spin>1050)quietAt=ms;
            if(ms-quietAt>=(inside?settleMs:550u))locked=false;
            return false;
        }
        if(moving && ms-stroke>680u)moving=false;
        const float strength=energy+spin/(355.f*355.f);
        if(strength<(inside?.018f:.026f))return false;
        if(!moving){moving=true;start=ms;phase=0;activeMs=0;}
        if(dt<=35)activeMs+=dt;
        if(!phase || (ms-stroke>=85 && dot<-(inside?.006f:.009f))){
            stroke=ms;phase++;
            for(int i=0;i<6;i++)axis[i]=v[i];
        }
        // Never trigger from the still tail of an impulse. Ignore isolated
        // knocks, set-down rebounds and the continuation of the entry shake.
        if(inside)return phase>=3 && ms-start>=220 && activeMs>=80 && ms-stroke<=160;
        return phase>=8 && activeMs>=800 && ms-start>=entryMs && ms-stroke<=340;
    }
};
