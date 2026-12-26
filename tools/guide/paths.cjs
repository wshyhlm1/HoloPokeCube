// Compute the PDF clipping boundaries for the original project sheets.
// Keep the original JPEG/PNG streams intact for print, independent of LCD resolution.
const fs=require('fs'),jpeg=require('../../.venv/pack/node_modules/jpeg-js');
const {PNG}=require('../../.venv/pack/node_modules/pngjs');
const folder=process.env.USERPROFILE+'/.gemini/antigravity/brain/37e0484c-ca85-46b2-b555-e91508667d70/';
const out={};
for(const [name,prefix,index] of [
 ['gengar_1','gengar_holo_2x2_sheet_',1],['pikachu_1','pikachu_2x2_holo_',1],
 ['eevee_0','eevee_evolutions_2x2_grid_',0],['squirtle_0','squirtle_2x2_holo_v2_',0],['totodile','',0]
]){
 const file=prefix?folder+fs.readdirSync(folder).find(n=>n.startsWith(prefix)&&n.endsWith('.jpg')):'firmware/art/totodile.png';
 const img=(prefix?jpeg.decode:PNG.sync.read)(fs.readFileSync(file));
 const W=img.width,H=img.height,w=prefix?W>>1:W,h=prefix?H>>1:H,n=w*h,offset=w*index;
 const bg=new Uint8Array(n),Q=[];
 function visit(i){
  if(i<0||i>=n||bg[i])return;
  const j=4*((i/w|0)*W+offset+i%w),r=img.data[j],g=img.data[j+1],b=img.data[j+2];
  if(prefix ? Math.max(r,g,b)<52 : Math.min(r,g,b)>145){bg[i]=1;Q.push(i)}
 }
 for(let i=0;i<n;i++)if(i<w||i>=n-w||i%w===0||i%w===w-1)visit(i);
 while(Q.length){const i=Q.pop();visit(i-w);visit(i+w);if(i%w)visit(i-1);if((i+1)%w)visit(i+1);}
 const seen=bg.slice();
 for(let i=0;i<n;i++)if(!seen[i]){
  const q=[i];seen[i]=1;
  for(let k=0;k<q.length;k++)for(let j of [q[k]-1,q[k]+1,q[k]-w,q[k]+w])
   if(j>=0&&j<n&&!seen[j]){seen[j]=1;q.push(j)}
  if(q.length<Math.max(50,n*.00025))for(const j of q)bg[j]=1;
 }
 let l=w,r=0,t=h,b=0;const lines=[];
 for(let y=0;y<h;y++){
  for(let x=0;x<w;x++)if(!bg[y*w+x]){
   const a=x;while(x<w&&!bg[y*w+x])x++;
   lines.push([a+offset,y,x-a]);l=Math.min(l,a);r=Math.max(r,x);t=Math.min(t,y);b=Math.max(b,y+1);
  }
 }
 console.log(name,W,H,l,t,r,b);
 out[name]={file,W,H,x:l+offset,y:t,w:r-l,h:b-t,lines};
}
fs.writeFileSync('tmp/pdfs/guide/paths.json',JSON.stringify(out));
