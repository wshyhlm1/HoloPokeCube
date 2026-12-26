    // Resolve the actual atlas pose first. A copied form must not leak Ditto's
    // identity through the text, the accent colour or an evolution prefix.
    int shownName=0;
    static int poseName(int pet,int key,bool special){
        if(key>=37 && key<=46){
            const int copy[]={0,1,3,4,5,6,7,8,9,24};
            return copy[key-37];
        }
        if(key==36)return pet==2 && special?13:2;
        if(key>=21 && key<=23)return key==21?17:key;
        if(key==CROCONAW_TILE)return 21;
        return special?11+pet:pet;
    }
    void drawName(int pet,int key,bool special,int x,int bottom,float t){
        int id=poseName(pet,key,special);
        shownName=id;
        const uint8_t* word=nameText[id];
        int width=word[0]*18, half=width/2+22;
        x=max2(half+3,min2(236-half,x));
        int y=max2(66,min2(220,bottom+22+wave(t*3,2)));
        Color c=id==24?rose:id==22?0xff92ca:id==23?honey:id==17?0xbfa4ff:tint(id%11);
        // Cream sticker with a coloured lower rim, tiny paw and shine.
        for(int layer=0;layer<4;layer++){
            int r=layer==0?16:layer==1?15:layer==2?14:12;
            int cy=y+(layer==0?2:layer==3?-1:0);
            Color col=layer==0?0x281c3e:layer==1?white:layer==2?c:0xfff9eb;
            int span=half-16;
            box(x-span,cy-r,2*span+1,2*r+1,col);
            for(int side=-1;side<=1;side+=2)oval(x+side*span,cy,r,r,col);
        }
        int u=x-width/2-10;
        Color accent=blend(c,0x6e2249,66);
        oval(u,y+2,4,3,accent);
        for(int j=-1;j<=1;j++)oval(u+4*j,y-5+2*j*j,1,2,accent);
        glint(x+width/2+10,y-1,5,accent);
        for(int n=0;n<word[0];n++){
            const uint8_t* glyph=nameGlyphs[word[1+n]];
            int left=x-width/2+18*n-1;
            for(int j=0;j<20;j++)for(int i=0;i<20;i++){
                int b=glyph[10*j+i/2],a=i%2?b&15:b>>4;
                if(a)box(left+i,y-11+j,1,1,0x40213c,a*17);
            }
        }
    }
