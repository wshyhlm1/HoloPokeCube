// Source sheets are supplied at 2048². Crop rectangles use half-resolution coordinates.
// No image-processing dependencies beyond the ones used by pack_habitat.
const fs=require('fs');
const {PNG}=require('../.venv/pack/node_modules/pngjs');
function read(file){
    const buf=fs.readFileSync('水系素材/Gemini_'+file+'81b91a634b7648e4.png');
    const im=PNG.sync.read(buf);
    if(im.width!==2048 || im.height!==2048)throw Error('Unexpected sheet '+file);
    return im.data;
}
// Area filter after premultiplying. Empty borders allow rotation without edge bleed.
function crop(src,x,y,w,h,scale,mask){
    const W=Math.round(w*scale), H=Math.round(h*scale), data=Buffer.alloc((W+4)*(H+4)*4);
    for(let j=0;j<H;j++)for(let i=0;i<W;i++){
        const l=2*(x+w*i/W),r=2*(x+w*(i+1)/W),u=2*(y+h*j/H),v=2*(y+h*(j+1)/H);
        const sum=[0,0,0,0];
        for(let a=Math.floor(u);a<v;a++)for(let b=Math.floor(l);b<r;b++){
            if(mask && !mask(b/2,a/2))continue;
            const p=4*(2048*a+b);
            const weight=(Math.min(r,b+1)-Math.max(l,b))*(Math.min(v,a+1)-Math.max(u,a))*src[p+3]/255;
            for(let c=0;c<3;c++)sum[c]+=weight*src[p+c];
            sum[3]+=weight*255;
        }
        const k=((j+2)*(W+4)+i+2)*4;
        for(let c=0;c<4;c++)data[k+c]=Math.round(sum[c]/((r-l)*(v-u)));
    }
    return {data,w:W+4,h:H+4};
}
// A shared 8-bit index retains smooth alpha on water spray and fine ink contours.
// Partition by colour variance, then refine the resulting palette on the actual texels.
function paletteFor(data){
    const pixels=[];
    for(let i=0;i<data.length;i+=4)if(data[i+3]>4)pixels.push(i);
    function cluster(ids){
        const sum=[0,0,0,0],sq=[0,0,0,0];
        for(const i of ids)for(let c=0;c<4;c++){
            const v=data[i+c];sum[c]+=v;sq[c]+=v*v;
        }
        const variance=sq.map((v,c)=>v-sum[c]*sum[c]/ids.length);
        const score=Math.max(...variance);
        return {ids,score,axis:variance.indexOf(score),mean:sum.map(v=>Math.round(v/ids.length))};
    }
    const boxes=[cluster(pixels)];
    while(boxes.length<255){
        boxes.sort((a,b)=>a.score-b.score);
        const {ids,axis}=boxes.pop();
        ids.sort((a,b)=>data[a+axis]-data[b+axis]);
        const half=ids.length>>1;
        boxes.push(cluster(ids.slice(0,half)),cluster(ids.slice(half)));
    }
    const palette=Buffer.from([0,0,0,0,...boxes.flatMap(b=>b.mean)]),indices=Buffer.alloc(data.length/4);
    for(let pass=0;pass<4;pass++){
        const sums=new Uint32Array(1024),counts=new Uint32Array(256);
        for(const i of pixels){
            let best=1e9,key=0;
            for(let j=0;j<1024;j+=4){
                const r=data[i]-palette[j],g=data[i+1]-palette[j+1],b=data[i+2]-palette[j+2],a=data[i+3]-palette[j+3];
                const d=r*r+g*g+b*b+a*a;
                if(d<best){best=d;key=j/4;}
            }
            indices[i/4]=key;counts[key]++;
            for(let c=0;c<4;c++)sums[key*4+c]+=data[i+c];
        }
        if(pass<3)for(let j=4;j<1024;j++)if(counts[j>>2])palette[j]=Math.round(sums[j]/counts[j>>2]);
    }
    return {indices,palette};
}
module.exports=function water(offset){
    const sheet=read('Ge rated_Image_'),pets=read('Generated_I ge_'),fx=read('Ge erated_Image_');
    const frames=[],origins=[];
    // Keep a fixed waterline through the jump, including the detached landing spray.
    for(let i=0;i<16;i++){
        const y=i<8?32:60;
        const {data,w,h}=crop(sheet,i%4*256+12,(i>>2)*256+y,232,242-y,.322);
        // Trim transparent margins per pose, retaining an integer anchor and one guard texel.
        let x0=w,x1=0,y0=h,y1=0;
        for(let b=0;b<h;b++)for(let a=0;a<w;a++)if(data[(b*w+a)*4+3]>4){
            x0=Math.min(x0,a-1);x1=Math.max(x1,a+2);
            y0=Math.min(y0,b-1);y1=Math.max(y1,b+2);
        }
        if((w-x1+x0)%2)x1++;
        if((h-y1+y0)%2)y1++;
        if(x0>=x1 || y0>=y1 || x1>w || y1>h)throw Error('Bad pose '+i);
        const rows=[];
        for(let j=y0;j<y1;j++)rows.push(data.subarray((j*w+x0)*4,(j*w+x1)*4));
        frames.push({data:Buffer.concat(rows),w:x1-x0,h:y1-y0});
        origins.push('{'+[(x0+x1-w)/2,(y0+y1-h)/2]+'}');
    }
    // Swim pose from frame 04, separated from the launch splash.
    frames.push(crop(sheet,814,35,162,155,.4,(x,y)=>x>827 && (x>845 || y<143) && (x>871 || y<170)));
    frames.push(crop(pets,28,82,302,388,.17));
    frames.push(crop(pets,698,175,302,266,.226));
    frames.push(crop(pets,360,555,314,394,.19));
    frames.push(crop(pets,390,116,250,255,.233));
    frames.push(crop(pets,45,590,284,362,.191));
    frames.push(crop(fx,367,436,122,155,.26));
    frames.push(crop(fx,353,57,152,134,.33));
    frames.push(crop(fx,855,447,143,137,.30));
    frames.push(crop(fx,517,258,159,110,.34));
    // Compensate for the second (rotated, bilinear) sampling on the LCD.
    for(const {data,w} of frames.slice(0,22)){
        const src=Buffer.from(data);
        for(let j=4*w;j<src.length-4*w;j+=4)if(src[j+3]>200){
            for(let i=j;i<j+3;i++){
                const avg=(src[i-4]+src[i+4]+src[i-4*w]+src[i+4*w])/4;
                data[i]=Math.round(Math.max(0,Math.min(src[j+3],src[i]*1.04+.48*(src[i]-avg))));
            }
        }
    }
    // 色相保护型自然饱和度增强：在量化 256 色调色板之前提升水系角色与特效的色彩饱满度
    for(const {data} of frames){
        for(let p=0;p<data.length;p+=4){
            const a=data[p+3];
            if(a<=4)continue;
            const r=Math.min(255,data[p]*255/a);
            const g=Math.min(255,data[p+1]*255/a);
            const b=Math.min(255,data[p+2]*255/a);
            const maxC=Math.max(r,g,b), minC=Math.min(r,g,b);
            if(maxC<=12 || maxC===minC)continue;
            const darkFade=Math.min(1,(maxC-12)/28);
            const luma=0.2126*r+0.7152*g+0.0722*b;
            const curSat=(maxC-minC)/maxC;
            const gain=1+(0.15+0.34*(1-curSat))*darkFade;
            const dr=r-luma, dg=g-luma, db=b-luma;
            let maxGain=gain;
            for(const d of [dr,dg,db]){
                if(d>0.001)maxGain=Math.min(maxGain,(255-luma)/d);
                else if(d<-0.001)maxGain=Math.min(maxGain,-luma/d);
            }
            const effGain=Math.max(1,Math.min(gain,maxGain));
            data[p]=Math.min(a,Math.round(Math.max(0,Math.min(255,luma+dr*effGain))*a/255));
            data[p+1]=Math.min(a,Math.round(Math.max(0,Math.min(255,luma+dg*effGain))*a/255));
            data[p+2]=Math.min(a,Math.round(Math.max(0,Math.min(255,luma+db*effGain))*a/255));
        }
    }
    const {palette,indices}=paletteFor(Buffer.concat(frames.map(f=>f.data)));
    let pos=0;
    const rows=frames.map(({w,h})=>{
        const row='    {'+pos+', '+w+', '+h+'},';
        pos+=w*h;return row;
    });
    const blob=Buffer.concat([palette,indices,Buffer.alloc((-pos)&3)]);
    console.log('Water:',frames.length,'indexed poses and effects (hollow black tank),',blob.length,'bytes');
    return {blob,header:`
constexpr unsigned WATER_PALETTE=${offset};
constexpr signed char poseOrigin[][2]={${origins.join(',')}};
constexpr Tile waterTiles[] = { // byte offsets after the 256-entry palette
${rows.join('\n')}
};`};
};
