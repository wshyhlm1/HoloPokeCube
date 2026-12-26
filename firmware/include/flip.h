#pragma once
#include <stdint.h>

// Learn gravity in the enclosure's resting position, independent of PCB axes
// and the LCD mirror setting. A return to upright only rearms the switch.
struct FlipSwitch {
    static constexpr uint32_t holdMs=270;
    // Assembled unit: ~0.66 g upright and ~1.34 g inverted. Use the
    // same bounds for calibration, trigger and rearm, in squared g.
    static bool gravityInRange(float magnitude2){
        return magnitude2>=.60f*.60f && magnitude2<=1.46f*1.46f;
    }
    float up[3]={}, norm=0;
    uint32_t last=0, since=0, wobbleAt=0;
    bool ready=false, held=false, timing=false, inverted=false;
    // Remove the mounting angle and ignore small vibrations at rest.
    float relative(int axis,float value)const{
        if(!ready || inverted || held)return 0;
        float d=value-up[axis];
        if(d>.045f)return (d-.045f)*1.45f;
        if(d<-.045f)return (d+.045f)*1.45f;
        return 0;
    }
    int progress()const{
        if(!ready || !timing)return 0;
        int p=1+int((last-since)*9/holdMs);
        return p>9?9:p;
    }

    bool read(uint32_t ms,const float* a,const float* g,bool enabled){
        // Bridge a short missing burst, but never count the missing time
        // toward the stable hold.
        uint32_t gap=ms-last;
        if(gap>100){timing=false;wobbleAt=0;}
        last=ms;
        float len=0, spin=0, dot=0;
        for(int i=0;i<3;i++){
            len+=a[i]*a[i]; spin+=g[i]*g[i]; dot+=a[i]*up[i];
        }
        bool still=spin<45.f*45.f;
        if(!ready){
            if(!still || !gravityInRange(len)){timing=false;return false;}
            if(!timing || dot<=0 || dot*dot<.98f*norm*len){
                for(int i=0;i<3;i++)up[i]=a[i];
                norm=len; since=ms; timing=true;
            }else{
                if(gap>35)since+=gap;
                norm=0;
                for(int i=0;i<3;i++){
                    up[i]+=.12f*(a[i]-up[i]);
                    norm+=up[i]*up[i];
                }
                if(ms-since>=400){ready=true;timing=false;}
            }
            return false;
        }
        inverted=dot<0 && dot*dot>.36f*norm*len;
        // 正常正放且非常静止时缓慢校准重力基准，消除插电时手持歪斜造成的持久偏差。
        if(!held && !inverted && spin<15.f*15.f && gravityInRange(len) &&
           dot>0 && dot*dot>.50f*norm*len){
            norm=0;
            for(int i=0;i<3;i++){
                up[i]+=.008f*(a[i]-up[i]);
                norm+=up[i]*up[i];
            }
            dot=0;
            for(int i=0;i<3;i++)dot+=a[i]*up[i];
        }
        // 放宽手持倒扣的角度容差（45度）与手腕微颤角速度阈值（80 deg/s），
        // 同时保持对侧倾、快速甩动和自由落体的拦截。
        bool aligned=(held?dot>0:dot<0) && dot*dot>=.50f*norm*len;
        bool stable=spin<80.f*80.f && gravityInRange(len);
        if(!enabled || !aligned){
            timing=false;wobbleAt=0;return false;
        }
        if(!stable){
            // 已经开始计时后，允许最多 80ms 的短暂手抖而不清空进度，仅暂停计时。
            if(timing){
                if(!wobbleAt)wobbleAt=ms;
                if(ms-wobbleAt<=80u){since+=gap;return false;}
            }
            timing=false;wobbleAt=0;return false;
        }
        wobbleAt=0;
        if(!timing){timing=true;since=ms;}
        else if(gap>35)since+=gap; // Pause only once if a gap also had wobble.
        if(ms-since<holdMs)return false;
        held=!held;
        timing=false;
        return held;
    }
};
