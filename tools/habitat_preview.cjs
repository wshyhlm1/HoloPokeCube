// Validate every pose against a high-contrast surround and render the firmware under synthetic inputs.
const fs=require('fs'),assert=require('assert');
const {PNG}=require('../.venv/pack/node_modules/pngjs');
const wasm=new WebAssembly.Module(fs.readFileSync('.venv/habitat.wasm'));
function start(){
  const e=new WebAssembly.Instance(wasm,{env:{sqrtf:Math.sqrt,fabsf:Math.abs,sinf:Math.sin,cosf:Math.cos,fmodf:(x,y)=>x%y}}).exports;
  new Uint8Array(e.memory.buffer,e.loadAtlas()).set(fs.readFileSync('firmware/habitat.bin'));
  return e;
}
function blit(png,x,y,buf,stride=1){
  for(let j=0;j<240;j+=stride)for(let i=0;i<240;i+=stride){
    const p=(j*240+i)*2, v=(buf[p]<<8)|buf[p+1];
    const a=((y+j/stride)*png.width+x+i/stride)*4;
    png.data[a]=(v>>11)*255/31;png.data[a+1]=(v>>5&63)*255/63;png.data[a+2]=(v&31)*255/31;png.data[a+3]=255;
  }
}
const e=start(), sheet=new PNG({width:960,height:840});
for(let i=0;i<=3;i++)assert.strictEqual(e.motion(i),i,'impulse trace '+i);
assert.strictEqual(e.motion(4),4,'button debounce, thresholds and clock wrap');
assert.strictEqual(e.motion(5),5,'neutral pose, deadband and flip progress');
assert.strictEqual(e.motion(6),6,'capture first tap and enforce story grace boundaries');
assert.strictEqual(e.motion(7),7,'buffer exactly one breath and pause flip clock across short gaps');
assert.strictEqual(e.motion(8),8,'ease interrupted motion over 180 ms via the short arc');
const raw=(e,p)=>new Uint8Array(e.memory.buffer,p,115200);
fs.mkdirSync('output',{recursive:true});
for (const bg of [0,1]){
  const cover=new PNG({width:240,height:240});
  blit(cover,0,0,raw(e,e.opening(bg)));
  assert(cover.data[(60*240+168)*4]>230,'pinwheel hub missing');
  // 天空已透明化为纯黑，检查下半屏地面区域在 showBg=1 时非黑、showBg=0 时为黑
  const ground=(220*240+20)*4;
  assert.equal(cover.data[ground]===0 && cover.data[ground+1]===0 && cover.data[ground+2]===0,!bg);
  fs.writeFileSync(bg?'output/opening.png':'output/opening-black.png',PNG.sync.write(cover));
}
// Ignore the top icon and name area. The sprite itself must respond even
// before a pending knock has become a gesture.
for(let p=0;p<11;p++){
  const a=start(),b=start();
  a.draw(p,0,0,0,0,0,0);b.draw(p,0,0,0,0,0,0);
  const left=raw(a,a.draw(p,.5,0,0,0,0,0)),right=raw(b,b.draw(p,.5,0,0,0,0,8));
  assert(left.subarray(60*480,175*480).some((v,i)=>right[60*480+i]!==v),'body feedback '+p);
  assert.equal(a.stats(0),b.stats(0),'pending tap must preserve the story');
}
console.log('Grace periods, buffered breath, interrupted poses and body feedback passed.');
// Compare the label at the moment of the pose change, including Ditto's
// borrowed colours, reveal, temporary forms, and the return to normal.
const badges=new PNG({width:750,height:500});
for(let i=0;i<badges.data.length;i+=4)badges.data.set([10,17,32,255],i);
function checkLabel(m,pet,t,action,want,cell){
  const tile=raw(m,m.draw(pet,t,0,0,0,0,action));
  assert.equal(m.stats(5),want,'name for pet '+pet+' at '+t);
  if(cell!==undefined)blit(badges,5+250*(cell%3),5+250*Math.floor(cell/3),tile);
}
for(let p=0;p<11;p++){
  const normal=start();
  checkLabel(normal,p,0,0,p,p===0?0:undefined);
  checkLabel(normal,p,.3,4,p);
  const evolved=p===6?[17,22,23][normal.stats(3)]:p+11;
  checkLabel(normal,p,2.5,0,evolved,p===0?1:p===10?2:undefined);
  checkLabel(normal,p,15.5,0,p);
  if(p===2 || p===10)continue;
  const fake=start();
  checkLabel(fake,p,0,9,p,p===0?3:undefined);
  checkLabel(fake,p,.4,2,2);
  checkLabel(fake,p,.75,0,2,p===0?4:undefined);
  checkLabel(fake,p,3.5,0,2,p===0?5:undefined);
  const timed=start();
  checkLabel(timed,p,0,9,p);
  checkLabel(timed,p,4,0,2);
}
const mimic=start();
mimic.draw(2,0,0,0,0,0,2);
mimic.draw(2,1.7,0,0,0,0,0);
assert.notEqual(mimic.stats(5),2,'name follows copied form');
checkLabel(mimic,2,1.8,2,2);
fs.writeFileSync('names_showcase.png',PNG.sync.write(badges));
for(let i=0;i<49;i++){
  const key=i<47?i:i+10;
  const tile=raw(e,e.pose(key,1.54,0));
  assert(tile[0]===0x66 && tile[1]===0x57);
  for(let y=0;y<240;y++)for(let x=0;x<240;x++){
    if(x>=38&&x<=202&&y>=38&&y<=202)continue;
    const j=2*(240*y+x);
    assert(tile[j]===tile[0]&&tile[j+1]===tile[1], 'nontransparent edge on '+i);
  }
  blit(sheet,i%8*120,Math.floor(i/8)*120,tile,2);
  // Rotated and reflected sprites must still leave empty corners transparent.
  for(const scale of [-.96,1.05]){
    const rotated=raw(e,e.pose(key,scale,.23));
    for(const [x,y] of [[73,51],[51,167],[187,165],[167,189]]) {
      const j=(y*240+x)*2;
      assert(rotated[j]===0x66 && rotated[j+1]===0x57,'rotated border '+i);
    }
  }
}
fs.writeFileSync('.venv/alpha-proof.png',PNG.sync.write(sheet));
const signals=new PNG({width:1250,height:250});
for(let i=0;i<signals.data.length;i+=4)signals.data.set([10,17,32,255],i);
for(let i=1;i<=5;i++){
  const test=start(),p=[0,1,7,6,4][i-1];
  test.draw(0,0,0,0,0,0,8);
  assert.strictEqual(test.stats(4),0,'pending tap should not announce a gesture');
  test.draw(p,.22,0,0,0,0,i===5?7:i);
  assert.strictEqual(test.stats(4),i,'show cue immediately');
  let tile=raw(test,test.draw(p,.55,0,0,0,0,0));
  blit(signals,5+250*(i-1),5,tile);
  assert.strictEqual(test.stats(4),i,'keep cue visible');
  test.draw(p,1.55,0,0,0,0,0);
  assert.strictEqual(test.stats(4),0,'dismiss cue');
  test.draw(p,2,0,0,0,0,1);
  test.draw(p,2.2,0,0,0,0,2);
  assert.strictEqual(test.stats(4),2,'new cue replaces old cue');
  test.draw((p+1)%10,0,0,0,0,0,0);
  assert.strictEqual(test.stats(4),0,'manual scene change clears cue');
}
fs.writeFileSync('gesture_showcase.png',PNG.sync.write(signals));
const grid=new PNG({width:1250,height:500});
for(let i=0;i<grid.data.length;i+=4)grid.data.set([10,17,32,255],i);
const fd=fs.openSync('.venv/habitat.rgb','w');
const evo=new PNG({width:1250,height:500});
evo.data.set(grid.data);
const creek=new PNG({width:1000,height:500});
for(let i=0;i<creek.data.length;i+=4)creek.data.set([10,17,32,255],i);
for(let p=0;p<11;p++){
  const e=start();
  for(let i=0;i<(p===10?360:150);i++){
    const t=i/15,b=Math.pow(.5+.5*Math.sin(t*10),4)*.35;
    const cmd=p===10?({0:1,45:2,89:3,132:4,187:1,225:2,273:3}[i]||0):i===0?[1,2,3,2,3,1,3,2,1,2][p]:i===80?4:0;
    const buf=raw(e,e.draw(p,t,Math.sin(t)*.18,0,b,0,cmd));
    if(p===10){
      const cell=[9,73,104,139,157,201,239,293].indexOf(i);
      if(cell!==-1)blit(creek,5+(cell%4)*250,5+Math.floor(cell/4)*250,buf);
      assert.strictEqual(e.stats(1),i>=132&&i<357?1:0,'creek evolution timer '+i);
    }else if(i===[17,68,47,32,36,39,40,52,66,39][p])blit(grid,5+(p%5)*250,5+Math.floor(p/5)*250,buf);
    if(p<10&&i===114)blit(evo,5+(p%5)*250,5+Math.floor(p/5)*250,buf);
    fs.writeSync(fd,buf);
  }
  const test=start(), episodes=new Set();
  let prev=0,last=0;
  for(let i=0;i<160;i++){
    test.draw(p,i,0,0,0,0,0);
    assert.strictEqual(test.stats(4),0,'auto action must not show feedback');
    let id=test.stats(0);
    if(id && id!==prev){
      assert(test.stats(2),'manual episode without input');
      assert.notStrictEqual(id,last,'identical consecutive events '+p);
      last=id;episodes.add(id);
    }
    prev=id;
  }
  assert.strictEqual(episodes.size,3,'daily pool '+p);
  const rescue=start();
  rescue.draw(p,0,0,0,0,0,2);
  rescue.draw(p,3,0,0,0,0,1);
  const context=rescue.stats(0);
  const ordinary=start();ordinary.draw(p,0,0,0,0,0,1);
  if(p===1||p===2||p===9)assert.notStrictEqual(context,ordinary.stats(0),'context '+p);
  const actions=new Set();
  for(let g=1;g<=4;g++){
    const m=start();
    m.draw(p,0,0,0,0,0,g);
    actions.add(m.stats(0));assert(m.stats(0)>0);
    if(g===4){
      assert(m.stats(1));m.draw(p,12,0,0,0,0,1);assert(m.stats(1));
      m.draw(p,15.1,0,0,0,0,0);assert(!m.stats(1));
    }
    m.draw(p,19,0,0,0,0,5);assert(!m.stats(0));
    const dark=raw(m,m.draw(p,20,0,0,0,0,6));
    assert(dark[0]===0&&dark[1]===0,'black backdrop');
  }
  assert.strictEqual(actions.size,4,'different reactions '+p);
}
fs.closeSync(fd);
fs.writeFileSync('creek_showcase.png',PNG.sync.write(creek));
fs.writeFileSync('habitat_showcase.png',PNG.sync.write(grid));
fs.writeFileSync('evolution_showcase.png',PNG.sync.write(evo));
// Repeated breaths cycle through different forms even during an active event.
const forms=new PNG({width:750,height:250}),fox=start(),seen=new Set();
for(let i=0;i<forms.data.length;i+=4)forms.data.set([10,17,32,255],i);
let previous=-1;
for(let i=0;i<30&&seen.size<3;i++){
  fox.draw(6,i*4,0,0,0,0,4);
  const form=fox.stats(3);
  assert.notStrictEqual(form,previous);
  previous=form;seen.add(form);
  for(let f=1;f<=28;f++){
    const buf=raw(fox,fox.draw(6,i*4+f/15,0,0,0,0,0));
    if(f===28){
      assert.equal(fox.stats(5),[17,22,23][form]);
      blit(forms,5+250*form,5,buf);
    }
  }
}
assert.strictEqual(seen.size,3);
fs.writeFileSync('eevee_forms.png',PNG.sync.write(forms));
console.log('49 poses, 33 daily events, 44 responses, 5 cues, sleep and evolution timers, 1860 video frames passed.');
