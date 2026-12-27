#pragma once
#include <stdint.h>
#include "habitat_index.h"
#ifdef __wasm__
extern "C" float sinf(float), cosf(float), sqrtf(float), fmodf(float,float), fabsf(float);
#else
#include <math.h>
#endif

#include "life.h"
#include "gesture_labels.h"
#include "name_labels.h"
#include "opening_title.h"
struct HdInput {
    Gesture input=Quiet;
    Life::Hit first;
    float pendingAge=-1;
    int flipProgress=0;
    bool rearming=false;
    float t             = 0.0f;  // 当前场景秒数
    float tilt          = 0.0f;  // 左右倾斜 (-1..+1)
    float lift          = 0.0f;  // 前后俯仰 (-1..+1)
    float sound         = 0.0f;  // 麦克风响度 (0..1)
    float beat          = 0.0f;  // 音乐鼓点瞬时脉冲 (0..1)
    float gust          = 0.0f;  // 吹气强度 (0..1)
    float waterTilt     = 0.0f;  // 拉普拉斯物理弹簧海面倾角 (-1..+1)
    float skill         = 0.0f;  // 大招/变身/进化/结冰/水枪/怒气剩余强度 (0..1)
    float feed          = 0.0f;  // 投喂/摸头/戴墨镜开心动画 (0..1)
    float shellder      = 0.0f;  // 呆呆兽尾巴被大舌贝咬住 (0 或 1)
    float transition    = 0.0f;  // 切精灵精灵球闪光转场 (0..1)
    int   subForm       = 0;     // 百变怪 0..10 (全员11形态!) / 伊布 0..3
    bool  sleeping      = false; // 串口休眠
    bool  showBg        = true;  // true=3D微缩动漫情景背景, false=纯黑全息棱镜底
};


// A transparent sprite atlas, the scene art and all effects share the LCD's one RGB565 buffer.
struct Habitat : Life {
    using Color=uint32_t;
    uint16_t* pixels;
    const uint32_t* atlas;
    Habitat(uint16_t* p,const uint32_t* a):pixels(p),atlas(a){}
    static int min2(int a,int b){return a<b?a:b;}
    static int max2(int a,int b){return a>b?a:b;}
    static float clip(float x,float l=0,float h=1){return x<l?l:x>h?h:x;}
    // Quarter-wave lookup for integer pixel offsets. Keep the full-precision
    // trigonometry for sprite transforms and physics.
    static int wave(float phase,int a){
        static const int16_t quarter[]={
            0,201,402,603,804,1005,1205,1406,1606,1806,2006,2205,2404,2603,2801,2999,
            3196,3393,3590,3786,3981,4176,4370,4563,4756,4948,5139,5330,5520,5708,5897,6084,
            6270,6455,6639,6823,7005,7186,7366,7545,7723,7900,8076,8250,8423,8595,8765,8935,
            9102,9269,9434,9598,9760,9921,10080,10238,10394,10549,10702,10853,11003,11151,11297,11442,
            11585,11727,11866,12004,12140,12274,12406,12537,12665,12792,12916,13039,13160,13279,13395,13510,
            13623,13733,13842,13949,14053,14155,14256,14354,14449,14543,14635,14724,14811,14896,14978,15059,
            15137,15213,15286,15357,15426,15493,15557,15619,15679,15736,15791,15843,15893,15941,15986,16029,
            16069,16107,16143,16176,16207,16235,16261,16284,16305,16324,16340,16353,16364,16373,16379,16383,
            16384,
        };
        if(fabsf(phase)>32768.f)phase=fmodf(phase,6.283185307f);
        unsigned i=unsigned(int(phase*81.48733f))&511;
        int v=quarter[(i&128)?128-(i&127):i&127];
        return ((i&256)?-v:v)*a/16384;
    }
    static constexpr Color cream=0xfff3c8,white=0xffffff,honey=0xffcb52,aqua=0x71f6ff,
        rose=0xff879c,ink=0x191632,leaf=0x62c980;
    static Color tint(int pet){
        const Color c[]={0xffdd55,0xff9fb4,0xf3abff,0x76ecff,0xcdaaff,0xab92ff,0xffadc7,0x62ffff,0xff88ce,0xff6848,0x83fff3};
        return c[pet];
    }
    static uint16_t rgb(Color c){
        uint16_t u=((c>>8)&0xf800)|((c>>5)&0x7e0)|((c>>3)&31);
        return (u<<8)|(u>>8);
    }
    // 轻量级色相保护自然饱和度增强，用于程序化绘制色值，与离线素材观感一致
    static Color vivid(Color c){
        int r=(c>>16)&255, g=(c>>8)&255, b=c&255;
        int mx=max2(r,max2(g,b)), mn=min2(r,min2(g,b));
        if(mx<=16 || mx==mn)return c;
        int luma=(r*54+g*183+b*19)>>8;
        int curSat=((mx-mn)<<8)/mx;
        int gain=292+((68*(256-curSat))>>8); // 256 = 1.0x
        int dr=r-luma, dg=g-luma, db=b-luma;
        auto cap=[&](int d){
            if(d>0){int gm=((255-luma)<<8)/d; if(gm<gain)gain=gm;}
            else if(d<0){int gm=(luma<<8)/(-d); if(gm<gain)gain=gm;}
        };
        cap(dr); cap(dg); cap(db);
        if(gain<256)gain=256;
        int nr=luma+((dr*gain)>>8), ng=luma+((dg*gain)>>8), nb=luma+((db*gain)>>8);
        nr=nr<0?0:nr>255?255:nr; ng=ng<0?0:ng>255?255:ng; nb=nb<0?0:nb>255?255:nb;
        return (Color(nr)<<16)|(Color(ng)<<8)|Color(nb);
    }
    static Color read(uint16_t c){
        uint32_t v=((c&255)<<8)|(c>>8);
        return ((v&0xf800)<<8)|((v&0x7e0)<<5)|((v&31)<<3);
    }
    static Color blend(Color a,Color b,unsigned f){
        return ((((a&0xff00ff)*(256-f)+(b&0xff00ff)*f)>>8)&0xff00ff)
             | ((((a&0x00ff00)*(256-f)+(b&0x00ff00)*f)>>8)&0xff00);
    }
    #ifdef __riscv
    __attribute__((optimize("O3")))
    #endif
    void box(int x,int y,int w,int h,Color c,int opacity=256) {
        int l=max2(x,0),r=min2(x+w,240),b=min2(y+h,240);
        if(l>=r || opacity<=0)return;
        c=vivid(c);
        uint16_t solid=rgb(c);
        for(int j=max2(y,0);j<b;j++){
            uint16_t* dst=pixels+j*240+l;
            if(opacity>=256){
                for(int k=0;k<r-l;k++)dst[k]=solid;
            }else{
                for(int k=l;k<r;k++,dst++)*dst=rgb(blend(read(*dst),c,opacity));
            }
        }
    }
    void oval(int x,int y,int w,int h,Color c,int opacity=256){
        if(w<0||h<0)return;
        int r=w;
        for(int j=0;j<=h;j++){
            // Integer ellipse equation. Radius decreases monotonically.
            while(unsigned(r*r)*unsigned(h*h)>unsigned(w*w)*unsigned(h*h-j*j))--r;
            box(x-r,y+j,2*r+1,1,c,opacity);
            if(j)box(x-r,y-j,2*r+1,1,c,opacity);
        }
    }
    void line(int x,int y,int X,int Y,Color c,int size=1,int a=256){
        int dx=X-x,dy=Y-y,n=max2(dx<0?-dx:dx,dy<0?-dy:dy);
        if(!n){box(x,y,size,size,c,a);return;}
        for(int j=0;j<=n;j++)box(x+dx*j/n-size/2,y+dy*j/n-size/2,size,size,c,a);
    }
    void ring(int x,int y,int w,int h,Color c,int a=256) {
        if(w<1||h<1)return;
        int prev=w,r=w;
        for(int j=0;j<=h;++j){
            while(unsigned(r*r)*unsigned(h*h)>unsigned(w*w)*unsigned(h*h-j*j))--r;
            for(int side=-1;side<=1;side+=2){
                box(x+r,y+j*side,prev-r+1,1,c,a);
                box(x-prev,y+j*side,prev-r+1,1,c,a);
            }
            prev=r;
        }
    }
    void glint(int x,int y,int r,Color c){
        if(r<1)return;
        box(x-r,y,2*r+1,1,c);box(x,y-r,1,2*r+1,c);
        if(r>2) oval(x,y,2,2,c);
        box(x,y,1,1,white);
    }
    void glow(int x,int y,int r,Color c){
        oval(x,y,r,r,c,22);oval(x,y,r*2/3,r*2/3,c,34);
        oval(x,y,r/3,r/3,c,110);
    }
    // Packed RGBA from flash. Fixed-point interpolation with premultiplied coverage.
    static inline uint32_t lerp(uint32_t a,uint32_t b,unsigned f){
        constexpr uint32_t m=0xff00ff;
        uint32_t lo=a&m,hi=(a>>8)&m;
        return ((((lo<<8)+((b&m)-lo)*f)>>8)&m)
             | (((hi<<8)+(((b>>8)&m)-hi)*f)&0xff00ff00);
    }
    static inline uint32_t sample4(const uint32_t* p,int w,unsigned u,unsigned v){
        return lerp(lerp(p[0],p[1],u),lerp(p[w],p[w+1],u),v);
    }
    static inline uint16_t rgba565(uint32_t rgba){
        // Direct byte-swapped RGB565 from the atlas' little-endian RGBA.
        return (rgba&0xf8)|((rgba>>13)&7)|((rgba<<3)&0xe000)|((rgba>>11)&0x1f00);
    }
    #ifdef __riscv
    __attribute__((optimize("O3")))
    #endif
    void backdrop(int pet,const HdInput& in) {
        if(!in.showBg){for(int i=0;i<57600;i++)pixels[i]=0;return;}
        const uint8_t* p=reinterpret_cast<const uint8_t*>(atlas+tiles[47+pet].offset);
        // Horizontal interpolation is shared by all rows using this scanline.
        uint32_t rows[2][240], unpacked[120];
        int loaded=-1;
        // Leave a safe sampling border for parallax even at full tilt.
        const int sx=1280+int(950*in.tilt),sy=1280+int(750*in.lift);
        for(int y=0;y<240;y++){
            unsigned v=sy+y*116;
            int top=v>>8;
            if(!y)loaded=top-1;
            while(loaded<=top){
                ++loaded;
                const uint8_t* src=p+360*loaded;
                for(int i=0;i<120;i++,src+=3)
                    unpacked[i]=src[0]|(src[1]<<8)|(src[2]<<16);
                uint32_t* expanded=rows[loaded&1];
                for(int x=0,u=sx;x<240;x++,u+=116)
                    expanded[x]=lerp(unpacked[u>>8],unpacked[(u>>8)+1],u&255);
            }
            const uint32_t* row=rows[top&1];
            const uint32_t* next=rows[1-(top&1)];
            for(int x=0;x<240;x++){
                uint32_t col=lerp(row[x],next[x],v&255);
                if(in.sleeping)col=lerp(col,0x391908,153);
                pixels[y*240+x]=rgba565(col);
            }
        }
    }
    template<bool indexed=false>
    #ifdef __riscv
    __attribute__((optimize("O3")))
    #endif
    void sprite(int key,int x,int y,float sx,float sy,float rot,int bottom=240){
        const Tile& q=indexed?waterTiles[key]:tiles[key];
        const uint32_t* src=atlas+(indexed?WATER_PALETTE:q.offset);
        const uint8_t* indices=indexed?reinterpret_cast<const uint8_t*>(src+256)+q.offset:nullptr;
        float c=cosf(rot),s=sinf(rot);
        int rx=int((fabsf(c*sx)*q.w+fabsf(s*sy)*q.h)*.5f)+2;
        int ry=int((fabsf(s*sx)*q.w+fabsf(c*sy)*q.h)*.5f)+2;
        int ux=int(4096*c/sx),uy=int(4096*s/sx),vx=int(-4096*s/sy),vy=int(4096*c/sy);
        int left=max2(0,x-rx),right=min2(240,x+rx+1);
        for(int j=max2(0,y-ry);j<min2(bottom,y+ry+1);j++){
            int u=(q.w-1)*2048+(left-x)*ux+(j-y)*uy;
            int v=(q.h-1)*2048+(left-x)*vx+(j-y)*vy;
            for(int i=left;i<right;++i,u+=ux,v+=vx){
                if(unsigned(u)>=unsigned((q.w-1)<<12)||unsigned(v)>=unsigned((q.h-1)<<12))continue;
                int offset=(v>>12)*q.w+(u>>12);
                unsigned fx=(u>>4)&255,fy=(v>>4)&255;
                uint32_t col;
                if(indexed){
                    const uint8_t* p=indices+offset;
                    if(!(p[0]|p[1]|p[q.w]|p[q.w+1]))continue;
                    col=lerp(lerp(src[p[0]],src[p[1]],fx),lerp(src[p[q.w]],src[p[q.w+1]],fx),fy);
                }else{
                    const uint32_t* p=src+offset;
                    if(!(p[0]|p[1]|p[q.w]|p[q.w+1]))continue;
                    col=sample4(p,q.w,fx,fy);
                }
                unsigned a=col>>24;
                if(!a)continue;
                uint16_t& dest=pixels[j*240+i];
                if(a<255){
                    Color b=read(dest); unsigned k=256-a;
                    col+=(((b&255)*k>>8)<<16)|(((b>>8&255)*k>>8)<<8)|((b>>16)*k>>8);
                }
                dest=rgba565(col);
            }
        }
    }
    void note(int x,int y,Color c){
        oval(x-3,y+4,4,3,ink);oval(x-3,y+3,3,2,c);
        box(x,y-9,2,14,c);box(x,y-9,7,3,c);
    }
    void heart(int x,int y,Color c){
        oval(x-3,y,4,4,c);oval(x+3,y,4,4,c);
        for(int i=0;i<7;i++)box(x-6+i,y+2+i,13-2*i,1,c);
    }
    void apple(int x,int y) {
        line(x,y-4,x+2,y-11,0x562c32,2);oval(x+5,y-9,4,2,leaf);
        oval(x-3,y,6,7,0xb92b42);oval(x+3,y,6,7,0xc93b38);
        oval(x-3,y-2,5,5,0xff5350);oval(x+3,y-2,5,5,0xf84a47);
        oval(x-4,y-4,2,1,cream);
    }
    void petal(int x,int y,Color c){
        for(int i=0;i<5;i++)oval(x+wave(i*1.257f,5),y+wave(i*1.257f+1.57f,5),3,3,c);
        oval(x,y,3,3,honey);box(x-1,y-1,2,2,white);
    }
    void gem(int x,int y,Color c){
        for(int i=-9;i<=9;i++){
            int r=7-(i<0?-i:i)*7/9;
            box(x-r,y+i,r+1,1,c);box(x+1,y+i,r,1,blend(c,ink,65));
        }
        line(x,y-8,x-5,y,white);box(x-2,y-5,1,6,cream);
    }
    void prize(int pet,int x,int y,float t) {
        Color c=tint(pet);
        glow(x,y,16,c);
        switch(pet){
            case 0: // Lightning
                line(x+4,y-9,x-4,y+1,honey,5);line(x-4,y+1,x+4,y-1,honey,4);
                line(x+4,y-1,x-3,y+9,honey,4);line(x+3,y-9,x-4,y,cream,2);break;
            case 1: // Minnow
                oval(x,y,8,5,0xff957b);oval(x-8,y,3,4+wave(t*7,2),honey);
                oval(x+3,y-1,2,2,cream);box(x+3,y-1,2,2,ink);break;
            case 2: gem(x,y,0xeeb2ff); break;
            case 3: for(int i=0;i<3;i++){
                int dx=wave(i*1.047f,9),dy=wave(i*1.047f+1.57f,9);
                line(x-dx,y-dy,x+dx,y+dy,aqua,2);oval(x+dx,y+dy,2,2,white);
                oval(x-dx,y-dy,2,2,white);}break;
            case 4: oval(x,y,9,9,0x9484ff,90);ring(x,y,9,9,0xd4bcff);glint(x-3,y-3,3,white);break;
            case 5: oval(x,y,6,7,0x796dfa);oval(x+wave(t*6,2),y-5,4,6,0x948fff);
                oval(x,y+1,4,5,aqua);box(x-2,y,1,3,ink);box(x+2,y,1,3,ink);break;
            case 6: petal(x,y,0xffbcd7);break;
            case 7: oval(x,y+2,7,7,0x32bcfe);for(int j=0;j<9;j++)box(x-j/2,y-10+j,j+1,1,0x32bcfe);
                oval(x-2,y,2,3,white);break;
            case 8: note(x,y,cream);break;
            case 9: apple(x,y);break;
        }
        glint(x+10,y-9,2+wave(t*5,1),cream);
    }

    void landscape(int pet,const HdInput& in,int phase,float t) {
        int dx=int(-in.tilt*8),dy=int(-in.lift*6);
        if(in.showBg){
            if(pet==0){ // Windmill blades and warm windows
                int u=55+dx,v=103+dy;
                for(int i=0;i<4;i++){
                    float a=windAngle+1.5708f*i;
                    int px=wave(a,25),py=wave(a+1.57f,25);
                    line(u,v,u+px,v+py,0xb4c1df,2);
                    line(u+px/2,v+py/2,u+px,v+py,phase?cream:0x93a3cf,4);
                }
                oval(u,v,4,4,honey);glow(190+dx,157+dy,10+phase*5,honey);
                for(int i=0;i<phase;i++)box(178+dx+i*10,155+dy,6,6,cream);
            } else if(pet==1){
                for(int i=0;i<8;i++)box(20+(i*19)%52+wave(t*2+i,7),129+i*11,9+i%4,1,0xffc196,146);
                for(int i=0;i<3;i++){
                    int u=32+i*84+dx,v=202+(i%2)*14+wave(t*1.7f+i,2);
                    oval(u,v,19,5,0x24666c);oval(u-2,v-2,16,4,0x4a9a85);
                    if(i<phase)petal(u,v-7,0xff9aba);
                }
            } else if(pet==2||pet==8){
                for(int i=0;i<3;i++){
                    int u=32+88*i+dx;
                    Color c=i==0?aqua:i==1?rose:honey;
                    int aim=120+wave(t*.91f+i,84);
                    for(int j=0;j<176;j+=2){
                        int x=u+(aim-u)*j/176;
                        box(x-j/10,j,4+j/5,2,c,(i<phase?42:12)+int(in.beat*17));
                    }
                    glow(u,6,12,c);oval(u,6,5,3,i<phase?white:c);
                }
                for(int i=0;i<3;i++)ring(120,202,72+i*12,14+6*i,tint(pet),85+i*35);
            } else if(pet==3||pet==7){
                for(int i=0;i<5;i++){
                    int x=(i*61+int(t*7))%300-28;int y=30+i*9+dy;
                    if(pet==3) glint(x,y,2,aqua);
                    else {line(x-5,y-2,x,y,cream);line(x,y,x+5,y-2,cream);}
                }
                if(pet==7){
                    int x=202+dx,y=69+dy;
                    for(int j=0;j<115;j+=2)box(x-j,y-j/12+wave(t, j/5),2,j/6+1,cream,58);
                    glow(x,y,16,honey);
                }
            } else if(pet==4||pet==5){
                for(int i=0;i<3;i++){
                    int x=24+i*96+dx,y=30+(i%2)*12+wave(t*1.6f+i,4);
                    Color c=i<phase?(pet==5?aqua:honey):0x675888;
                    line(x,0,x,y,0x5a4876);oval(x,y,7,10,c);
                    box(x-4,y-10,9,2,ink);box(x-4,y+9,9,3,ink);
                    if(i<phase){glow(x,y,20,c);box(x-1,y-7,3,15,cream);}
                }
            } else if(pet==6){
                for(int z=-1;z<=1;z+=2){
                    line(120+z*124,10,120+z*60,56,0x4c3049,6);
                    line(120+z*98,30,120+z*54,21,0x4c3049,3);
                    for(int i=0;i<10;i++)petal(120+z*(53+i*7),21+(i*19)%31+wave(t*1.7f+i,2),i%2?0xf598b6:0xffcede);
                }
            } else if(pet==9){
                for(int i=0;i<4;i++){
                    int u=(i<2?14+i*28:191+(i-2)*28)+dx;
                    int v=126+i*23%31+wave(t+i,2);
                    line(u-2,v-19,u,v-5,0x653f32,2);apple(u,v);
                }
            }
        }
        if(pet==3 || pet==7 || pet==1){
            for(int i=0;i<6;i++){
                int x=(i*59+int(19*t))%260-10;
                int y=202+(i*23)%34+wave(t*3+i,3);
                ring(x,y,8+i,2,pet==1?0xffb9aa:aqua,126);
            }
        }
        if(pet==8 || pet==2){
            for(int i=0;i<22;i++){
                int u=14+10*i,h=2+int((.5f+.5f*sinf(t*6+i))*in.sound*16+in.beat*9);
                box(u,233-h,5,h,i%2?0xffb4e9:aqua,158);
            }
        }
    }
    void props(int x,int y,int tx,int ty,float a,float f){
        switch(act){
        case Chase:
            if(f<.81f){
                oval(tx,ty+10,10,3,ink,99);box(tx-6,ty-5,13,16,0xdc2935);
                oval(tx,ty-5,6,4,0xff4945);box(tx-3,ty-13,7,6,0xef3435);
                box(tx-4,ty-15,9,4,cream);oval(tx,ty+2,5,4,cream);box(tx-4,ty-6,2,4,white);
            }break;
        case Windmill: case Petals:
            for(int i=0;i<14;i++){
                int u=(int(a*93)+i*47)%267-12,v=44+i*47%158+wave(a*4+i,13);
                if(act==Petals)petal(u,v,i%2?rose:cream);
                else {line(u-14,v+2,u,v,cream,1,156);oval(u,v,5,2,leaf);}
            }break;
        case Fish: case Escape: case Splash: case Sneeze:
            if(act==Fish && a<2)prize(1,222-int(a*40),207+wave(a*5,6),a);
            if(act==Escape)prize(1,151+int(f*101),201-wave(f*3.14f,66),a);
            if(act==Sneeze && a<2.5f)break;
            if(act!=Fish || a>4)for(int i=0;i<10;i++){
                float p=fmodf(a*1.5f+i*.19f,1);
                int u=act==Sneeze?x-28-int(70*p):x+(i%2?1:-1)*int(31+55*p);
                oval(u,(act==Sneeze?y:192)-wave(p*3.14f,14+i*3),2,3,aqua);
            }break;
        case Deflate: case Jelly:
            for(int i=0;i<9;i++)oval(x+wave(i*2.4f+a,61),y+wave(i*2.4f+a+1.57f,48),4,5,0xef99ff,197);
            break;
        case Ferry: case Sail:
            line(tx,ty-30,tx,ty,0x643451,2);
            for(int j=0;j<22;j++)box(tx+1,ty-27+j,1+j*2/3,1,cream);
            for(int j=0;j<7;j++)box(tx-17+j,ty-5+j,35-j*2,1,j<2?cream:0xe66645);
            box(tx-9,ty-31,10,5,rose);line(tx-28,ty+4,tx+9,ty+4,white,1,189);break;
        case Aria: case Encore: case Song:
            for(int i=0;i<6;i++)note(x+(i%2?57:-57)+wave(a*3+i,11),151-(int(a*42)+i*23)%123,i%2?rose:aqua);
            if(act!=Song)break;
            // The audience nods off one by one.
            for(int j=0;j<2;j++){
                int u=33+174*j,v=197+(a>3+j?4:wave(a*6+j,4));
                oval(u,v,18,14,0x695680);oval(u,v+1,15,12,cream);
                for(int i=-1;i<=1;i+=2)oval(u+i*6,v,3,a>3+j?1:4,ink);
                if(a>3+j){line(u,v-32,u+8,v-32,white,2);line(u+8,v-32,u,v-24,white,2);line(u,v-24,u+8,v-24,white,2);}
                if(f>.8f)line(u-11,v-6,u+11,v+6,ink,3);
            }break;
        case Freeze:
            if(a<5)for(int i=0;i<4;i++)prize(3,28+i*63,30+(int(a*45)+i*73)%137,a);
            break;
        case Ache:
            for(int i=0;i<3;i++)ring(x,85,16+i*8+wave(a*6,5),4+i*3,rose,172);break;
        case Orbit:
            for(int i=0;i<3;i++)apple(120+wave(a*2+i*2.09f,86),110+wave(a*2+1.57f+i*2.09f,59));
            break;
        case Wisps:
            for(int i=0;i<3;i++)prize(5,24+i*96+wave(a*4,9),151-int(clip(f*3-i)*96),a);
            break;
        case Hunt:{
            int w=6+wave(a*15,4);oval(tx-w,ty-3,w,8,rose);oval(tx+w,ty-3,w,8,cream);oval(tx,ty,2,6,ink);break;}
        case Evolve: if(a<1)gem(x,69,rose);break;
        case Shades: glint(x+21,y-16,5+wave(a*5,3),white);break;
        case Bubbles:
            for(int i=0;i<9;i++)prize(4,17+i*26+wave(i+a*3,7),192-(int(a*46)+i*39)%172,a);
            break;
        case Doodle:{
            int u=177,v=133;
            oval(u,v,36,35,cream);oval(u-13,v,5,2,ink);oval(u+13,v,5,2,ink);oval(u,v+11,4,5,ink);
            for(int i=0;i<6 && i<int(f*9);i++){
                int s=i%2?1:-1;line(u+s*12,v+5+i/2*5,u+s*31,v+1+i/2*9,ink,3);
            }
            if(f>.65f)for(int j=0;j<15;j++)line(u+wave(j*.42f,12),v-17+wave(j*.42f+1.57f,7),
                u+wave((j+1)*.42f,12),v-17+wave((j+1)*.42f+1.57f,7),ink,2);
            break;}
        case Snore: case Pop:{
            int r=act==Pop?int(21+43*f):12+wave(a*3,6);
            if(act==Snore && f>.88f)break;
            if(act==Snore || f<.35f){ring(x+32,y-40,r,r,aqua,222);glint(x+32-r/2,y-40-r/2,3,white);}
            break;}
        case Feast:
            for(int i=0;i<3-int(3*f);i++)apple(33+i*16,192-i%2*11);break;
        case Stomp:
            for(int i=0;i<5;i++)apple(17+49*i,211-int((i+2)*6*fabsf(sinf(f*9.425f))));
            break;
        default:break;
        }
    }
    // Decorations sit in the scene instead of attaching to the shoulders.
    void regalia(int p,int x,int y,int top,float a,float pulse){
        float q=a*3;
        int v=top-10+wave(q,3);
        switch(p){
        case 0:
            for(int j=0;j<3;j++){
                float f=fmodf(a*1.3f+j/3.f,1.f);
                int u=x-facing*int(36+42*f),h=y+23-int(f*39);
                if(!j)prize(0,u,h,a);
                else glint(u,h,3+int(pulse*3),honey);
            }break;
        case 1: case 9:
            for(int j=-1;j<=1;j++){
                int u=x+j*13,h=v+4*!!j;
                if(p==1){line(u,h+13,u,h,0xffc451,8);gem(u,h,j?rose:aqua);}
                else{oval(u,h+8,12,10,leaf);apple(u,h);}
            }
            box(x-19,v+10,39,5,p==1?honey:0x328961);break;
        case 2:
            for(int j=0;j<2;j++){
                int u=x+(j?1:-1)*(54+wave(q,7)),h=y+wave(q+j*3,24);
                sprite(36+(form*3+j+int(a*.7f))%11,u,h,.39f,.39f,.22f*sinf(q+j));
            }break;
        case 3:
            for(int j=0;j<4;j++){
                int u=27+j*61+wave(q+j,9), h=37+(int(42*a)+j*31)%127;
                prize(3,u,h,a);
            }break;
        case 4:
            for(int j=0;j<3;j++)gem(x+wave(q+j*2.09f,64),y+wave(q+j*2.09f+1.57f,54),0xd49fff);
            ring(x,v,22,6,honey);oval(x,v,7,8,cream);oval(x,v,3,6,ink);break;
        case 5:
            for(int j=0;j<3;j++){
                int u=x+wave(q*.7f+j*2.094f,61);
                prize(5,u,y+wave(q*.7f+j*2.094f+1.57f,36),a);
            }break;
        case 6:
            if(form==0){oval(x,v,14,14,honey);oval(x+5,v-4,11,11,0x493969);}
            for(int i=0;i<6;i++){
                int u=x+wave(q+i*1.047f,63),h=y+wave(q+i*1.047f+1.57f,51);
                if(form==1)petal(u,h,rose);else if(form==2)prize(0,u,h,a);else glint(u,h,4,honey);
            }break;
        case 7:
            for(int j=0;j<5;j++){
                int u=20+j*49+wave(q+j,8),h=191-(int(a*52)+j*33)%151;
                prize(4,u,h,a);
            }break;
        case 8:
            for(int j=0;j<4;j++){
                int u=x+wave(q*.8f+j*1.57f,55);
                note(u,v+26-(int(a*34)+j*13)%49,j%2?rose:cream);
            }break;
        }
    }
    float moveX=0,prevTime=0,walk=0,windAngle=0;
    int facing=1;
    // Respond immediately without committing to a single or double tap.
    static float attention(float age){
        if(age<0 || age>=.375f)return 0;
        float k=1-age/.375f;
        return k*k*(3-2*k);
    }
    struct Pose {float x,hop,turn,squash,scale;};
    Pose shown{},from{};
    float blendAt=-10;
    Act shownAct=Idle;
    float shownSince=-1;
    bool hasPose=false;
    void easePose(float t,int& x,float& hop,float& turn,float& squash,float& scale){
        if(hasPose && (shownAct!=act || shownSince!=since)){
            from=shown;
            blendAt=t;
        }
        shownAct=act;shownSince=since;
        if(hasPose && t-blendAt<.18f){
            float f=clip((t-blendAt)/.18f);
            f=f*f*(3-2*f);
            x=int(from.x+(x-from.x)*f+.5f);
            hop=from.hop+(hop-from.hop)*f;
            squash=from.squash+(squash-from.squash)*f;
            scale=from.scale+(scale-from.scale)*f;
            // On interrupting a spin return via the shorter arc.
            float delta=turn-from.turn;
            while(delta>3.141593f)delta-=6.283185f;
            while(delta< -3.141593f)delta+=6.283185f;
            turn=from.turn+delta*f;
        }
        shown={float(x),hop,turn,squash,scale};
        hasPose=true;
    }
    void reset(int pet,float t,bool fake=false){
        Life::reset(pet,t,fake);
        hasPose=false;blendAt=-10;prevTime=t;
        moveX=walk=0;facing=1;
    }
    // Paint last, including on the first frame of a clap-triggered scene change.
    void gestureFeedback(const HdInput& in,bool lower=false){
        if(in.sleeping)return;
        if(in.flipProgress){
            // Nine evenly spaced lights fill during the 450 ms hold.
            int cy=lower?216:24;
            for(int i=0;i<9;i++){
                int x=80+i*10;
                oval(x,cy,4,4,ink,196);
                oval(x,cy,3,3,i<in.flipProgress?(in.rearming?leaf:aqua):0x435570);
            }
            return;
        }
        if(in.pendingAge>=0 && in.pendingAge<(lower?.501f:.38f) && in.input==Quiet){
            int r=5+int(in.pendingAge*24);
            int cy=lower?213:26;
            glow(120,cy,15,honey);
            ring(120,cy,r,r,cream);oval(120,cy,4,4,honey);oval(119,cy-1,2,2,white);
            return;
        }
        if(!showNotice(in.t))return;
        float age=in.t-noticeAt;
        float exit=clip((age-1.02f)/.24f);
        int cy=25-int(44*exit*exit)+wave(clip(age*3.6f)*3.14159f,3);
        if(lower)cy=239-cy;
        const Color colors[]={honey,0x70ffb7,0xff92ce,0x74dfff,0xc7a5ff};
        int idx=int(notice)-1;
        Color c=colors[idx];
        float travel=clip(age*1.65f);
        for(int s=-1;s<=1;s+=2){
            // Localized edge accents, keeping the centre and feet unobscured.
            for(int j=0;j<3;j++){
                int u=120+s*(52+j*9+int(travel*17)),v=cy+wave(j*2+age*9,6);
                glint(u,v,max2(0,5-j-int(travel*5)),c);
            }
            if(travel<1){
                int u=120+s*111,v=151-int(travel*82);
                for(int j=-1;j<=1;j++)
                    line(u-s*3,v+11*j,u-s*(j?8:12),v+16*j,c,3,int(245*(1-travel)));
            }
        }
        for(int layer=0;layer<3;layer++){
            int r=17-layer, y=cy+(layer?0:2);
            Color fill=layer==0?0x10152f:layer==1?c:0x141c35;
            box(94,y-r,53,2*r+1,fill);
            for(int s=-1;s<=1;s+=2)oval(120+s*26,y,r,r,fill);
        }
        const uint8_t* label=gestureLabels[idx];
        for(int j=0;j<22;j++)for(int i=0;i<40;i++){
            int b=label[j*20+i/2],a=(i&1)?b&15:b>>4;
            if(a)box(112+i,cy-11+j,1,1,white,17*a);
        }
        int x=99,y=cy;
        switch(notice){
        case Tap:case DoubleTap:
            for(int j=0;j<(notice==Tap?1:2);j++){
                int u=x+(notice==Tap?0:j*11-6),v=y-2-wave(age*11+j,2);
                oval(u,v,4,4,c);oval(u-1,v-1,1,1,white);
                ring(u,y+6,notice==Tap?9:5,2,c);
            }break;
        case Shake:
            x+=wave(age*19,2);
            box(x-4,y-7,9,15,c);box(x-2,y-5,5,9,ink);
            for(int s=-1;s<=1;s+=2){
                line(x+s*7,y-4,x+s*10,y,c,2);line(x+s*10,y,x+s*7,y+4,c,2);
            }break;
        case Blow:
            x+=wave(age*10,2);
            for(int j=-1;j<=1;j++)box(x-10+j*j*3,y+j*5,16-4*j*j,2,c);
            ring(x+4,y-7,2,2,c);ring(x+7,y-3,3,3,c);ring(x+3,y+8,2,2,c);break;
        case ClapTwice:
            for(int s=-1;s<=1;s+=2){
                int u=x+s*(4+wave(age*14,2));
                line(u+s*3,y+7,u-s*2,y-2,c,4);
                line(u+s*6,y+4,u+s*3,y-2,c,2);
                line(x+s*5,y-6,x+s*8,y-9,c,2);
            }
            box(x-1,y-10,2,5,white);break;
        default:break;
        }
    }
    #include "nametag.inl"
    #include "creek.inl"
    #include "aquarium.inl"

    // Static cover from the guide (pikachu_1 and its red/white pinwheel).
    // Reuse the atlas so the cover needs no extra full-screen bitmap.
    void drawOpening(bool showBg){
        HdInput in{};
        in.showBg=showBg;
        backgroundAndGround(0,in,3,194,103,true);
        if(showBg)oval(103,194,55,7,ink,112);
        sprite(1,103,113,1.6f,1.6f,0);
        line(98,130,168,60,ink,6);
        line(98,130,168,60,0xe3a252,3);
        for(int i=0;i<4;i++){
            const int dx[]={1,0,-1,0},dy[]={0,1,0,-1};
            auto blade=[&](int x,int y,int u,int v,Color color,int width=1){
                line(168+x*dx[i]-y*dy[i],60+x*dy[i]+y*dx[i],
                     168+u*dx[i]-v*dy[i],60+u*dy[i]+v*dx[i],color,width);
            };
            for(int j=0;j<=34;j++){
                blade(0,0,-20+7*j/34,-17-20*j/34,i%2?white:0xf45347,2);
                blade(0,0,-13+24*j/34,-37+18*j/34,i%2?0xb6dff3:0xdb3834,2);
            }
            blade(0,0,-20,-17,ink,2);
            blade(-20,-17,-13,-37,ink,2);
            blade(-13,-37,11,-19,ink,2);
            blade(11,-19,0,0,ink,2);
            blade(0,0,-13,-37,ink);
        }
        oval(168,60,7,7,ink);
        oval(168,60,5,5,honey);
        oval(166,58,1,1,white);
        // 绘制底部 "Aimee'sPokeCube" 卡通艺术字（带透明抗锯齿与立体描边）
        const int tx=(240-OPENING_TITLE_W)/2, ty=194;
        for(int j=0;j<OPENING_TITLE_H;j++){
            for(int i=0;i<OPENING_TITLE_W;i++){
                uint8_t id=openingTitleIdx[j*OPENING_TITLE_W+i];
                if(!id)continue;
                uint32_t col=openingTitlePal[id];
                unsigned a=col>>24;
                if(!a)continue;
                uint16_t& dest=pixels[(ty+j)*240+(tx+i)];
                if(a<255){
                    Color b=read(dest); unsigned k=256-a;
                    col+=(((b&255)*k>>8)<<16)|(((b>>8&255)*k>>8)<<8)|((b>>16)*k>>8);
                }
                dest=rgba565(col);
            }
        }
    }

    void render(int pet,HdInput in){
        float t=in.t;
        if(owner!=pet || t<prevTime)reset(pet,t);
        tick(pet,t,in.input,in.sleeping,in.first,in.pendingAge>=0);
        if(revealed)pet=2;
        float dt=clip(t-prevTime,0,.18f);prevTime=t;
        if(pet==10){
            renderCreek(in,dt);
            gestureFeedback(in);
            return;
        }
        float age=t-since, f=act==Idle?0:clip(age/duration);
        float arc=sinf(f*3.141593f), bounce=fabsf(sinf(age*6));
        int side=(variant%2)?1:-1, st=0, phase=1;
        float aim=in.tilt*19, hop=0, squash=0, turn=0, scale=1;
        bool rest=in.sleeping;
        int tx=120,ty=90;
        switch(act){
        case Chase:
            tx=120+side*wave(f*7,82);ty=185-wave(age*10,4);
            aim=side*wave(f*7-.83f,61);
            if(f>.81f){st=1;in.feed=1-f*.5f;}
            break;
        case Blackout:
        case Power:{
            float power=act==Power?f:clip((f-.5f)*2);
            phase=min2(3,int(power*7)); st=power>0 && power<.74f?2:0;
            in.skill=st?1:0;hop=st?bounce*9:0;break;
        }
        case Windmill: phase=3;in.gust=arc;turn=-arc*.2f;aim=arc*41;break;
        case Wait: case Sneeze:
            if(age>=2.5f){st=1;hop=11*clip(1-(age-2.5f)*2);
                if(act==Sneeze)turn=.28f*sinf(16*age)*(1-f);}
            break;
        case Fish:
            aim=-12;phase=int(f*3);
            if(age>=2 && age<7){st=2;in.shellder=1;if(age>=4)hop=bounce*17;}
            else if(age>=7)st=1;
            break;
        case Escape: case Splash: st=1;hop=24*arc;phase=3;in.feed=act==Escape?1-f:0;break;
        case Jelly: squash=.28f*sinf(age*11)*arc;hop=29*bounce;phase=3;break;
        case Mimic: case Roulette: case Roll:{
            int target=act==Roll?10:1+variant%10;
            bool cycling=act==Roulette && age<2;
            if(f>.1f && f<.88f)st=cycling?1+(variant+int(age*5))%10:target;
            in.skill=cycling || !st?.76f:0;
            phase=3;squash=.14f*sinf(age*11)*(st?0.38f:1);
            if(st==10){turn=5*sinf(age*2);aim=wave(age*2,65);}
            break;
        }
        case Deflate: squash=arc*.37f;aim=side*wave(f*11,52);hop=13*bounce;break;
        case Ferry: case Sail:
            tx=int(-15+270*(act==Sail?1-(1-f)*(1-f):f));ty=182;
            aim=clip(tx-159,-59,59);in.gust=act==Sail?arc:0;break;
        case Aria: st=1;aim=wave(age*1.4f,32);phase=3;break;
        case Freeze: st=2;in.skill=age<5?1:0;in.waterTilt*=clip(age-5);break;
        case Ache: st=1;turn=.13f*sinf(age*7);phase=0;break;
        case Psychic: case Orbit:
            st=age<.65f?1:2;phase=3;in.skill=clip((age-.65f)*2)*clip((duration-age)*2);
            hop=in.skill*(33+wave(age*4,6));aim=act==Orbit?wave(age*2,38):-aim;break;
        case Calm: in.feed=arc;phase=3;turn=.09f*arc;break;
        case Hide: case Boo:
            if(f<(act==Hide?.72f:.17f)){st=3;aim=side*wave(age*2,65);phase=0;}
            else{st=1;phase=3;aim=-side*49;scale=1+.3f*arc;}
            break;
        case Shadow: st=2;aim=-40;phase=3;in.skill=1-f;break;
        case Wisps: st=3;phase=int(f*4);aim=side*wave(age*1.6f,50);break;
        case Cuddle: in.feed=1-f;hop=13*bounce;turn=wave(age*6,12)*.01f;break;
        case Evolve:
            if(age>.85f && duration-age>.65f)st=1+variant%3;
            in.subForm=st;phase=3;in.skill=st?0:1;hop=st?0:bounce*11;break;
        case Hunt:
            tx=120+side*wave(age*1.8f,77);ty=102+wave(age*3,28);
            aim=side*wave(age*1.8f-.55f,54);hop=22*bounce;break;
        case Petals: phase=3;turn=-.22f*arc;aim=32*arc;in.gust=arc;break;
        case Shades: st=1;turn=.14f*sinf(age*3);break;
        case Water:
            st=2;in.skill=1-f;blooms=min2(3,int(f*3+.45f));break;
        case Spin: st=3;aim=side*wave(age*2.3f,66);turn=age*8;hop=22*bounce;break;
        case Bubbles: st=1;hop=7*bounce;break;
        case Song: case Encore:
            phase=3;st=act==Song && f>.8f?2:1;
            hop=(act==Encore?24:9)*bounce+in.beat*12;turn=.11f*sinf(age*6);break;
        case Doodle: st=2;aim=-42;phase=2;turn=.1f*sinf(age*9);break;
        case Puff: scale=1+.31f*arc;hop=56*arc;aim=side*wave(age*1.9f,34);break;
        case Feast: st=f<.81f?1:0;squash=.05f*sinf(age*9);in.feed=clip((f-.76f)*6);break;
        case Snore: rest=f<.88f;st=rest?3:2;break;
        case Stomp: case Pop: st=2;hop=act==Pop?arc*23:38*fabsf(sinf(f*9.425f));in.skill=1-f;break;
        default: break;
        }
        if(pet==7)phase=blooms;
        if(rest){st=pet==6||pet==2?0:3;aim=0;}
        int key=pet==2?36+st:(pet<2?pet:pet-1)*4+st;
        float ea=t-evolvedAt, pulse=clip(1-(t-burstAt)*.67f);
        bool active=evolved(t) && ea>.46f && ea<14.6f;
        if(act==Deflate && (!active || pet!=2))key=36;
        if(active){
            if(pet==6)key=21+form;
            if(pet==0 && st==0)key=2;
            if(pet==5 && st==3)key=17;
            if(pet==3 && st==0)key=10;
            if(pet==4 && st==0)key=14;
            scale*=1.04f;
            switch(pet){
                case 0: aim+=wave(ea*8,18);hop+=12*fabsf(sinf(ea*6));break;
                case 1: hop+=10+wave(ea*2,6);break;
                case 2: squash+=.09f*sinf(ea*9);break;
                case 3: hop+=14+wave(ea*4,9);break;
                case 4: hop+=19+wave(ea*3,10);break;
                case 5: aim+=wave(ea*3,21);break;
                case 6: hop+=form==0?12+wave(ea*2,6):form==1?19*fabsf(sinf(ea*4)):14*fabsf(sinf(ea*8));break;
                case 7: hop+=24*fabsf(sinf(ea*4));break;
                case 8: turn+=.17f*sinf(ea*4);break;
                case 9: squash+=.06f*sinf(ea*5);break;
            }
            aim=clip(aim,-36,36);hop=clip(hop,0,49);
        }
        if(impostor && !rest){key=36+(pet<2?pet+1:pet);squash+=.1f*sinf(t*23);}
        float before=moveX;
        moveX+=(aim-moveX)*clip(dt*7);
        float speed=clip(fabsf(aim-before)*.07f);
        walk+=dt*(3.3f+speed*10);
        if(fabsf(moveX-before)>.65f)facing=moveX>before?1:-1;
        int x=120+int(moveX),floorY=(pet==1?184:pet==3?196:pet==7?195:199)+int(in.lift*3);
        if(pet==3){
            floorY+=int((x-120)*in.waterTilt*.26f);
            turn=in.waterTilt*.19f;hop+=in.skill>.05f?0:wave(t*3,4);
            ty+=int((tx-120)*in.waterTilt*.26f)+wave(tx*.052f+t*3,4+int(in.gust*8));
        }
        if(pet==5)hop+=13+wave(t*2.8f,6);
        if(!rest){
            hop+=speed*4*fabsf(sinf(walk))+in.beat*3;
            turn+=.052f*sinf(walk)*speed+in.tilt*.07f;
        }
        easePose(t,x,hop,turn,squash,scale);
        float look=attention(in.pendingAge);
        squash+=.075f*look;
        turn+=facing*.095f*look;
        windAngle+=dt*(.55f+phase*.44f+in.gust*4);
        backgroundAndGround(pet,in,phase,floorY,x,rest);
        if(act==Blackout && f<.6f)box(0,0,240,240,0x070821,int(174*clip((.6f-f)*10)));
        const float sizes[]={.86f,.98f,.86f,.99f,.84f,.87f,.88f,.87f,.81f,1.01f};
        float k=sizes[pet]*scale;
        squash+=.018f*sinf(t*(rest?1.7f:3.8f));
        float sx=k*(1+squash),sy=k*(1-squash*.72f);
        bool mirror=(pet==0||pet==3||pet==6||pet==7)&&facing>0;
        if(act==Water)mirror=false;
        if(act==Chase && f<.81f)mirror=tx>x;
        int y=floorY-int((tiles[key].h-4)*sy*.5f+hop);
        if(in.showBg && pet!=3){
            oval(x,floorY,35-int(clip(hop/3,0,14)),6,0x100d27,76);
            oval(x,floorY,23,3,0x160c24,65);
        }
        int top=y-int(tiles[key].h*sy*.5f);
        if(active)regalia(pet,x,y,top,ea,pulse);
        if(act==Petals || act==Bubbles)props(x,y,tx,ty,age,f);
        sprite(key,x,y,mirror?-sx:sx,sy,turn);
        foreground(pet,in,phase,x,y,floorY,rest);
        if(act!=Petals && act!=Bubbles)props(x,y,tx,ty,age,f);
        if(evolved(t)){
            float d=fabsf(ea-(ea<10?.46f:14.6f));
            if(d<.46f){
                int radius=8+int(d*184);
                for(int j=0;j<12;j++)glint(x+wave(j*.524f+ea,radius),y+wave(j*.524f+ea+1.57f,radius),5,tint(pet));
                oval(x,y,56,56,cream,int(216*clip(1-d*3)));
            }
        }
        if(in.transition>.05f){
            int r=10+int((1-in.transition)*158);
            ring(120,120,r,r,cream,int(in.transition*230));
        }
        drawName(pet,key,active,x,y+int((tiles[key].h-4)*sy*.5f),t);
        gestureFeedback(in);
    }

    void backgroundAndGround(int pet,const HdInput& in,int phase,int floorY,int x,bool rest){
        backdrop(pet,in);
        const float t=in.t;
        int n=phase;
        Color c=tint(pet);
        if(!rest)landscape(pet,in,n,t);
        if(in.showBg){
            // A pier for fishing, dune grass, fireflies and drifting blossom.
            if(pet==1){
                for(int i=0;i<10;i++){
                    int u=17+21*i;box(u,182,20,9,0x7b4852);box(u,182,20,2,0xf2a886);
                    box(u,189,20,3,0x49344a);
                }
                box(29,191,7,23,0x583649);box(202,191,7,23,0x583649);
            }
            if(pet==0 || pet==6 || pet==9){
                for(int i=0;i<21;i++){
                    int u=(i*73+int(in.tilt*14)+250)%250-5,v=220+(i*i*13)%23;
                    int w=wave(t*2+i,3)+int(in.gust*10);
                    oval(u,v,13,6,pet==6?0x60385c:0x103e36,125);
                    line(u,v,u+w-2,v-8-(i%6),pet==6?0xcc73a1:0x459567,1);
                    oval(u+3+w/2,v-4,4,2,pet==6?0xd68caf:0x428567);
                    if(i%3==0)oval(u+w-2,v-10,3,2,pet==6?rose:cream);
                }
            }
            for(int i=0;i<12;i++){
                int u=(i*73+int(6*t+in.gust*34+in.tilt*15)+248)%248-4;
                int v=22+i*37%160+wave(t*1.8f+i,5);
                if(pet==6)oval(u,30+(i*73+int(t*15))%181,3,2,0xffcdd9);
                else if(i%4==0)glint(u,v,2+wave(t*2+i,1),c);
                else oval(u,v,1,1,c,158);
            }
        }
        if(rest)return;
        if(pet==0 && in.skill>.05f){
            for(int j=0;j<3;j++){
                int u=x,v=floorY-60;
                int X=(j==0?54:j==1?190:120),Y=(j==0?103:j==1?155:31);
                for(int i=1;i<=6;i++){
                    int a=x+(X-x)*i/6+(i==6?0:wave(t*38+i,8)),b=floorY-60+(Y-floorY+60)*i/6;
                    line(u,v,a,b,honey,5,118);line(u,v,a,b,cream,2);u=a;v=b;
                }
                glow(X,Y,19,honey);
            }
        }
        if(pet==4 && in.skill>.05f){
            for(int i=0;i<7;i++){
                float a=t*2.5f+i*.8976f;
                int u=120+wave(a,84)-int(in.tilt*20),v=117+wave(a+1.57f,57)-int(in.lift*18);
                glow(u,v,12,0xb776ff);oval(u,v,6,5,0x8664bb);oval(u-1,v-2,4,2,0xe1ceff);
            }
        }
        if(pet==2 && in.skill>.05f){
            for(int i=0;i<11;i++)oval(x+wave(i*2.4f+t,48),143+wave(i*2.4f+t+1.57f,53),
                3+int(in.skill*13),5+int(in.skill*9),i%2?rose:0xc9acff,158);
        }
        if(pet==6 && in.skill>.05f){
            for(int i=0;i<6;i++){
                int u=x-52+i*20;
                box(u,40+i%3*18,5,116,in.subForm==1?honey:rose,76);
                glint(u,55+wave(i+t*3,15),4,cream);
            }
        }
    }

    #ifdef __riscv
    __attribute__((optimize("O3")))
    #endif
    void foreground(int pet,const HdInput& in,int phase,int x,int y,int foot,bool rest){
        float t=in.t;
        Color c=tint(pet);
        if(pet==3){
            bool ice=in.skill>.05f;
            const Color water=vivid(ice?0x66c6e8:0x13508a);
            const unsigned opacity=ice?192:156;
            for(int j=0;j<240;j++){
                int v=180+int((j-120)*in.waterTilt*.26f);
                if(!ice)v+=wave(j*.052f+t*3,4+int(in.gust*8));
                // The two opaque crest rows cover the start of this column.
                for(int k=max2(0,v+2);k<240;k++){
                    uint16_t& dst=pixels[k*240+j];
                    dst=rgb(blend(read(dst),water,opacity));
                }
                box(j,v,1,2,ice?white:0x88e8ef);
                if(!ice)box(j,v+14+wave(t*2+j*.07f,4),1,2,0x55b5d8,132);
            }
            for(int i=0;i<9;i++){
                int u=i*29+wave(t+i,5);
                if(ice){
                    line(i*29,203,i*29+12,215,cream,1,185);
                    line(i*29+12,215,i*29+6,227,cream,1,185);
                    glint(u,(i*37+int(t*35))%183,3,white);
                }else{
                    int v=177+int((u-120)*in.waterTilt*.26f)+wave(t*3+i*1.51f,5);
                    oval(u,v,3,2,aqua);if(in.gust>.2f)oval(u+6,v-13+wave(i+t*4,11),2,3,white);
                }
            }
        }
        if(rest){
            for(int i=0;i<3;i++){
                int u=x+36+9*i,v=y-33-13*i+wave(t*1.6f+i,3);
                box(u,v,7,2,cream);line(u+6,v,u,v+7,cream,2);box(u,v+7,8,2,cream);
            }
            return;
        }
        if(pet==1&&in.shellder>.5f){
            ring(x+38,foot+10,15+wave(t*4,5),4,cream,180);
            glint(x+43,y-48,6,rose);
        }
        if(pet==5){
            for(int i=0;i<4;i++){
                float a=t*1.65f+i*1.57f;
                int u=x+wave(a,56+int(in.gust*19)),v=y+wave(a+1.57f,37);
                glow(u,v,10,aqua);oval(u,v,3,4,aqua);oval(u+1,v-2,1,2,white);
            }
            if(in.skill>.05f){
                float f=1-in.skill;
                int u=x+int((200-x)*f),v=y-44-wave(f*3.14f,31);
                glow(u,v,29,0xc45cff);oval(u,v,12,12,0x4c1972);ring(u,v,13,13,0xdd99ff);
                glint(u-5,v-5,4,white);
            }
        }
        if((pet==6||pet==7)&&in.showBg){
            for(int i=0;i<3;i++){
                int u=29+i*90,v=219+(i%2)*8;
                int h=(i<phase)?22:9;
                line(u,v,u,v-h,leaf,3);oval(u-5,v-6,5,2,leaf);oval(u+5,v-8,5,2,leaf);
                if(h>10)petal(u,v-h,i%2?rose:cream);else oval(u,v-h,3,3,honey);
            }
        }
        if(pet==7&&in.skill>.05f){
            int target=29+90*(int((1-in.skill)*3)%3);
            for(int i=0;i<23;i++){
                float f=fmodf(i/23.f+t*1.4f,1.f);
                int u=x+19+int(f*(target-x-19)),v=y-4+int(f*(198-y))-wave(f*3.14f,27);
                oval(u,v,2+(i%2),2,i%3?0x51caff:white);
            }
            ring(target,217,15,4,aqua);
        }
        if(pet==8 && act==Idle && in.sound>.35f){
            for(int i=0;i<4;i++){
                int u=x+(i%2?60:-60)+wave(t+i,9),v=149-(int(t*39)+i*32)%117;
                note(u,v,i%2?rose:aqua);
            }
        }
        if(pet==9 && in.skill>.05f)ring(x,foot,45+int((1-in.skill)*70),13,cream,174);
        if(in.feed>.1f)heart(x+31,y-43-int(21*(1-in.feed)),rose);
    }
};
