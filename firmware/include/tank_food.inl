// Included by aquarium.inl. Keep a recognizable silhouette at 16–22 LCD pixels.
    enum Snack { RiceBall, Melon, StarCookie, Carrot, Sundae, FriedEgg, Candy, Strawberry, SnackCount };
    static Color snackColor(int kind){
        const Color colors[]={cream,0xff5652,honey,0xff912a,0xff9fc6,white,0xcba2ff,0xff3659};
        return colors[kind];
    }
    void goldStar(int x,int y,int r){
        for(int j=0;j<5;j++){
            float a=j*1.25664f;
            int u=wave(a,r),v=wave(a-1.5708f,r);
            line(x,y+1,x+u,y+v+1,0xad521b,r/2+1);
        }
        oval(x,y,r*2/3,r*2/3,honey);
        for(int j=0;j<5;j++){
            float a=j*1.25664f;
            line(x,y,x+wave(a,r),y+wave(a-1.5708f,r),0xffdf47,r/2);
        }
        box(x-2,y-2,3,2,cream);
    }
    void snack(int kind,int x,int y,float t){
        glow(x,y,13,snackColor(kind));
        switch(kind){
        case RiceBall:
            for(int i=-8;i<=7;i++){
                int w=min2(9,3+(i+8)*3/5)-(i>5?i-5:0);
                box(x-w-1,y+i,2*w+3,2,ink);
                box(x-w,y+i,2*w+1,1,i>4?0xd2dfe5:white);
            }
            box(x-4,y,9,8,0x123538);box(x-3,y+1,2,5,0x328e73);
            box(x-2,y-5,2,2,0xff6546);box(x+2,y-4,2,2,honey);break;
        case Melon:
            for(int j=0;j<14;j++){
                int w=j*3/4;
                box(x-w-1,y-8+j,w*2+3,1,cream);
                box(x-w,y-8+j,w*2+1,1,0xff3d58);
            }
            for(int j=-10;j<=10;j++){
                int v=y+6-j*j/35;
                box(x+j,v,1,5,0x18a155);box(x+j,v,1,2,0xc8ff84);
            }
            box(x-4,y,2,3,ink);box(x,y-4,2,2,ink);box(x+3,y+1,2,2,ink);break;
        case StarCookie:
            goldStar(x,y,9);box(x-3,y,2,2,ink);box(x+2,y,2,2,ink);break;
        case Carrot:
            for(int j=0;j<3;j++)line(x+3,y-5,x+2+j*4,y-12+j*2,j==1?0x61f065:0x23aa59,3);
            for(int j=0;j<14;j++){
                int w=6-j*3/7,u=x+3-j*2/3;
                box(u-w,y-5+j,w*2+1,1,0xf4771c);box(u-w,y-5+j,w+1,1,j%4?0xffb53e:0xf48c27);
            }
            box(x,y-4,4,2,cream);break;
        case Sundae:
            for(int j=0;j<12;j++)box(x-6+j/2,y+j,13-2*(j/2),1,j%3?0xffc657:0xc27938);
            oval(x,y-3,8,6,0xff89b6);oval(x-3,y-3,5,5,0xffccda);
            oval(x+1,y-8,5,3,cream);oval(x+2,y-11,2,2,0xf5244a);break;
        case FriedEgg:
            oval(x-4,y+1,7,6,cream);oval(x+4,y-1,7,7,white);oval(x,y-1,8,6,white);
            oval(x,y,5,5,0xff8515);oval(x,y-1,5,4,0xffcf19);box(x-2,y-3,3,2,white);break;
        case Candy:
            for(int d=-1;d<=1;d+=2)for(int j=0;j<6;j++)
                box(x+d*(6+j),y-j,1,2*j+1,j<3?0xa571ff:0xffbbff);
            oval(x,y,7,7,0x8149db);oval(x,y-1,6,6,0xe581ff);
            line(x-5,y+2,x-1,y-6,white,2);line(x,y+5,x+5,y-4,white,2);break;
        case Strawberry:
            oval(x,y-1,8,7,0xfa2144);oval(x,y+3,6,5,0xff375b);
            for(int j=-1;j<=1;j++){
                line(x,y-5,x+j*6,y-9+j*j,0x77e54b,3);
                box(x+4*j-1,y-2,2,2,cream);box(x+3*j-1,y+3,2,2,honey);
            }
            break;
        }
        glint(x+8,y-8,2+wave(t*7,2),white);
    }
    static float dropTime(int i,float age){return age-i*.15f;}
    static float treatX(const Swimmer& s,float drop){
        int swing=s.food==Candy || s.food==StarCookie?10:5;
        return s.foodX+swing*sinf(drop*4+s.food);
    }
    static float treatY(const Swimmer& s,float drop){
        // Light snacks flutter. A missed first pass settles just above the sand.
        float speed=s.food==RiceBall || s.food==FriedEgg?61:51;
        float sink=clip(drop-.48f,0,4);
        return clip(17+sink*speed+3*sinf(drop*6+s.food),12,170);
    }
    void tankTreats(float t){
        for(int i=0;i<3;i++){
            Swimmer& s=fish[i];
            float drop=dropTime(i,t-mealAt);
            if(s.ate || drop<0 || drop>=4 || i==leaving)continue;
            int u=int(treatX(s,drop)),v=int(treatY(s,drop));
            if(drop<.53f){
                float f=drop/.53f;
                if(f<.7f)sprite<true>(Ripple,s.foodX,15,.45f+.38f*f,.38f-.24f*f,0);
                ring(s.foodX,13,4+int(f*21),2+int(f*3),aqua,int(250*(1-f)));
                for(int side=-1;side<=1;side+=2)
                    oval(s.foodX+side*int(f*15),13-wave(f*3.14f,10),1,2,white);
            }
            if(drop>.35f)tankBubble(u+wave(drop*6,5),v-13,2);
            snack(s.food,u,v,t);
        }
    }
