// Host-only regression checks. Run with .venv/Scripts/python.exe -m ziglang cc
// -std=c++11 -O2 tools/test_tank_motion.cpp -o tmp/tank-motion.exe
#include "../firmware/include/impacts.h"
#include "../firmware/include/guide_shake.h"
#ifdef __wasm__
extern "C" float sinf(float);
#define printf(...) ((void)0)
#define puts(...) ((void)0)
#else
#include <math.h>
#include <stdio.h>
#endif

struct Run {
    Impacts detector;
    GuideShake guide;
    unsigned ms=2000;
    int taps=0, doubles=0, shakes=0, guides=0;
    void step(unsigned dt,float impulse=0,float spin=0){
        ms+=dt;
        float a[]={-.06f+impulse,.02f,-.67f},g[]={spin,0,0};
        if(guide.read(ms,a,g,false))guides++;
        Gesture event=detector.read(ms,a,g,true);
        if(event==Tap)taps++;
        if(event==DoubleTap)doubles++;
        if(event==Shake)shakes++;
    }
    void pause(unsigned dt,unsigned amount){
        for(unsigned t=0;t<amount;t+=dt)step(dt);
    }
};
#define CHECK(expr) do{if(!(expr)){printf("line %d: %s, dt=%u, tap=%d double=%d shake=%d guide=%d\n",__LINE__,#expr,dt,r.taps,r.doubles,r.shakes,r.guides);return 1;}}while(0)
#ifdef __wasm__
extern "C" int runTests(){
#else
int main(){
#endif
    const unsigned periods[]={10,12,15,18,22};
    const float amplitudes[]={.14f,.18f,.23f,.35f,.45f,.6f,.86f};
    for(unsigned dt:periods){
        for(float amp:amplitudes){
            Run r;r.pause(dt,700);
            for(unsigned t=0;t<1400;t+=dt)r.step(dt,amp*sinf(.01885f*t));
            r.pause(dt,900);
            CHECK(r.shakes==1 && !r.doubles && !r.taps && !r.guides);
        }
        for(unsigned n=1;n<=4;n++){
            Run r;r.pause(dt,700);
            for(int j=0;j<2;j++){
                for(unsigned i=0;i<n;i++)r.step(dt,.20f);
                r.pause(dt,280-n*dt);
            }
            r.pause(dt,750);
            CHECK(r.doubles==1 && !r.taps && !r.shakes);
        }
        Run r;r.pause(dt,700);
        for(unsigned t=0;t<2000;t+=dt)r.step(dt,.05f*sinf(.27f*t));
        CHECK(!r.taps && !r.doubles && !r.shakes);
        r.step(dt,.26f);r.pause(dt,620);
        CHECK(r.taps==1 && !r.doubles && !r.shakes);
        for(unsigned t=0;t<5200;t+=dt)r.step(dt,.22f*sinf(.019f*t));
        CHECK(r.taps==1 && !r.doubles && r.shakes==1 && r.guides>0);
    }
    unsigned dt=10;
    for(unsigned gap=90;gap<=510;gap+=10){
        Run r;r.pause(dt,700);r.step(dt,.18f);
        r.pause(dt,gap-dt);r.step(dt,.17f);r.pause(dt,650);
        CHECK(r.doubles==int(gap>=100 && gap<=500) && !r.shakes);
        CHECK(r.taps==(gap<100?1:gap>500?2:0));
    }
    Run r;r.pause(dt,700);r.step(dt,.25f);r.pause(dt,210);r.step(dt,.18f);
    for(unsigned t=0;t<180;t+=dt)r.step(dt,.42f*sinf(.04f*t));
    r.pause(dt,700);
    CHECK(r.doubles==1 && !r.shakes && !r.taps);
    r.step(dt,.25f);r.step(200);r.step(dt,.25f);r.pause(dt,620);
    CHECK(r.doubles==1 && !r.shakes && r.taps==1);
    puts("PASS tank gestures: 5 sample rates, 35 shakes, 20 knock pairs, 43 timing boundaries, noise, cooldown, guide and dropout");
    return 0;
}
