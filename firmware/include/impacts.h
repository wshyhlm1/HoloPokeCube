#pragma once
#include "life.h"

// Aquarium-only motion state. A light shake needs two sustained, opposing
// strokes. Two short impacts need not move the whole enclosure.
struct TankMotion {
    float gravity[3]={}, previous[3]={}, axis[6]={};
    uint32_t start=0, reverse=0, quietAt=0, blockedAt=0, lastMotion=0;
    bool tracking=false, forward=false, reversing=false, settling=false, swinging=false;

    void reset(const float* a){
        tracking=forward=reversing=swinging=false;
        for(int i=0;i<3;i++)gravity[i]=previous[i]=a[i];
    }
    void settle(uint32_t ms){
        settling=true; quietAt=blockedAt=ms;
        tracking=forward=reversing=swinging=false;
    }
    bool stroke(uint32_t ms,const float* a,const float* g,float& jump){
        float v[6],power=0,dot=0;
        jump=0;
        for(int i=0;i<3;i++){
            float diff=a[i]-previous[i];previous[i]=a[i];jump+=diff*diff;
            v[i]=a[i]-gravity[i];gravity[i]+=.045f*v[i];
            v[i+3]=g[i]/355.f;
            power+=v[i]*v[i]+v[i+3]*v[i+3];
            dot+=v[i]*axis[i]+v[i+3]*axis[i+3];
        }
        if(settling){
            if(power>.010f)quietAt=ms;
            if(ms-blockedAt>=350 && ms-quietAt>=220)settling=false;
            return false;
        }
        if(tracking && ms-start>440)tracking=forward=reversing=false;
        // The return stroke of a strong shake can cross the tap threshold
        // before its direction reverses. Require a quiet interval for taps.
        if(ms-lastMotion>=65)swinging=false;
        if(power<.011f){
            if(!forward)tracking=false;
            reversing=false;
            return false;
        }
        lastMotion=ms;
        if(!tracking || (!forward && dot<=0)){
            for(int i=0;i<6;i++)axis[i]=v[i];
            start=ms;tracking=true;
        }else if(!forward){
            if(ms-start>=30)forward=swinging=true;
        }else if(ms-start>=75 && dot<-.005f){
            if(!reversing){reversing=true;reverse=ms;}
            else if(ms-reverse>=24)return true;
        }else reversing=false;
        return false;
    }
};

// Classify samples by their timestamps, independently of LCD frame time.
struct Impacts {
    TankMotion tank;
    float base[3]={};
    bool ready=false, armed=true, pending=false;
    uint32_t last=0, impulse=0, shake=0, strong=0;
    int rocks=0;
    Gesture read(uint32_t ms,const float* a,const float* g,bool aquarium=false){
        if(!ready || ms-last>140){
            ready=true;armed=true;pending=false;rocks=0;
            for(int i=0;i<3;i++)base[i]=a[i];
            tank.reset(a);
        }else if(aquarium && ms-last>45){
            // Never infer a sustained stroke across a sampling gap.
            tank.reset(a);
        }
        last=ms;
        float power=0,spin=0;
        for(int i=0;i<3;i++){
            float d=a[i]-base[i];
            power+=d*d;spin+=g[i]*g[i];base[i]+=.16f*d;
        }
        float jump=0;
        if(aquarium){
            if(tank.stroke(ms,a,g,jump)){
                tank.settle(ms);pending=false;armed=false;shake=impulse=ms;
                return Shake;
            }
            if(tank.settling)return Quiet;
        }else if(ms-shake<900)return Quiet;
        if(!aquarium && power>.14f && (spin>4900 || power>.68f)){
            if(ms-strong>220)rocks=0;
            if(!rocks || ms-strong>=38){
                strong=ms;
                if(++rocks>=2){
                    rocks=0;pending=false;armed=false;shake=impulse=ms;return Shake;
                }
            }
        }
        if(power<.012f)armed=true;
        bool expired=pending && ms-impulse>(aquarium?500u:375u);
        if(expired)pending=false;
        // A sharp edge distinguishes a knock from a slowly accelerating swing.
        bool peak=aquarium ? (!tank.swinging && power>(pending ? .0169f : .0225f) && jump>.0064f)
                           : power>.051f;
        if(armed && peak && spin<10000 && ms-impulse>=(aquarium?100u:120u)){
            impulse=ms;armed=false;
            if(pending){
                if(aquarium)tank.settle(ms);
                pending=false;return DoubleTap;
            }
            pending=true;
        }
        return expired?Tap:Quiet;
    }
};

// Preserve the leading edge during the last 300 ms of scene entry. Never
// replay a breath across a knock, a flip, sleep or a manual scene change.
struct BreathBuffer {
    bool queued=false;
    uint32_t at=0;
    bool read(uint32_t now,uint32_t entered,bool edge,bool blocked){
        if(blocked){queued=false;return false;}
        if(edge && now-entered>=250){at=now;queued=true;}
        if(!queued || now-entered<550)return false;
        queued=false;
        // Quantize entry to the first render after the guard expires.
        return now-at<=300 || (at-entered<550 && now-entered<=650);
    }
};

// A microphone wind edge can precede the return stroke of a shake. Observe
// raw IMU samples as well as classified gestures, then commit exactly once.
struct TankBreath {
    float base[3]={};
    uint32_t last=0,moved=0,edgeAt=0;
    bool ready=false,waiting=false;
    uint32_t rejected=0;
    void sample(uint32_t ms,const float* a,const float* g){
        if(!ready || ms-last>140){
            for(int i=0;i<3;i++)base[i]=a[i];
            moved=ms;ready=true;
        }
        last=ms;
        float power=0,spin=0;
        for(int i=0;i<3;i++){
            float d=a[i]-base[i];
            power+=d*d;spin+=g[i]*g[i];base[i]+=.075f*d;
        }
        if(power>.0081f || spin>25.f*25.f)moved=ms;
    }
    bool read(uint32_t now,bool edge,bool blocked){
        if(edge && !waiting){waiting=true;edgeAt=now;}
        if(!waiting)return false;
        if(blocked || !ready || now-last>140 || now-moved<600 || now-edgeAt>550){
            waiting=false;++rejected;return false;
        }
        if(now-edgeAt<320)return false;
        waiting=false;return true;
    }
};
