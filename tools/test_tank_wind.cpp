#include "../firmware/include/impacts.h"
#ifdef __wasm__
extern "C" float sinf(float),cosf(float);
#define printf(...) ((void)0)
#define puts(...) ((void)0)
#else
#include <stdio.h>
#include <math.h>
#endif
#ifdef __wasm__
extern "C" int runTests(){
#else
int main(){
#endif
    const unsigned periods[]={10,12,17,22};
    const int offsets[]={-280,-60,0,60,280,500,720,1500};
    for(unsigned dt:periods)for(int offset:offsets)for(int mode=0;mode<4;mode++){
        TankBreath b;
        unsigned t=0, edge=1200+offset;
        int accepted=0;
        for(;t<3400;t+=dt){
            bool moving=t>=1200 && t<1860;
            float a[]={-.06f+.015f*sinf(t),.03f,-.70f},g[]={2.f,0,0};
            if(moving && mode==1)a[0]+=.18f*cosf((t-1200)*.019f);
            if(moving && mode==2)g[2]=64.f;
            if(moving && mode==3)b.ready=false;
            else b.sample(t,a,g);
            if(b.read(t,t>=edge && t<edge+dt,false))accepted++;
        }
        bool expect=mode==0 || offset==1500;
        if(accepted!=int(expect) || b.rejected!=unsigned(!expect)){
            printf("FAIL period=%u offset=%d motion=%d accepted=%d\n",dt,offset,mode,accepted);return 1;
        }
    }
    puts("PASS 128 wind cases: still, before/during/after motion, rotation, missing IMU");
    return 0;
}
