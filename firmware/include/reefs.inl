// Additional aquarium scenery is drawn directly into the shared RGB565 buffer.
    void fanCoral(int x,int y,int h,int side,Color c){
        for(int j=-2;j<=2;j++){
            int dx=side*j*h/6,dy=h-j*j*h/10;
            int u=x+dx,v=y-dy;
            line(x,y,u,v,blend(c,ink,68),6);
            line(x-1,y,u-1,v,c,3);
            for(int k=0;k<2;k++){
                int sign=(k?1:-1)*side;
                int a=u-dx*(k+1)/4,b=v+dy*(k+1)/4;
                line(a,b,a+sign*6,b-6,c,3);
                oval(a+sign*6,b-7,2,2,blend(c,cream,102));
            }
            oval(u,v,3,3,blend(c,cream,135));
        }
    }
    void shellPearl(int x,int y,float t){
        for(int j=-3;j<=3;j++){
            int u=x+j*6, v=y-20+j*j;
            line(x,y,u,v,0xd77385,7);
            oval(u,v,4,5,0xffb29b);
            line(x,y,u,v,0xffdbb0,3);
        }
        oval(x,y,22,6,0x943961);oval(x,y,18,4,0xff8e89);
        glow(x,y-5,16,cream);
        oval(x,y-5,7,7,0x9adfff);oval(x,y-7,6,5,0xfff5e7);
        glint(x-4,y-10,4+wave(t*4,2),white);
        ring(x,y,21,5,cream);
    }
    void jellyfish(int x,int y,int r,float t){
        glow(x,y,r*2,0xaa75ff);
        for(int j=-2;j<=2;j++){
            int u=x+j*r/3;
            for(int k=0;k<r*2;k++){
                int v=u+wave(t*3+j+k*.21f,3);
                box(v,y+k,1+(j%2==0),1,0xf8bfff,182-k*3);
            }
        }
        for(int j=0;j<=r;j++){
            int w=int(sqrtf(float(r*r-j*j)));
            box(x-w,y-j,w*2+1,1,blend(0x714fce,0xffacd5,j*255/r),212);
        }
        ring(x,y,r,3,0xffacee);
        for(int j=-2;j<=2;j++)oval(x+j*r/3,y,2,2,0xffdeed);
        oval(x-r/3,y-r/2,3,2,cream);
    }
    void lotus(int x,int y,float t){
        int v=y+wave(t*1.4f+x,2);
        oval(x,v,25,6,0x167060);oval(x-2,v-2,22,5,0x76c586);
        for(int i=-2;i<=2;i++){
            int u=x+i*6,h=v-18+3*i*i;
            line(x,v-3,u,h,0xf57ba1,7);
            oval(u,h,4,6,0xffb2c9);
            line(x,v-4,u,h-3,0xffebdc,2);
        }
        oval(x,v-5,6,3,honey);
    }
    void lagoonWater(float t,float tilt){
        // Native byte-swapped LCD pixels. Refract the surface, leave the seabed still.
        const uint16_t* bg=reinterpret_cast<const uint16_t*>(atlas+LAGOON_OFFSET);
        for(int y=0;y<240;y++){
            int shift=y<96?int((3*tilt+3*sinf(t*2.3f+y*.16f))*(96-y)/96):0;
            int lo=max2(0,-shift),hi=min2(240,240-shift);
            const uint16_t* row=bg+240*y;
            uint16_t* dst=pixels+240*y;
            for(int x=0;x<lo;x++)dst[x]=row[0];
            for(int x=lo;x<hi;x++)dst[x]=row[x+shift];
            for(int x=hi;x<240;x++)dst[x]=row[239];
        }
        for(int j=0;j<11;j++){
            int x=18+19*j+wave(t+j,6),y=9+(13*j)%32+wave(2*t+j,2);
            glint(x,y,wave(t*2.4f+j*1.4f,4),cream);
        }
        for(int j=0;j<8;j++){
            int x=82+(43*j)%91+wave(t+j,9),y=194+(17*j)%41;
            line(x-6,y,x+6,y+wave(t+j,3),cream,2,60+wave(t*2+j,55));
        }
    }
    void sunkenCourt(float t,bool front){
        if(!front){
            // Distant arch and broken colonnades.
            for(int i=0;i<4;i++){
                int x=40+53*i;
                for(int j=-26;j<=26;j++){
                    int y=148-int(sqrtf(float(676-j*j)));
                    box(x+j,y,1,150-y,0x143859);
                    box(x+j,y,1,2,0x24577a);
                    int h=22*22-j*j;
                    if(h>0)box(x+j,149-int(sqrtf(float(h))),1,70,0x0a2041);
                }
                box(x-31,148,9,55,0x174368);
                box(x-33,146,13,3,0x275877);
            }
            for(int j=0;j<4;j++){
                int x=j<2?14+35*j:225-35*(j-2),y=84+(j*47)%73;
                for(int k=y;k<215;k+=17){
                    box(x-9,k,19,16,0x1f4567);box(x-8,k,4,16,0x346581);
                    box(x+5,k,3,16,0x102947);
                }
                for(int k=0;k<3;k++){
                    box(x-14+k*2,y+k*4,29-k*4,4,0x2e6490);
                    box(x-14+k*2,y+k*4,29-k*4,1,0x73bdcf);
                }
                for(int k=-2;k<=2;k++)
                    line(x+4*k,y,x+4*k+wave(t+k,2),y+8+(k*k*7)%19,0x228776,2);
            }
            for(int j=0;j<15;j++){
                int x=j*18,y=218+wave(j*.6f,5);
                oval(x,y,21,22,0x14264a);oval(x-3,y-7,17,12,0x21486a);
            }
            box(0,216,240,24,0x122244);
            return;
        }
        for(int j=0;j<12;j++){
            int x=j*23,y=222+(j*11)%20;
            oval(x,y,18,9,0x203663);oval(x-2,y-5,15,5,0x395885);
        }
        // A glowing chest. The lid lifts and gold motes escape.
        int y=211-wave(t*1.8f,4);
        glow(120,213,29,0xffae27);
        box(101,y-10,38,12,0x773747);box(101,y-10,38,3,honey);
        box(104,y-6,32,6,0x361e3c);
        for(int j=0;j<10;j++){
            int x=106+(j*17)%31;
            oval(x,213+(j*7)%5,4,3,honey);box(x-2,211+(j*7)%5,4,1,cream);
            if(j<5)glint(x,208-int(t*17+j*5)%25,2+wave(t*3+j,2),honey);
        }
        box(100,216,40,14,0x8d3740);box(100,216,40,3,0xffd16a);
        box(100,228,40,2,0xe28136);
        for(int j=-1;j<=1;j++)box(118+j*14,218,5,11,0xf7aa46);
        box(116,217,9,7,honey);oval(120,220,2,2,ink);
        for(int side=-1;side<=1;side+=2){
            fanCoral(120+side*97,232,39,side,0x8154c4);
            for(int j=0;j<4;j++)grass(120+side*(73+j*3),233,20+6*j,side*(5*j-8),t+j,0x12636f,0x41e0c6);
        }
    }
    void reefArt(float t,bool front){
        if(reef==Ruins)sunkenCourt(t,front);
        else if(reef==Coral){
            if(!front){
                for(int j=0;j<9;j++)
                    oval(j*31,210,36,37+(j*17)%33,0x0c4264);
                for(int x=0;x<240;x++){
                    int y=207+wave(x*.045f,6);
                    box(x,y,1,240-y,0xc79071);box(x,y,1,6,0xffcf8c);
                    box(x,y+1,1,1,cream);
                }
                for(int i=0;i<70;i++)
                    box((i*71)%240,216+i*13%24,1+i%3,1,i%2?0x946067:0xffdc99);
                fanCoral(16,213,66,1,0xff775e);fanCoral(220,215,53,-1,0xfe9976);
            }else{
                fanCoral(41,229,31,-1,0xdd4c73);fanCoral(203,225,23,1,0xf28a42);
                shellPearl(146,229,t);
                for(int j=0;j<5;j++)
                    line(84,222,84+wave(j*1.257f,10),222+wave(j*1.257f+1.57f,7),0xe75539,4);
                oval(84,221,2,2,honey);
            }
        }else if(reef==JellyReef){
            if(!front){
                for(int j=0;j<3;j++){
                    float a=t*.64f+j*2;
                    jellyfish(32+j*88+wave(a*.7f,14),65+j*29+wave(a,22),13+j*2+wave(a*4,2),a);
                }
                for(int i=0;i<21;i++){
                    int h=23+(i*37)%37+wave(i*1.41f,11);
                    oval(12*i,234,22,h,0x211844);
                }
            }else{
                for(int i=0;i<14;i++){
                    int x=(i*43)%240,y=230+i%3*3;
                    int h=11+(i*19)%21;
                    for(int j=0;j<h;j++){
                        int w=min2(5,(h-j)/2);
                        int u=x+(i%2?-1:1)*j/4;
                        box(u-w,y-j,w+1,1,0x345599);
                        box(u+1,y-j,w,1,0x8171f3);
                    }
                    glint(x+(i%2?-1:1)*h/4,y-h,3+wave(i+t*3,2),aqua);
                }
            }
        }else{
            if(!front){
                for(int j=0;j<6;j++){
                    int x=j*46+wave(t*.8f+j,4);
                    oval(x,16,18+j%2*6,4,0x024834);
                    oval(x-4,15,14,2,0x76cb83);
                    for(int k=0;k<21+j%3*7;k++)
                        box(x+wave(t+j+k*.14f,3),18+k,1,1,0xa2e59a,130-k*3);
                }
                for(int i=0;i<13;i++){
                    int x=12+(i*53)%218+wave(i+t,8),y=23+(int(t*16)+i*53)%190;
                    oval(x,y,3,1,0xffabc5,182);
                }
                for(int j=0;j<10;j++){
                    int x=j*27;
                    oval(x,224,27,26+j*11%20,0x0f484b);
                    if(j<3 || j>6)grass(x,215,50+j*13%33,18-j*4,j+t,0x21644c,0x66b37c);
                }
            }else{
                for(int j=0;j<8;j++){
                    int x=j*34;
                    oval(x,232,29,12,0x143948);oval(x-3,224,19,5,0x388269);
                }
                lotus(38,222,t);lotus(185,231,t);
                for(int i=0;i<8;i++)glint(10+i*32,212+wave(i+t,12),3+wave(t*2+i,2),honey);
            }
        }
    }
