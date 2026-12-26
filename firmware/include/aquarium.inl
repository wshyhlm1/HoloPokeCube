// Included inside Habitat. The last three IDs are exclusive to the tank.
    enum TankPet { Slowpoke=1, Lapras=3, Psyduck=4, Squirtle=7, Totodile=10,
                   Magikarp=11, Mudkip=12, Vaporeon=13 };
    enum WaterPose { Leap=0, FloatShell=8, KarpSwim=16, TurtleSwim, MudSwim, FinDive,
                     CrocSwim, DuckSplash, Foam, Surf, Spray, Ripple };
    enum Scenery { Kelp, Coral, JellyReef, Pond, Lagoon, Ruins, ReefCount };
    struct Swimmer {
        int pet, dir;
        float x,y,vx,vy,goalX,goalY,phase;
        int foodX,food,meals;
        float biteAt,playAt;
        bool ate;
    } fish[3];
    float tankPrev=0, nextGuest=0, mealAt=-20, rushAt=-20, airAt=-20;
    int leaving=-1, turnIndex=0, reef=Lagoon, menu=0;
    int waiting[5], guestHead=0;
    float changeAt=20;
    bool mealQueued=false, guestQueued=false;
    void nextReef(float t){
        reef=(reef+1)%ReefCount;
        changeAt=t+20;
    }
    void swimToSide(Swimmer& s,int lane,int dir){
        s.goalX=dir>0?170+pick(24):46+pick(24);
        s.goalY=55+lane*60+int(pick(17))-8;
    }
    void startTank(int pet){
        tankPrev=0; nextGuest=10; leaving=-1; turnIndex=0; changeAt=20;
        mealAt=rushAt=airAt=evolvedAt=-20;
        mealQueued=guestQueued=false;
        notice=Quiet;
        menu=(seed>>16)%SnackCount;
        guestHead=0;
        int first[]={Magikarp,Squirtle,(pet==Slowpoke || pet==Lapras || pet==Psyduck)?pet:Totodile};
        for(int i=0;i<3;i++){
            int dir=i==1?-1:1;
            fish[i]={first[i],dir,float(i==1?178:50+i*16),float(55+60*i),
                     dir*20.f,0,0,0,pick(628)*.01f,0,0,0,-20,.85f+2.25f*i,true};
            swimToSide(fish[i],i,dir);
        }
        // A circular queue keeps even the shy guests in the rotation.
        int n=0;
        const int queue[]={Mudkip,Vaporeon,Totodile,Lapras,Psyduck,Slowpoke};
        for(int p:queue)
            if(p!=first[2])waiting[n++]=p;
    }
    void replaceGuest(int i,float t){
        Swimmer& s=fish[i];
        int previous=s.pet;
        s.pet=waiting[guestHead];
        waiting[guestHead]=previous;
        guestHead=(guestHead+1)%5;
        s.dir=s.x<0?1:-1;
        s.x=s.dir>0?-38.f:278.f;
        s.vx=s.dir*48.f;
        s.ate=true; s.biteAt=-20; s.meals=0; s.playAt=t+3.2f;
        swimToSide(s,i,s.dir);
        leaving=-1;
    }
    #include "tank_food.inl"
    static int snout(int pet){
        switch(pet){
            case Magikarp:return 22;
            case Slowpoke:return 16;
            case Mudkip:case Totodile:return 13;
            case Vaporeon:case Lapras:return 9;
            default:return 5;
        }
    }
    static int mouthY(int pet){
        switch(pet){
            case Slowpoke:return 3;
            case Mudkip:return 9;
            case Vaporeon:return 11;
            case Lapras:return -18;
            case Totodile:return -6;
            default:return -10;
        }
    }
    void feedTank(float t){
        mealAt=t;
        for(int i=0;i<3;i++){
            Swimmer& s=fish[i];
            s.ate=i==leaving;
            s.biteAt=-20;
            s.playAt=t+5+i*1.5f;
            s.food=(menu+3*i)%SnackCount;
            s.foodX=46;
            for(int j=0;j<3;j++)
                if(fish[j].x<s.x || (fish[j].x==s.x && j<i))s.foodX+=74;
        }
        menu=(menu+1)%SnackCount;
    }
    void swim(const HdInput& in,float dt,int i){
        Swimmer& s=fish[i];
        float t=in.t, drop=dropTime(i,t-mealAt);
        float speed=27+i*4+6*sinf(s.phase*.41f);
        bool feeding=drop>=0 && drop<4 && !s.ate && leaving!=i;
        float foodX=feeding?treatX(s,drop):0, foodY=feeding?treatY(s,drop):0;
        float x=s.goalX+in.tilt*9, y=s.goalY+in.lift*7;
        if(i==leaving){
            x=s.dir<0?-90:330; speed=104;
        }else if(feeding){
            int approach=foodX>=s.x?1:-1;
            x=clip(foodX-approach*snout(s.pet),32,208);
            // Intercept at three depths so the bites and reactions read in sequence.
            y=clip(foodY-mouthY(s.pet),55+34*i,181);
            speed=82+clip(drop*2)*56;
        }else if(t-s.biteAt<1.9f){
            x=s.foodX; y=56+i*60; speed=55;
        }else if(fabsf(x-s.x)<8){
            swimToSide(s,i,x>120?-1:1);
        }
        float rush=t-rushAt;
        if(rush<2 && i!=leaving && !feeding)speed*=1+1.6f*clip(rush*6)*clip((2-rush)*4);
        float dx=x-s.x, dy=y-s.y;
        float factor=speed/sqrtf(dx*dx+dy*dy+64);
        float ease=clip(dt*(feeding?9.f:4.5f));
        s.vx+=(dx*factor-s.vx)*ease;
        s.vy+=(dy*factor-s.vy)*ease;
        s.x+=s.vx*dt; s.y+=s.vy*dt;
        s.phase+=dt*(2.4f+.032f*fabsf(s.vx));
        if(s.phase>628.31853f)s.phase-=628.31853f;
        if(feeding && fabsf(foodX-s.x)>2)s.dir=foodX>=s.x?1:-1;
        else if(!feeding && fabsf(s.vx)>6 && i!=leaving && t-s.biteAt>1.9f && (t<s.playAt || t-s.playAt>1.9f))
            s.dir=s.vx>0?1:-1;
        if(i==leaving && (s.x<-40 || s.x>280))replaceGuest(i,t);
        if(feeding){
            float noseX=s.x+s.dir*snout(s.pet)-foodX;
            float noseY=s.y+mouthY(s.pet)-foodY;
            if(noseX*noseX+noseY*noseY<13*13 && drop>.73f){
                s.ate=true; s.biteAt=t; ++s.meals;
                s.vx*=.24f; s.vy=24;
                swimToSide(s,i,s.x<120?1:-1);
            }
        }
        if(t-s.playAt>2)s.playAt=t+5+pick(41)*.1f;
    }
    #include "tank_moves.inl"
    // Tapered two-tone ribbons. Bend the tips more than the anchored roots.
    void grass(int x,int y,int h,int lean,float phase,Color shade,Color lit){
        int sway=wave(phase,6),last=x;
        for(int j=0;j<h;j++){
            int u=x+lean*j/h+(sway+wave(j*.083f+phase,5))*j*j/(h*h);
            int w=1+4*(h-j)/h+min2(j,h-j)/8;
            box(min2(u,last)-w/2,y-j,w+max2(u,last)-min2(u,last),1,shade);
            box(u-w/2,y-j,1+w/3,1,lit);
            last=u;
        }
    }
    void tankFloor(float t,bool front){
        // 6 套高对比荧光水藻与珊瑚配色，随摇晃或轮换切换，同时保持纯黑镂空背景
        struct ReefTheme { Color backShade, backLit, frontShade, frontLit, coralA, coralB, coralTip; };
        static constexpr ReefTheme themes[ReefCount]={
            {0x0b3947,0x168172,0x0d776a,0x5ed594,0xb44771,0xec6881,0xffab90}, // 翡翠海藻
            {0x0a3859,0x19a6c8,0x0e6b8a,0x5ff5ff,0xc93b4b,0xff6b57,0xffd080}, // 冰青热珊瑚
            {0x2b1457,0x7c3aed,0x521d8c,0xe879f9,0x1d4ed8,0x38bdf8,0xbef8ff}, // 星光紫藻
            {0x124228,0x2eb85c,0x1f7a3f,0xa3ff66,0xc93a7c,0xff7ab8,0xffd6eb}, // 翠莲荧光藻
            {0x0d2b66,0x2575fc,0x1557b0,0x70f8ff,0xb86b11,0xffb020,0xfff099}, // 深海金珊瑚
            {0x0c454a,0x20b2aa,0x17807a,0x66ffe0,0x9e32b8,0xe066ff,0xffccff}, // 霓虹薄荷藻
        };
        const auto& th=themes[reef%ReefCount];
        for(int side=-1;side<=1;side+=2){
            int base=120+side*(front?62:78);
            for(int j=-3;j<=3;j++){
                int h=front?22+(j*j*13+side*3)%15:59+(j*23+side*11)%37;
                grass(base+j*4,front?229:218,h,6*j,t*1.6f+j*.8f+side,
                      front?th.frontShade:th.backShade,front?th.frontLit:th.backLit);
            }
            if(!front)continue;
            for(int j=0;j<4;j++){
                int x=120+side*(79+j*7),y=207-(j*13+side*3)%18;
                int bend=side*(j*3-4);
                line(x,225,x+bend,y,th.coralA,5);
                line(x-1,218,x+bend-1,y,th.coralB,2);
                line(x+bend/2,y+14,x+bend+side*5,y+9,th.coralB,3);
                oval(x+bend,y,2,3,th.coralTip);
                oval(x+bend+side*5,y+8,1,2,th.coralTip);
            }
        }
        for(int i=0;i<27;i++){
            int x=(i*77+13)%240, d=(x<120?x:240-x);
            if(d>80 && (i%3 || !front))continue;
            int y=(front?232:217)+(i*13)%6-d/17;
            int w=4+(i*31)%10, h=w/2;
            oval(x,y,w,h,front?0x183047:0x0c2137);
            oval(x-1,y-2,w-2,h-1,front?0x315570:0x18364d);
            box(x-w/2,y-h-1,w/2,1,0x638792);
        }
    }
    void tankWater(const HdInput& in,float t){
        // 鱼缸统一采用纯黑底，在棱镜反射下呈现镂空透明效果，仅保留水藻、气泡与交互元素。
        for(int i=0;i<57600;i++)pixels[i]=0;
        tankFloor(t,false);
        for(int i=0;i<34;i++){
            int x=(i*113+19)%230+5+wave(t+i,4);
            int y=208-(int(in.t*(5+i%5))+i*47)%185;
            box(x,y,1,1,0x68e5ee,114+wave(t+i,88));
        }
        for(int i=0;i<14;i++){
            int y=211-(int(in.t*(20+i%5*5))+i*61)%195;
            int x=(i%2?190:34)+(i*23)%27+wave(t*2+i,5);
            tankBubble(x,y,2+i%4);
        }
        float air=in.t-airAt;
        if(air<4){
            for(int i=0;i<23;i++){
                int y=219-int(air*(77+i%7*9))+i*37%134;
                if(y>15 && y<220)tankBubble(20+i*31%200+wave(t*4+i,7),y,2+i%6);
            }
            for(int i=0;i<3;i++){
                int y=242-int(air*86)+i*40;
                if(y>2 && y<258)sprite<true>(Foam,46+74*i+wave(air*4+i,10),y,1,1,0);
            }
        }
    }
    void tankBubble(int x,int y,int r){
        ring(x,y,r,r,0x71ddf8,154);
        box(x-r/2,y-r+1,r>3?3:1,1,white);
        box(x+r/2,y+r-1,1,1,aqua);
    }
    void renderTank(const HdInput& in){
        float t=in.t, dt=clip(t-tankPrev,0,.15f);
        tankPrev=t;
        if(in.input!=Quiet){notice=in.input;noticeAt=t;}
        // Keep one extra request during a meal/exit. Repeated taps should
        // neither teleport falling food nor build a long backlog.
        if(in.input==Tap)mealQueued=true;
        if(in.input==DoubleTap)guestQueued=true;
        bool eating=false;
        for(const auto& s:fish){
            // Preserve the existing one-meal queue during descent, then
            // reserve the first 500 ms of the bite before replacing food.
            if((!s.ate && t-mealAt<4.3f) || t-s.biteAt<.50f)eating=true;
        }
        if(mealQueued && !eating){feedTank(t);mealQueued=false;}
        if(in.input==Shake)rushAt=t;
        if(in.showBg && (in.input==Shake || t>=changeAt))nextReef(t);
        if(in.input==Blow){
            airAt=t;
            for(int i=0;i<3;i++){
                Swimmer& s=fish[i];
                if(i==leaving)continue;
                if(s.pet==Totodile)evolvedAt=t;
                if((s.pet==Magikarp || s.pet==Squirtle) && t-mealAt>3.3f){
                    // Let the bubbles reach the pair before the shell spin and jump.
                    s.playAt=t+(s.pet==Squirtle?.75f:1.7f);
                    if(nextGuest<t+3.7f)nextGuest=t+3.7f;
                }
            }
        }
        int candidate=turnIndex;
        if(fish[candidate].pet==Totodile && evolved(t))candidate=(candidate+1)%3;
        const Swimmer& guest=fish[candidate];
        bool due=t>=nextGuest && t-mealAt>4.8f && trickFrame(guest.pet,trickAge(guest,t))<0;
        if(leaving<0 && (guestQueued || due)){
            guestQueued=false;
            leaving=candidate;
            turnIndex=(leaving+1)%3;
            nextGuest=t+10+pick(5);
            fish[leaving].dir=fish[leaving].x<120?-1:1;
        }
        // Range-reduce periodic scenery once per frame, not once per blade
        // of grass after an overnight run. Timers retain elapsed scene time.
        float decor=t<6283.1853f?t:fmodf(t,6283.1853f);
        tankWater(in,decor);
        for(int i=0;i<3;i++)swim(in,dt,i);
        for(int i=0;i<3;i++)for(int j=i+1;j<3;j++){
            Swimmer &a=fish[i], &b=fish[j];
            float dx=a.x-b.x, dy=a.y-b.y;
            if(dx*dx+dy*dy<60*60){
                float push=(sqrtf(60*60-dx*dx)-fabsf(dy))*.5f;
                if(dy>0)push=-push;
                a.y=clip(a.y-push,39,189);
                b.y=clip(b.y+push,39,189);
            }
        }
        float look=attention(in.pendingAge);
        for(int i=0;i<3;i++)drawSwimmer(i,t,look);
        tankTreats(t);
        tankFloor(decor,true);
        gestureFeedback(in,true);
    }

