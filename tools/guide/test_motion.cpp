#include "../../firmware/include/guide_shake.h"
#include <math.h>
#include <stdio.h>
#define CHECK(expr) do { if(!(expr)){ fprintf(stderr,"Line %d: %s, t=%u phase=%u active=%u\n",__LINE__,#expr,t,m.phase,m.activeMs);return 1;} } while(0)

int main(){
    static_assert(GuideShake::entryMs==5000,"QR entry needs five seconds");
    unsigned intervals[]={10,12,15,22};
    for(unsigned dt:intervals){
        GuideShake m;
        unsigned t=0;
        auto step=[&](float amp,bool inside=false,float rate=.019f,float spin=0.f){
            float a[]={.75f,-.66f,.08f+amp*sinf(rate*t)},g[]={spin*cosf(rate*t),0,0};
            bool hit=m.read(t,a,g,inside);
            t+=dt;
            return hit;
        };
        for(;t<500;)CHECK(!step(.025f));
        for(;t<5450;)CHECK(!step(.61f));
        for(;t<6800;)CHECK(!step(.02f));
        CHECK(!m.progress());
        for(;t<12500;)if(step(.61f))break;
        CHECK(t>=11800 && t<12300 && m.progress()==5000);
        printf("sample=%u ms entry=%u ms ",dt,t-6800);
        m.clear(true);
        for(;t<15000;)CHECK(!step(.61f,true));
        CHECK(m.locked);
        for(;t<15800;)CHECK(!step(.02f,true));
        CHECK(!m.locked);
        for(;t<16800;)if(step(.23f,true))break;
        printf("return=%u ms\n",t-15800);
        CHECK(t<16450);
        m.clear(true);
        for(;t<18000;)CHECK(!step(.02f,true));
        // An isolated set-down followed by a quiet table must leave the code up.
        for(;t<18200;)CHECK(!step(.73f,true,.031416f));
        for(;t<19500;)CHECK(!step(.045f,true));
        m.clear();
        for(;t<24000;)CHECK(!step(.65f));
        t+=180;
        for(;t<26000;)CHECK(!step(.65f));
        CHECK(m.progress()<2100);
        m.clear();
        for(;t<28000;)CHECK(!step(.02f));
        for(;t<34000;)if(step(.21f,false,.0062832f,55.f))break;
        CHECK(t>=33000 && t<33700);
        m.clear(true);
        for(;t<36000;)CHECK(!step(.02f,true));
        for(;t<37500;)if(step(.02f,true,.01256f,72.f))break;
        CHECK(t<37200);
    }
}
