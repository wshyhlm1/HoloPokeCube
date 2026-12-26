// The action sheet has its own key poses and waterlines. Hold the apex and
// recovery, but cycle the four rotating shell frames twice before surfacing.
    static int trickFrame(int pet,float age){
        if(age<0 || age>=1.9f)return -1;
        if(pet==Magikarp){
            const float end[]={.16f,.36f,.56f,.86f,1.08f,1.29f,1.55f};
            int i=0;
            while(i<7 && age>=end[i])++i;
            return Leap+i;
        }
        if(pet==Squirtle){
            if(age<.55f)return FloatShell+(age>=.24f);
            if(age<1.43f)return FloatShell+2+(int((age-.55f)*9.1f)%4);
            return FloatShell+6+(age>=1.63f);
        }
        return -1;
    }
    static float trickAge(const Swimmer& s,float t){
        float bite=t-s.biteAt;
        if(bite<2.1f)return (s.meals&1)?bite-.14f:-1;
        return t-s.playAt;
    }
    void swimmerReaction(const Swimmer& s,int x,int y,float bite){
        int d=s.dir, u=x+d*snout(s.pet),v=y+mouthY(s.pet);
        if(bite<.48f)for(int j=0;j<7;j++){
            float angle=.898f*j;
            int r=4+int(48*bite),a=u+wave(angle,r),b=v+wave(angle+1.57f,r)+int(bite*bite*48);
            oval(a,b,bite<.3f?2:1,1,j%2?cream:snackColor(s.food));
        }
        if(bite<.12f || bite>1.75f)return;
        float f=(bite-.12f)/1.63f;
        int h=max2(12,y-27-int(24*f));
        int side=x>120?-1:1;
        bool odd=s.meals&1;
        switch(s.pet){
        case Magikarp:
            if(odd){
                if(f>.67f)sprite<true>(Spray,x,y+10,1.6f*f,1.1f*f,0);
            }else for(int j=0;j<3;j++)goldStar(x+wave(f*6.28f+j*2.094f,23),h+wave(f*6.28f+j*2.094f+1.57f,6),6);
            break;
        case Squirtle:
            if(!odd)for(int j=0;j<3;j++){
                int r=4+int(f*9)+j*2;
                tankBubble(u+d*(10+j*10)+wave(f*7+j,4),v-int((27+j*10)*f),r);
            }
            break;
        case Mudkip:
            if(odd)sprite<true>(Surf,x-d*22,y+9,.83f*d,.83f,-.22f*d);
            else sprite<true>(Foam,x+side*22,h+6,.9f,.9f,0);
            break;
        case Vaporeon:
            for(int j=0;j<5;j++){
                float a=f*6.28f+j*1.257f;
                int u=x+wave(a,33),v=y+wave(a+1.57f,odd?16:32);
                if(odd)tankBubble(u,v,4+j%3);
                else glint(u,v,5,aqua);
            }
            break;
        case Totodile:
            if(odd){
                for(int j=0;j<4;j++){
                    float a=f*6.28f+j*1.57f;
                    glint(x+wave(a,32),y+wave(a+1.57f,28),5,honey);
                }
            }else for(int j=0;j<7;j++){
                float a=fmodf(f*2+j*.14f,1.f);
                int px=u+d*int(a*42),py=v-wave(a*3.14f,23);
                oval(px,py,3,3,0x25aeff);oval(px-1,py-1,2,1,white);
            }
            break;
        case Lapras:
            if(odd)for(int j=-1;j<=1;j++)note(x+j*15,h+wave(j+f*6,5),j?rose:cream);
            else prize(3,x+side*22,h+2,f);
            break;
        case Psyduck:
            if(odd){
                int a=x+wave(f*7,6);
                line(a-5,h-4,a-3,h-8,honey,3);line(a-3,h-8,a+3,h-8,honey,3);
                line(a+3,h-8,a+5,h-3,honey,3);
                line(a+5,h-3,a,h+3,honey,3);oval(a,h+8,2,2,honey);
            }else for(int j=-1;j<=1;j++)goldStar(x+j*17,h+wave(f*8+j,4),6);
            break;
        case Slowpoke:
            if(odd)heart(x+wave(f*6,6),h,rose);
            else for(int j=0;j<2;j++){
                int a=x+side*(14+11*j),b=h+7-9*j;
                box(a,b,8,2,cream);line(a+7,b,a,b+7,cream,2);box(a,b+7,8,2,cream);
            }
            break;
        }
    }
    void drawSwimmer(int i,float t,float look){
        Swimmer& s=fish[i];
        bool big=s.pet==Totodile && evolved(t) && t-evolvedAt>.4f;
        float bite=t-s.biteAt, play=trickAge(s,t);
        int frame=i==leaving?-1:trickFrame(s.pet,play);
        int d=s.dir,x=int(s.x),y=int(s.y)+wave(s.phase,3);
        float pitch=d*(clip(s.vy*.005f,-.27f,.27f)+.06f*sinf(s.phase));
        if(i!=leaving){
            y-=int(look*(5+i));
            pitch-=d*.13f*look;
        }
        float turn=.87f+.13f*clip(fabsf(s.vx)*.08f);
        float snap=sinf(clip(bite*2.2f)*6.28318f)*(1-clip(bite*2.2f));
        float arc=play>0 && play<1.9f && i!=leaving?sinf(play*1.65347f):0;
        if(t-rushAt<2 || fabsf(s.vx)>74){
            for(int j=0;j<3;j++){
                int u=x-d*(23+7*j),v=y+wave(s.phase*2+j*2,10);
                line(u,v,u-9*d,v+1,aqua,2,170-j*30);
            }
        }
        if(frame>=0){
            if(s.pet==Magikarp){
                // The arc is in the source. Leave the splash anchored below the fish.
                sprite<true>(frame,x+d*poseOrigin[frame][0],y-7+poseOrigin[frame][1],d,1,0);
                if(frame==Leap+7 || frame==Leap){
                    float f=frame==Leap?play*6:(play-1.55f)*2.8f;
                    ring(x,y+21,23+int(f*18),4+int(f*4),aqua,int(225*(1-f)));
                }
            }else{
                bool spin=frame>=10 && frame<=13;
                float yaw=spin?.12f*sinf(21*play):0;
                sprite<true>(frame,x+d*poseOrigin[frame][0]+wave(play*6.6f,5),
                             y+poseOrigin[frame][1]-wave(play*3.306f,4),d,1,yaw);
            }
        }else{
            y-=wave(clip(bite*1.8f)*3.14159f,6);
            if(s.pet==Magikarp){
                pitch+=d*(.24f+.09f*sinf(s.phase*2));
                if(!(s.meals&1) && bite<1.2f)pitch+=d*6.28318f*clip((bite-.12f)/1.08f);
            }else if(s.pet==Mudkip || s.pet==Vaporeon){
                y-=int(12*arc);
                pitch+=d*(.14f*sinf(s.phase)+arc*.4f);
                if(arc>.1f && bite>2){
                    if(s.pet==Mudkip){
                        for(int j=0;j<4;j++)tankBubble(x-d*(17+6*j),y+8+wave(play*5+j,7),2+j);
                    }else{
                        ring(x,y+13,12+int(24*arc),5+int(8*arc),aqua,int(192*arc));
                        glint(x+wave(play*6,31),y+13+wave(play*6+1.57f,11),int(6*arc),white);
                    }
                }
            }else if(s.pet==Psyduck || s.pet==Slowpoke){
                pitch+=arc*.24f*sinf(10*play);
                if(arc>.2f && bite>2 && s.pet==Slowpoke){
                    int r=int(10*arc);
                    tankBubble(x+19*d,y+2-r,r);
                }
            }else if(s.pet==Totodile || s.pet==Lapras){
                y-=int(10*arc);
                pitch-=d*arc*.24f;
                if(arc>.25f && bite>2 && s.pet==Lapras)
                    note(x+23*d,y-19-int(play*9),cream);
            }
            float sx=d*turn*(1+.16f*snap), sy=1-.15f*snap;
            if(s.pet==Slowpoke || s.pet==Lapras || big){
                int key=big?CROCONAW_TILE:s.pet==Slowpoke?4:8;
                float k=s.pet==Slowpoke?.60f:.63f;
                sprite(key,x,y,(s.pet==Slowpoke?-k:k)*sx,k*sy,pitch);
            }else{
                int key=s.pet==Magikarp?KarpSwim:s.pet==Squirtle?TurtleSwim:
                        s.pet==Mudkip?MudSwim:s.pet==Vaporeon?FinDive:
                        s.pet==Totodile?CrocSwim:DuckSplash;
                int native=s.pet==Magikarp || s.pet==Squirtle || s.pet==Psyduck?1:-1;
                float k=s.pet==Vaporeon || s.pet==Psyduck?.91f:1.f;
                sprite<true>(key,x,y,k*native*sx,k*sy,pitch);
            }
        }
        if(bite<1.8f)swimmerReaction(s,x,y,bite);
        if(s.pet==Totodile && evolved(t)){
            float age=t-evolvedAt;
            if(age<.85f || age>14.4f){
                float f=age<.85f?age/.85f:(age-14.4f)/.6f;
                int r=5+int(31*f);
                for(int j=0;j<9;j++)glint(x+wave(j*.698f+t,r),y+wave(j*.698f+t+1.57f,r),3,cream);
                oval(x,y,31,31,aqua,int(166*sinf(f*3.14159f)));
            }
        }
    }
