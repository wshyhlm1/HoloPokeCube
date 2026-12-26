const fs=require('fs'),assert=require('assert/strict');
const {PNG}=require('../.venv/pack/node_modules/pngjs');
const wasm=new WebAssembly.Module(fs.readFileSync('.venv/habitat.wasm'));
function fresh(){
  const e=new WebAssembly.Instance(wasm,{env:{sqrtf:Math.sqrt,fabsf:Math.abs,
    sinf:Math.sin,cosf:Math.cos,fmodf:(x,y)=>x%y}}).exports;
  new Uint8Array(e.memory.buffer,e.loadAtlas()).set(fs.readFileSync('firmware/habitat.bin'));
  return e;
}
const mounts=[[0,0,1],[0,0,-1],[0,-1,0],[.6,.8,0],[-.62,-.81,.18]];
for(const axis of mounts){
  const e=fresh();
  let ms=500,changes=0;
  function hold(frames,g,rate=0,enabled=1){
    for(let i=0;i<frames;i++){
      ms+=12;
      changes+=e.flipSample(ms,...axis.map(a=>a*g+.01*Math.sin(ms)),rate,enabled);
    }
  }
  hold(50,1,0,0);hold(50,-1,0,0);hold(50,1);
  // Sustained sideways tilt must never qualify as inversion.
  for(let i=0;i<60;i++){
    ms+=12;
    changes+=e.flipSample(ms,...(axis[2]===0?[0,0,1]:[1,0,0]),0,1);
  }
  hold(50,-1,135);hold(45,-1.6);hold(16,-1);
  ms+=200;hold(16,-1);hold(40,1);
  assert.equal(changes,0,'disabled, shake, short flips and IMU gaps');
  hold(40,-1);assert.equal(changes,1);
  hold(500,-1);hold(18,1);hold(70,-1);assert.equal(changes,1,'latch');
  hold(60,1);assert.equal(changes,1,'return only rearms');
  hold(40,-1);assert.equal(changes,2);
}
// Measured upright and inverted readings from the user's module. Magnitude
// and direction differ from ideal gravity, but persist while it is held still.
{
  const e=fresh(); let ms=0,changes=0;
  const upright=[.62,-.77,.42],inverted=[-.46,.49,-.44];
  function hold(vector,frames,rate=0,enabled=1){
    for(let i=0;i<frames;i++){
      ms+=12;
      changes+=e.flipSample(ms,...vector,rate,enabled);
    }
  }
  hold(upright,50,0,0);hold(inverted,50,0,0);
  assert.equal(changes,0,'disabled with weak inverted gravity');
  hold(upright,50);
  hold(inverted,20);
  assert.equal(changes,0,'brief inversion must not switch');
  hold(inverted,15);
  assert.equal(changes,1,'observed inverted pose should switch');
  hold(inverted,100);
  assert.equal(changes,1,'hold inverted must not retrigger');
  hold(upright,50);
  hold(inverted,50);
  assert.equal(changes,2,'upright rearms');
  hold(upright,50);
  const weak=inverted.map(x=>x*.70);
  hold(weak,70);
  assert.equal(changes,2,'near-freefall is rejected');
  hold(inverted,70,90);
  assert.equal(changes,2,'rotation is rejected');
}
{
  const e=fresh(); let ms=0,changes=0;
  function hold(v,frames){
    for(let i=0;i<frames;i++){ms+=12;changes+=e.flipSample(ms,...v,0,1);}
  }
  hold([0,0,1],50);
  const steep=55*Math.PI/180;
  hold([Math.sin(steep),0,-Math.cos(steep)],100);
  assert.equal(changes,0,'55 degree lean from fully inverted must not switch');
  hold([0,0,-1],15);
  ms+=200;
  hold([0,0,-1],15);
  assert.equal(changes,0,'missing samples reset the dwell');
  hold([0,0,-1],20);
  assert.equal(changes,1,'continuous inverted dwell switches');
  hold([0,0,1],40);
  // 35 度手持倾斜倒扣也应稳定进入鱼缸
  const natural=35*Math.PI/180;
  hold([Math.sin(natural),0,-Math.cos(natural)],35);
  assert.equal(changes,2,'35 degree handheld inverted tilt should switch');
}
// Enclosed C3: the old 0.85 g startup gate never armed at rest. Cover
// either mounting polarity and unequal gravity magnitudes on the two faces.
for(const [rest,opposite] of [[-.66,1.32],[1.32,-.66],[-.65,.68]]){
  const e=fresh();let ms=0,changes=0;
  function pose(z,frames,spin=0,x=z>1?.12:-.07,y=z>1?-.17:.01){
    for(let i=0;i<frames;i++){
      ms+=12;
      changes+=e.flipSample(ms,x,y,z+.01*Math.sin(i),spin,1);
    }
  }
  pose(rest,60);pose(0,80,0,1);pose(opposite,50,120);pose(opposite,12);
  assert.equal(changes,0,'sideways, fast and brief movement');
  pose(opposite,14);assert.equal(changes,1,'assembled unit enters by 300 ms');
  pose(opposite,60);pose(rest,12);pose(opposite,60);
  assert.equal(changes,1,'brief return does not rearm');
  pose(rest,50);pose(opposite,45);
  assert.equal(changes,2,'low gravity return rearms the switch');
}
if(process.argv.includes('--flip-only')){
  for(const i of [5,7])assert.equal(fresh().motion(i),i,'flip progress / dropout '+i);
  console.log('Flip checks passed: mounts, measured poses, timing, latch, gaps, motion rejection');
  process.exit(0);
}
const e=fresh(),seen=new Set(),grid=new PNG({width:1000,height:750});
for(let i=0;i<grid.data.length;i+=4)grid.data.set([10,17,32,255],i);
function capture(index,buf){
  for(let y=0;y<240;y++)for(let x=0;x<240;x++){
    const p=(y*240+x)*2, v=(buf[p]<<8)|buf[p+1];
    const d=((y+5+250*Math.floor(index/4))*grid.width+x+5+250*(index%4))*4;
    grid.data.set([(v>>11)*255/31,(v>>5&63)*255/63,(v&31)*255/31,255],d);
  }
}
const out=fs.openSync('.venv/aquarium.rgb','w');
const commands={
  84:1, 146:1, 198:4, 240:3, 286:2, 335:1, 400:3, 439:2,
  483:3, 503:1, 570:3, 606:2, 646:3, 681:2, 733:1
};
const poses=new Set(),scenery=new Set(),foods=new Set();
for(let i=0;i<15*120;i++){
  const t=i/15,cmd=commands[i]||0,dark=t>=50 && t<53;
  const p=e.tank(0,t,.35*Math.sin(t*1.6),cmd,!dark);
  const buf=new Uint8Array(e.memory.buffer,p,115200);
  const ids=new Set(),meal=new Set();
  for(let f=0;f<3;f++){
    const pet=e.swimmer(f,0),x=e.swimmer(f,1),y=e.swimmer(f,2);
    ids.add(pet);seen.add(pet);
    assert(x>-45 && x<285 && y>8 && y<205,'swimmer bounds '+[i,f,x,y]);
    const pose=e.swimmer(f,8);
    if(pose>=0)poses.add(pose);
    if(cmd===1){meal.add(e.swimmer(f,7));foods.add(e.swimmer(f,7));}
    if(commands[i-56]===1)assert(e.swimmer(f,6)>=(i-56)/15,'missed meal '+[i,f,pet]);
  }
  if(cmd===1)assert.equal(meal.size,3,'distinct snacks');
  assert.equal(ids.size,3);
  assert.equal(e.swimmer(0,4),Number(i>=198 && i<423),'evolution window');
  if(dark)assert(buf[0]===0 && buf[1]===0,'hologram background');
  scenery.add(e.swimmer(0,5));
  if(i===945)assert.equal(e.swimmer(0,5),3,'keep chosen scene for 20s');
  if(i===947)assert.equal(e.swimmer(0,5),4,'background rotation');
  const cell=[23,52,60,94,175,225,344,389,429,543,600,773].indexOf(i);
  if(cell>=0)capture(cell,buf);
  if(t<53)fs.writeSync(out,buf);
}
fs.closeSync(out);
assert.deepEqual(seen,new Set([1,3,4,7,10,11,12,13]));
assert.equal(poses.size,16);
assert.equal(scenery.size,6);
assert.equal(foods.size,8);
fs.writeFileSync('aquarium_showcase.png',PNG.sync.write(grid));
console.log(mounts.length,'mounts, 120s tank, 8 swimmers, 16 poses, 6 scenes, 8 snacks, feeding and evolution passed.');
// Repeat complete meals at different frame rates and tilt extremes. Changing
// the initial companion also exercises every species in the rotation.
for(const [fps,start] of [[8,1],[15,3],[24,4],[11,7]]){
  const m=fresh(),sets=[new Set(),new Set(),new Set()];
  let step=0;
  function frame(cmd){
    const sec=step++/fps;
    m.tank(start,sec,Math.sin(sec*2),cmd,1);
  }
  frame(0);
  assert.equal(m.swimmer(2,0),start===7?10:start);
  for(let meal=0;meal<16;meal++){
    for(let i=0;i<fps*4 && (m.swimmer(0,9)>=0 || [0,1,2].some(j=>Math.abs(m.swimmer(j,1)-120)>90));i++)frame(0);
    const since=step/fps;
    frame(1);
    const assigned=[0,1,2].map(f=>m.swimmer(f,7));
    assert.equal(new Set(assigned).size,3);
    for(let j=0;j<3;j++)sets[j].add(assigned[j]);
    for(let j=1;j<4*fps;j++)frame(j===fps && meal%4===0?3:0);
    for(let j=0;j<3;j++){
      const dt=m.swimmer(j,6)-since;
      assert(dt>.72 && dt<4,'bite timing '+[start,fps,meal,j,m.swimmer(j,0),dt]);
    }
    for(let j=0;j<fps;j++)frame(0);
  }
  for(const menu of sets)assert.equal(menu.size,8);
}
console.log('64 repeated meals passed at 8, 11, 15 and 24 fps.');
{
  const a=fresh(),b=fresh();
  a.tank(0,0,0,0,1);b.tank(0,0,0,0,1);
  const still=new Uint8Array(a.memory.buffer,a.tank(0,.5,0,0,1),480*185);
  const look=new Uint8Array(b.memory.buffer,b.tank(0,.5,0,8,1),480*185);
  assert(still.some((v,i)=>v!==look[i]),'a knock moves swimmers above the cue');
  assert.equal(b.swimmer(0,11),-20,'unconfirmed input must not feed');
  let last=0;
  for(let i=0;i<100;i++){
    const t=.6+i/20;
    b.tank(0,t,0,i===0?1:0,1);
    if([0,1,2].every(j=>b.swimmer(j,3))){last=t;break;}
  }
  assert(last>0);
  b.tank(0,last+.1,0,1,1);
  assert(b.swimmer(0,11)<last,'keep the bite visible');
  for(let i=2;i<=6;i++)b.tank(0,last+.1*i,0,0,1);
  assert(b.swimmer(0,11)>=last+.49 && b.swimmer(0,11)<=last+.61,'release queued meal');
}
// A burst of inputs is coalesced to one follow-up, even across a slow frame.
{
  const m=fresh();
  for(let i=0;i<160;i++)m.tank(0,i/20,0,[5,15,25].includes(i)?1:0,1);
  for(let j=0;j<3;j++)assert.equal(m.swimmer(j,10),2,'one queued meal');
  for(let i=160;i<260;i++)m.tank(0,i/20,0,[160,162,164].includes(i)?2:0,1);
  assert.equal(m.swimmer(0,0),12);
  assert.equal(m.swimmer(1,0),13);
  assert.equal(m.swimmer(2,0),10);
  for(let i=0;i<200;i++){
    m.tank(0,81546+i/20,0,i===40?1:0,1);
    for(let j=0;j<3;j++)assert(Number.isFinite(m.swimmer(j,1)));
  }
  console.log('Queued meals, guest changes and late scene clock passed.');
}
