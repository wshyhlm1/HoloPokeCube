#include "../firmware/include/habitat.h"
#include "../firmware/include/impacts.h"
#include "../firmware/include/flip.h"
#include "../firmware/include/button.h"
static FlipSwitch flip;
extern "C" int flipSample(unsigned ms,float x,float y,float z,float rate,int enabled){
    float a[]={x,y,z},g[]={rate,0,0};
    return flip.read(ms,a,g,enabled);
}
extern "C" int motion(int mode){
    if(mode==6){
        Life w;
        Life::Hit none;
        w.reset(1,0);w.start(Life::Fish,0);
        if(w.hitAt(1.99f).single!=Life::Idle || w.hitAt(7.31f).single!=Life::Idle)return -1;
        for(int ms=6850;ms<=7300;ms+=25){
            w.start(Life::Fish,0);
            auto hit=w.hitAt(ms/1000.f);
            w.tick(1,ms/1000.f+.41f,Tap,false,hit,false);
            if(w.act!=Life::Escape)return -2;
        }
        const Life::Act before[]={Life::Blackout,Life::Hide,Life::Ache,Life::Snore,Life::Song};
        const Life::Act after[]={Life::Power,Life::Boo,Life::Psychic,Life::Pop,Life::Encore};
        const int pets[]={0,5,4,9,8};
        for(int i=0;i<5;i++){
            w.reset(pets[i],0);w.start(before[i],0);
            float end=w.duration;
            w.tick(pets[i],end+.05f,Quiet,false,none,false);
            if(w.hitAt(end+.26f).single!=Life::Idle)return -3;
            w.tick(pets[i],end+.61f,Tap,false,w.hitAt(end+.23f),false);
            if(w.act!=after[i])return -4;
        }
        w.reset(2,0);w.start(Life::Mimic,0);
        if(w.hitAt(w.duration+.39f).twice!=Life::Deflate ||
           w.hitAt(w.duration+.41f).twice!=Life::Idle)return -5;
        w.reset(0,0,true);
        w.tick(0,4,Quiet,false,none,true);
        if(!w.impostor)return -6;
        w.tick(0,4.1f,Quiet,false,none,false);
        if(!w.hitAt(4.49f).reveal || w.hitAt(4.51f).reveal)return -7;
        w.reset(0,0);
        if(w.hitAt(.1f).reveal || w.hitAt(.1f).single!=Life::Idle)return -8;
        return 6;
    }
    if(mode==7){
        BreathBuffer b;
        if(b.read(1249,1000,true,false) || b.read(1550,1000,false,false))return -1;
        if(b.read(2250,2000,true,false) || !b.read(2570,2000,false,false))return -2;
        if(b.read(2590,2000,false,false))return -3;
        b.read(3420,3000,true,false);
        if(b.read(3510,3000,false,true) || b.read(3600,3000,false,false))return -4;
        FlipSwitch s;
        float a[]={0,0,1},g[]={0,0,0};
        for(int ms=0;ms<500;ms+=10)s.read(ms,a,g,true);
        a[2]=-1;
        for(int ms=500;ms<500+FlipSwitch::holdMs+80;ms+=10){
            if(ms>700 && ms<780)continue;
            if(s.read(ms,a,g,true))return -5;
        }
        return s.read(500+FlipSwitch::holdMs+80,a,g,true)?7:-6;
    }
    if(mode==8){
        Habitat w(nullptr,nullptr);
        int x=70;float hop=30,angle=6.2f,squash=0,scale=1;
        w.reset(7,0);w.start(Life::Spin,0);
        w.easePose(1,x,hop,angle,squash,scale);
        w.start(Life::Water,1.05f);
        for(int i=0;i<=2;i++){
            x=120;hop=0;angle=0;
            w.easePose(1.05f+i*.09f,x,hop,angle,squash,scale);
            if(x!=70+i*25 || fabsf(hop-(30-i*15))>.01f || fabsf(sinf(angle))>.1f)return -1;
        }
        w.reset(3,0);
        return !w.hasPose?8:-2;
    }
    if(mode==4){
        BootButton b;
        uint32_t ms=0xfffffe00u;
        const uint32_t holds[]={40,890,900,2500,5000};
        for(uint32_t duration:holds){
            if(b.read(ms,true) || b.read(ms+10,true))return -1;
            if(b.read(ms+duration,false) || b.read(ms+duration+10,false)!=duration)return -2;
            ms+=duration+100;
        }
        b.read(ms,true);
        b.read(ms+5,false);
        return b.read(ms+20,false)==0 && !b.down?4:-3;
    }
    if(mode==5){
        FlipSwitch sensor;
        float a[]={.68f,-.77f,.25f},g[]={0,0,0};
        for(int ms=0;ms<500;ms+=10)sensor.read(ms,a,g,true);
        if(!sensor.ready || sensor.relative(0,.71f)!=0 || sensor.relative(1,-.8f)!=0)return -1;
        if(sensor.relative(0,.9f)<.2f || sensor.relative(1,-1.f)>-.2f)return -2;
        for(float& axis:a)axis=-axis;
        for(int ms=500;ms<500+FlipSwitch::holdMs;ms+=10){
            if(sensor.read(ms,a,g,true) || sensor.progress()!=1+int((ms-500)*9/FlipSwitch::holdMs))return -3;
        }
        return sensor.read(500+FlipSwitch::holdMs,a,g,true) && !sensor.progress() && sensor.relative(0,-.68f)==0?5:-4;
    }
    Impacts detector;
    int result=0;
    for(int ms=1200;ms<2400;ms+=10){
        bool hit=(mode!=0 && ms==1300) || (mode==2 && ms==1560);
        bool rock=mode==3 && (ms==1300 || ms==1380 || ms==1430);
        float a[]={rock?.86f:hit?.34f:0,-1,0},g[]={rock?124.f:0,0,0};
        if(mode==0)a[0]=.06f*sinf(ms);
        Gesture event=detector.read(ms,a,g);
        if(event)result=result*10+event;
    }
    return result;
}
static uint32_t pack[atlasBytes/4];
static uint16_t canvas[240*240];
static Habitat scene{canvas,pack};
extern "C" uint16_t* tank(int pet,float t,float tilt,int action,int bg){
    if(t==0){scene.reset(pet,0);scene.startTank(pet);}
    HdInput in{};
    in.t=t; in.input=action==8?Quiet:Gesture(action); in.showBg=bg;
    if(action==8)in.pendingAge=.08f;
    in.tilt=tilt;in.waterTilt=tilt;in.lift=.2f*sinf(t);
    scene.renderTank(in);
    return canvas;
}
extern "C" float swimmer(int i,int prop){
    const auto& s=scene.fish[i];
    if(prop==0)return s.pet;
    if(prop==1)return s.x;
    if(prop==2)return s.y;
    if(prop==3)return s.ate;
    if(prop==5)return scene.reef;
    if(prop==6)return s.biteAt;
    if(prop==7)return s.food;
    if(prop==8)return scene.trickFrame(s.pet,scene.trickAge(s,scene.tankPrev));
    if(prop==9)return scene.leaving;
    if(prop==10)return s.meals;
    if(prop==11)return scene.mealAt;
    return scene.evolved(scene.tankPrev);
}
extern "C" uint32_t* loadAtlas(){return pack;}
extern "C" uint16_t* opening(int bg){
    scene.drawOpening(bg);
    return canvas;
}
extern "C" unsigned stats(int p){
    if(p==4)return scene.showNotice(scene.prevTime)?int(scene.notice):0;
    if(p==5)return scene.shownName;
    return p==0?scene.act:p==1?scene.evolved(scene.prevTime):p==2?scene.automatic:scene.form;
}
extern "C" uint16_t* pose(int key,float s,float angle){
    for(int i=0;i<57600;i++)canvas[i]=Habitat::rgb(0x65cbbd);
    scene.sprite(key,120,120,s,s,angle);
    return canvas;
}
extern "C" uint16_t* draw(int pet,float t,float tilt,float gust,float beat,float skill,int action){
    HdInput in{};
    in.t=t; in.tilt=tilt; in.waterTilt=tilt*.9f; in.beat=beat;
    in.gust=gust;in.sound=beat*.84f;in.input=action>=1 && action<=4?Gesture(action):Quiet;
    if(action==7)in.input=ClapTwice;
    if(action==8)in.pendingAge=.18f;
    if(action==9)scene.reset(pet,t,true);
    in.sleeping=action==5;in.showBg=action!=6;
    scene.render(pet,in);
    return canvas;
}
