// Bake the project's existing JPEG pack into cropped premultiplied RGBA for the LCD.
// From the repository root: npm install --prefix .venv/pack jpeg-js@0.4.4
const jpeg = require('../.venv/pack/node_modules/jpeg-js');
const fs = require('fs');
const src = fs.readFileSync('firmware/include/hd_sprites.h','utf8');
const files = new Map();
for (const [,key,body] of src.matchAll(/const uint8_t jpg_(\w+)\[\d+\] PROGMEM = \{([^}]+)\}/g)) {
    const im = jpeg.decode(Buffer.from(body.match(/0x../g).map(x=>+x)));
    files.set(key, im);
}
const names = ['pikachu','slowpoke','lapras','psyduck','gengar','eevee','squirtle','jigglypuff','snorlax'];
const list = names.flatMap(n=>Array.from({length:4},(_,i)=>n+'_'+i))
    .concat(Array.from({length:11},(_,i)=>'ditto_f'+i),Array.from({length:10},(_,i)=>'bg_'+i));
const creek=['totodile','croconaw'];
const {PNG}=require('../.venv/pack/node_modules/pngjs');
for(const name of creek){
    files.set(name, PNG.sync.read(fs.readFileSync('firmware/art/'+name+'.png')));
}
const data=[],index=[];
let pixels=0;
// 色相保护型自然饱和度增强：提升中低饱和度色彩通透感，保护高饱和不溢色、暗部纯黑不泛灰、高光纯净
function enhanceColor(r, g, b, sat = 1.16, vib = 0.36, shadowCut = 12) {
    const maxC = Math.max(r, g, b);
    const minC = Math.min(r, g, b);
    if (maxC <= shadowCut || maxC === minC) return [r, g, b];
    const darkFade = Math.min(1, (maxC - shadowCut) / 28);
    const luma = 0.2126 * r + 0.7152 * g + 0.0722 * b;
    const curSat = (maxC - minC) / maxC;
    const gain = 1 + ((sat - 1) + vib * (1 - curSat)) * darkFade;
    const dr = r - luma, dg = g - luma, db = b - luma;
    let maxGain = gain;
    for (const d of [dr, dg, db]) {
        if (d > 0.001) maxGain = Math.min(maxGain, (255 - luma) / d);
        else if (d < -0.001) maxGain = Math.min(maxGain, -luma / d);
    }
    const effGain = Math.max(1, Math.min(gain, maxGain));
    return [
        Math.round(Math.max(0, Math.min(255, luma + dr * effGain))),
        Math.round(Math.max(0, Math.min(255, luma + dg * effGain))),
        Math.round(Math.max(0, Math.min(255, luma + db * effGain)))
    ];
}
function add(key,buf,w,h){
    index.push('    {'+pixels+', '+w+', '+h+'}, // '+key);
    data.push(buf); pixels+=buf.length/4;
}
function bake(key) {
    const {width:w,height:h,data:im}=files.get(key);
    if (key.startsWith('bg_')) {
        // 将上半屏暗色天空平滑压黑为 0（棱镜镂空透明），保留高亮月亮/灯光/聚光灯与下半屏地景。
        const idx = Number(key.slice(3));
        const horizons = [76, 68, 78, 68, 74, 84, 76, 74, 78, 74];
        const horizon = horizons[idx] ?? 74;
        const feather = 22;
        // 统计顶部天空区域的基准亮度，用于区分“暗色天幕”和“月亮/灯光等亮元素”
        const topLumas = [];
        for (let y = 2; y < Math.min(18, h); y++) {
            for (let x = 2; x < w - 2; x++) {
                const p = (y * w + x) * 4;
                topLumas.push(0.299 * im[p] + 0.587 * im[p + 1] + 0.114 * im[p + 2]);
            }
        }
        topLumas.sort((a, b) => a - b);
        const skyBase = topLumas[Math.floor(topLumas.length * 0.45)] || 40;
        const keepLo = Math.max(skyBase + 18, 62);
        const keepHi = Math.max(keepLo + 58, 145);
        const rgb = Buffer.alloc(w * h * 3);
        for (let y = 0; y < h; y++) {
            let skyMask = 0;
            if (y <= horizon - feather) skyMask = 1;
            else if (y < horizon) {
                const t = (horizon - y) / feather;
                skyMask = t * t * (3 - 2 * t); // smoothstep 平滑过渡
            }
            for (let x = 0; x < w; x++) {
                const i = y * w + x;
                const r = im[i * 4], g = im[i * 4 + 1], b = im[i * 4 + 2];
                const luma = 0.299 * r + 0.587 * g + 0.114 * b;
                // 亮元素（月亮、星星、灯塔光、聚光灯、灯笼、樱花）保留，其余天空平滑压黑
                let bright = 0;
                if (luma > keepLo) {
                    const u = Math.min(1, (luma - keepLo) / (keepHi - keepLo));
                    bright = u * u * (3 - 2 * u);
                }
                const gain = 1 - skyMask * (1 - bright);
                let nr = Math.round(r * gain), ng = Math.round(g * gain), nb = Math.round(b * gain);
                // 消除极暗 JPEG 压缩噪点，确保棱镜下彻底纯黑不泛灰
                if (skyMask > 0.3 && Math.max(nr, ng, nb) < 14) { nr = ng = nb = 0; }
                else { [nr, ng, nb] = enhanceColor(nr, ng, nb, 1.13, 0.30, 14); }
                rgb[i * 3] = nr; rgb[i * 3 + 1] = ng; rgb[i * 3 + 2] = nb;
            }
        }
        return add(key, rgb, w, h);
    }
    const whiteKey=creek.includes(key);
    const n=w*h, peak=new Uint8Array(n), outside=new Uint8Array(n);
    const todo=[];
    for(let i=0;i<n;i++) peak[i]=Math.max(im[4*i],im[4*i+1],im[4*i+2]);
    // Mark only dark regions reachable from an outside edge. Never key out the eyes.
    function visit(i){
        if(i>=0 && i<n && !outside[i] && (whiteKey?Math.min(im[i*4],im[i*4+1],im[i*4+2])>=124:peak[i]<26)){ outside[i]=1;todo.push(i); }
    }
    for(let i=0;i<n;i++)if(i<w||i>=n-w||i%w===0||i%w===w-1)visit(i);
    while(todo.length){
        const i=todo.pop();visit(i-w);visit(i+w);
        if(i%w)visit(i-1);if(i%w!==w-1)visit(i+1);
    }
    // PNGs use a white colour key. Only key connected exterior pixels so that
    // teeth, eye highlights and pale markings stay opaque inside the outlines.
    // Remove detached JPEG speckles without deleting the notes, droplets or question mark.
    const seen=new Uint8Array(n);
    for(let i=0;i<n;i++){
        if(seen[i]||outside[i])continue;
        const q=[i];seen[i]=1;
        let brightest=0;
        for(let k=0;k<q.length;k++){
            const p=q[k];brightest=Math.max(brightest,peak[p]);
            for(const j of [p-w,p+w,p-1,p+1])if(j>=0 && j<n && !seen[j] && !outside[j]){
                q.push(j);seen[j]=1;
            }
        }
        if(q.length<8||brightest<54)for(const p of q)outside[p]=1;
    }
    let x0=w,y0=h,x1=0,y1=0;
    const halo=/pikachu_2|lapras_2|psyduck_2|eevee_3|squirtle_2/.test(key);
    for(let i=0;i<n;i++){
        const x=i%w,y=(i/w)|0;
        if(outside[i]){im.fill(0,4*i,4*i+4);continue;}
        x0=Math.min(x,x0);y0=Math.min(y,y0);x1=Math.max(x1,x);y1=Math.max(y1,y);
        // Existing special effects were photographed over black. Dark glow is additive.
        const inEffect=(key==='lapras_2'||key==='squirtle_2') ? x>w*.59 :
          key==='pikachu_2' ? Math.abs(x-w*.5)>w*.18 && y>h*.31 :
          key==='eevee_3' ? Math.abs(x-w*.5)>w*.27 :
          key==='psyduck_2' && (Math.abs(x-w*.5)>w*.24 || y<h*.18);
        if(whiteKey){
            // The antialiased exterior stroke is dark ink on white.
            if(outside[i-1]||outside[i+1]||outside[i-w]||outside[i+w]){
                const bg=Math.max(0,Math.min(im[i*4],im[i*4+1],im[i*4+2])-10);
                for(let c=0;c<4;c++)im[4*i+c]-=bg;
            }
        }else if(halo && inEffect)im[4*i+3]=Math.min(255,peak[i]*2);
        else if(outside[i-1]||outside[i+1]||outside[i-w]||outside[i+w]){
            const local=Math.max(peak[i],peak[i+1],peak[i-1],peak[i+w],peak[i-w]);
            im[4*i+3]=Math.round(255*peak[i]/Math.max(local,52));
        }
    }
    if(x0>=x1||y0>=y1)throw Error('Empty asset '+key);
    const sw=x1-x0+1,sh=y1-y0+1,scale=104/Math.max(sw,sh);
    const W=Math.round(sw*scale)+4,H=Math.round(sh*scale)+4;
    const packed=Buffer.alloc(W*H*4);
    // Area resampling in premultiplied space. Two empty texels protect all edges.
    for(let j=2;j<H-2;j++)for(let i=2;i<W-2;i++){
        const u=x0+(i-2)*sw/(W-4),v=y0+(j-2)*sh/(H-4),U=u+sw/(W-4),V=v+sh/(H-4);
        const sum=[0,0,0,0];
        for(let y=Math.floor(v);y<V;y++)for(let x=Math.floor(u);x<U;x++){
            const a=(Math.min(U,x+1)-Math.max(u,x))*(Math.min(V,y+1)-Math.max(v,y));
            for(let c=0;c<4;c++)sum[c]+=a*im[(y*w+x)*4+c];
        }
        for(let c=0;c<4;c++)packed[(j*W+i)*4+c]=Math.round(Math.min(sum[c],sum[3])/((U-u)*(V-v)));
    }
    // 对预乘 RGBA 精灵做去预乘 -> 自然饱和度增强 -> 重新预乘，保持边缘抗锯齿无瑕疵
    for(let p=0;p<packed.length;p+=4){
        const a=packed[p+3];
        if(a<=4)continue;
        const r=Math.min(255,packed[p]*255/a);
        const g=Math.min(255,packed[p+1]*255/a);
        const b=Math.min(255,packed[p+2]*255/a);
        const [nr,ng,nb]=enhanceColor(r,g,b,1.16,0.36,12);
        packed[p]=Math.min(a,Math.round(nr*a/255));
        packed[p+1]=Math.min(a,Math.round(ng*a/255));
        packed[p+2]=Math.min(a,Math.round(nb*a/255));
    }
    add(key,packed,W,H);
}
for(const name of [...list,...creek])bake(name);
const water=require('./pack_water.cjs')(pixels);
const atlas=Buffer.concat([...data,water.blob]);
if(atlas.length>2640000)throw Error('Atlas exceeds budget: '+atlas.length);
fs.writeFileSync('firmware/habitat.bin',atlas);
fs.writeFileSync('firmware/include/habitat_index.h',`#pragma once
// Generated by tools/pack_habitat.cjs. Offsets in 32-bit words unless noted.
struct Tile { unsigned int offset; unsigned short w,h; };
constexpr int HD_PET_COUNT=11, HD_DITTO_FORMS=11;
constexpr int TOTODILE_TILE=${list.length}, CROCONAW_TILE=${list.length+1};
constexpr Tile tiles[] = {
${index.join('\n')}
};
${water.header}
constexpr unsigned atlasBytes=${atlas.length};
`);
console.log('49 transparent poses, 10 backgrounds + procedural stream,',atlas.length,'bytes');
