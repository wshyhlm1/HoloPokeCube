// Export the project's existing premultiplied sprite tiles as PNG for print layout.
const {PNG}=require('../../.venv/pack/node_modules/pngjs'),fs=require('fs');
const src=fs.readFileSync('firmware/habitat.bin'),dir='tmp/pdfs/guide/';
fs.mkdirSync(dir,{recursive:true});
for(const [,start,w,h,name] of fs.readFileSync('firmware/include/habitat_index.h','utf8').matchAll(/\{(\d+), (\d+), (\d+)\}, \/\/ (\w+)/g)){
 if (name!=='ditto_f1')continue;
 const im=new PNG({width:+w,height:+h});
 for(let i=0;i<w*h*4;i+=4){
  const a=im.data[i+3]=src[start*4+i+3];
  if(a)for(let k=0;k<3;k++)im.data[i+k]=Math.min(255,Math.round(src[start*4+i+k]*255/a));
 }
 fs.writeFileSync(dir+name+'.png',PNG.sync.write(im));
}
