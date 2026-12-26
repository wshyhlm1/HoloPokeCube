// Inside Habitat. The creek is drawn from primitives, leaving flash for both PNG poses.
    float millAngle=0;
    void stream(const HdInput& in,float foam){
        float t=in.t;
        if(!in.showBg){
            for(int i=0;i<57600;i++)pixels[i]=0;
            return;
        }
        int par=int(in.tilt*9);
        // 上半屏天空改为纯黑（棱镜镂空透明），保留月亮、星光、瀑布、树冠与下半屏溪流。
        for(int i=0;i<155*240;i++)pixels[i]=0;
        for(int j=155;j<240;j++){
            box(0,j,240,1,blend(0x44cfc8,0x12477c,(j-155)*3));
        }
        glow(150-par,58,42,0xffe095);oval(150-par,58,19,19,0xfff6ce);
        for(int i=0;i<9;i++){
            int u=i*36-22-par,v=120+wave(i*4.3f,18);
            oval(u,v,34,36,0x53aeaa);box(u-27,v,55,45,0x53aeaa);
        }
        // A moss shelf with a waterfall on the left bank.
        for(int i=0;i<12;i++){
            int u=22*i-4-par,v=115+wave(i*1.7f,14);
            box(u-13,v,26,156-v,0x286878);
            oval(u,v,19,13,0x247e70);oval(u,v-7,17,9,0x46a878);
            oval(u-2,v-11,11,4,0x8dcd73);
        }
        int falls=32-par;
        for(int j=0;j<79;j++){
            int r=14+j*j/680;
            box(falls-r,81+j,2*r,1,0x7edfde);
            box(falls-r,81+j,5,1,0xd7fdf0);
            box(falls+r-3,81+j,3,1,0x60bedd);
        }
        for(int i=0;i<10;i++){
            int v=82+(int(t*69)+i*37)%67;
            box(falls-12+(i*11)%24,v,2,8+i%4,white,158);
        }
        for(int i=0;i<9;i++)oval(falls-25+i*6,158+wave(t*4+i,2),9,5,0xbefff5);
        // Tree trunks and drooping branches frame the open sky.
        for(int s=-1;s<=1;s+=2){
            int u=120+116*s-2*par;
            line(u,152,u-5*s,14,0x253a4c,14);
            line(u,94,u-32*s,31,0x3c4650,7);
            for(int i=0;i<13;i++){
                int x=u-i*s*7,y=37-i*4+wave(i*8.7f,7);
                oval(x,y,23,21,0x13545d);oval(x-s*3,y-5,18,17,0x20816c);
                oval(x-7,y-14,16,9,0x46a967);
                if(i%3==1){
                    int w=wave(t*1.7f+i,3);
                    line(x,y+8,x+w,y+32,0x1e725d,2);
                    oval(x+w,y+32,3,6,0x4ebd7a);
                }
            }
            for(int i=0;i<8;i++)oval(u-s*i*9,151+i%3,10,5+i%5,0x245569);
        }
        for(int j=0;j<3;j++)for(int v=0;v<157;v++)
            box(110+j*30-v/2,v,7+j*3,1,cream,(157-v)/4);
        for(int i=0;i<32;i++){
            int x=(i*77+int(t*21))%270-15,y=162+i*33%77+wave(t*3+i,2);
            box(x,y,5+i%17,1+i%2,i%3==0?cream:0x82f5f1,74);
        }
        for(int i=0;i<11;i++){
            int x=(i*73+int(t*9))%251,y=56+i*41%94+wave(t*2+i,6);
            oval(x,y,1,1,cream);if(i%4==0)glint(x,y,3,cream);
        }
        for(int i=0;i<4;i++){
            int u=20+i*63,v=207+i*23%29+wave(t*1.6f+i,2);
            oval(u,v,21,6,0x195470);oval(u,v-3,20,6,0x35a785);oval(u-2,v-5,15,3,0x88cb77);
            if(i==0||i==3)petal(u+5,v-10,i?rose:cream);
        }
        if(foam>0)ring(120,187,40+int(foam*70),8+int(foam*11),aqua,194);
    }

    void waterWheel(float t,float drive){
        int x=198,y=129;
        line(x-15,166,x,y,0x633c42,7);line(x+15,166,x,y,0x633c42,7);
        for(int i=0;i<10;i++){
            float a=millAngle+i*.628319f;
            int dx=wave(a,26),dy=wave(a+1.57f,26);
            line(x,y,x+dx,y+dy,0x673747,5);line(x,y-1,x+dx,y+dy-1,0xf6ae62,2);
            line(x+dx-dy/5,y+dy+dx/5,x+dx+dy/5,y+dy-dx/5,0x70394a,6);
            line(x+dx-dy/5,y+dy+dx/5-1,x+dx+dy/5,y+dy-dx/5-1,0xffc470,3);
        }
        for(int r=20;r<=22;r++)ring(x,y,r,r,r==21?0xffcd78:0x763845);
        oval(x,y,7,7,0x733f45);oval(x,y,5,5,honey);oval(x,y,2,2,ink);
        ring(x,161,28+wave(t*4,4),5,cream,192);
        for(int j=0;j<9;j++){
            float f=fmodf(t*1.9f+j*.177f,1);
            oval(x+int(f*39),159-wave(f*3.14f,4+int(drive*(j+4))),2,2,white);
        }
    }

    void splashArc(int x,int y,float a,int size){
        for(int j=0;j<16;j++){
            float f=clip((a-j%4*.038f)*1.38f);
            if(f<=0 || f>=1)continue;
            int u=x+(j%2?-1:1)*(19+int((j*17%43+size)*f));
            int v=y-wave(f*3.14f,size+j*13%25);
            oval(u,v,2,4,aqua);oval(u,v-2,1,2,white);
        }
    }

    void renderCreek(const HdInput& in,float dt){
        float t=in.t,age=t-since,ea=t-evolvedAt;
        bool big=evolved(t)&&ea>=.50f&&ea<14.58f;
        float f=act==Idle?0:clip(age/duration),arc=sinf(f*3.141593f);
        float drive=act==Jet?clip(age*2)*clip((duration-age)*2):0;
        float dive=act==Skip?f*2:0,part=dive-int(dive);
        float jump=act==Skip?clip((part-.18f)*1.52f):0;
        float flight=sinf(jump*3.141593f);
        float bite=act==Chomp?fmodf(age,1.6f):0;
        float snap=act==Chomp?clip(1-fabsf(bite-.93f)*3):0;
        float bob=sinf(t*3);
        float aim=91+in.tilt*19+snap*27-drive*12;
        if(act==Skip)aim=97-44*cosf(dive*3.14159f);
        if(act==Reeds)aim+=wave(age*1.5f,16);
        if(act==Torrent)aim+=arc*14;
        moveX+=(aim-91-moveX)*clip(dt*8);
        int x=91+int(moveX),water=182+wave(t*3,2);
        int foot=water+6-int(flight*(big?64:66)+snap*23);
        if(act==Skip)foot+=int(27*(1-flight)*clip(arc*8));
        float scale=(big?1.06f:.84f)*(in.sleeping?.93f:1.f)*(1-.16f*flight);
        float tilt=.04f*bob-.16f*snap+.08f*drive;
        if(act==Skip)tilt+=jump*6.28318f;
        if(act==Reeds)tilt+=.13f*sinf(age*4);
        if(act==Torrent)foot-=int(arc*15);
        float squeeze=.022f*bob+.09f*snap+in.beat*.031f;
        float height=float(water+6-foot);
        easePose(t,x,height,tilt,squeeze,scale);
        foot=water+6-int(height);
        float look=attention(in.pendingAge);
        squeeze+=.08f*look;
        tilt-=.11f*look;
        float sx=scale*(1+squeeze),sy=scale*(1-squeeze*.65f);
        int y=foot-int(52*sy);
        if(act==Skip){
            // Leave room for the crest even at the widest point of a somersault.
            int safe=int((big?65:72)*(sx>sy?sx:sy))+3;
            x=max2(safe,min2(x,239-safe));
            y=max2(y,safe+(showNotice(t)?42:0));
        }
        millAngle+=dt*(.37f+drive*(big?6.8f:3.5f));
        stream(in,act==Torrent?arc:0);
        if(in.showBg||act==Jet)waterWheel(t,drive);
        if(big){
            for(int j=0;j<3;j++){
                int u=x+wave(ea*3+j*2.094f,53),v=y+wave(ea*3+j*2.094f+1.57f,48);
                glow(u,v,15,aqua);prize(7,u,v,t);
            }
        }
        if(act==Reeds){
            // Dragonfly perches on the snout, then takes off again.
            float land=clip((1-fabsf(f-.5f)*2)*1.65f);
            int u=x+29+int((1-land)*(48+wave(t*4,22)));
            int v=y-24-int((1-land)*(48+wave(t*3,19)));
            for(int s=-1;s<=1;s+=2)oval(u+s*6,v-3,6,3+wave(t*27,2),cream,220);
            line(u-9,v+2,u+5,v,0xe45c42,3);oval(u+5,v,3,3,honey);
        }
        oval(x,water+3,35-int(15*flight),6,0x0d3958,129);
        bool left=act==Skip && dive>=1;
        sprite(big?CROCONAW_TILE:TOTODILE_TILE,x,y,big!=left?sx:-sx,sy,tilt,
               act==Skip?water+1:240);
        int mouthX=x+(big?24:26),mouthY=y-(big?14:11);
        if(act==Chomp){
            if(bite<.93f){
                float k=1-bite/.93f;
                int u=mouthX+int(55*k),v=mouthY-int(36*k);
                int r=big?15:11;
                oval(u,v,r,r,0x97fdff,90);ring(u,v,r,r,white);oval(u-4,v-4,3,2,white);
            }else{
                float p=(bite-.93f)/.67f;
                int r=9+int(p*(big?61:33));
                ring(mouthX,mouthY,r,r,aqua,int(255*(1-p)));
                for(int j=0;j<9;j++)glint(mouthX+wave(j*.698f,r),mouthY+wave(j*.698f+1.57f,r),int(5*(1-p)),cream);
            }
        }
        if(drive>.01f){
            for(int j=0;j<32;j++){
                float k=fmodf(t*1.8f+j/32.f,1.f)*drive;
                int u=mouthX+int((187-mouthX)*k),v=mouthY+int((101-mouthY)*k)-wave(k*3.14f,big?31:19);
                int r=big?5:3;
                oval(u,v,r,r,0x29acfe);oval(u,v-2,r-1,2,j%3?0x7ffaff:white);
            }
            if(drive>.92f)splashArc(184,104,fmodf(t,1),big?27:12);
        }
        if(in.showBg || act==Skip || big){
            for(int j=-53;j<=53;j++){
                int v=water+wave(t*3+j*.12f,2);
                if(in.showBg)box(x+j,v,1,5,0x4cd8d6,188);
                box(x+j,v,1,1,0xb5fff7,210);
            }
            ring(x,water+2,48+wave(t*3,5),6,0x96fff4,191);
        }
        if(act==Skip){
            splashArc(x,water,part*duration*.5f,big?44:25);
            splashArc(x,water,(part-.81f)*duration*.5f,big?44:25);
        }
        if(act==Torrent || big){
            float a=act==Torrent?age:ea;
            for(int i=0;i<24;i++){
                float q=a*4+i*.26f;
                int u=x+wave(q,59),v=water-6+wave(q+1.57f,9)-wave(a*2+i*.58f,6);
                oval(u,v,5,2,i%3?aqua:white,212);
            }
        }
        if(evolved(t)){
            float d=fabsf(ea-(ea<10?.50f:14.58f));
            if(d<.5f){
                float k=clip(d*2);
                oval(x,y,56,56,cream,int(235*(1-k)*(1-k)));
                ring(x,y,11+int(k*74),11+int(k*74),white,int((1-k)*255));
                splashArc(x,water,.5f-d,68);
            }
        }
        if(in.sleeping)foreground(owner,in,0,x,y,foot,true);
        drawName(10,big?CROCONAW_TILE:TOTODILE_TILE,big,x,foot,t);
    }
