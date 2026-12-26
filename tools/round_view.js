import * as T from 'three';
import {OrbitControls} from 'three/examples/jsm/controls/OrbitControls.js';
import {GLTFLoader} from 'three/examples/jsm/loaders/GLTFLoader.js';
import {RoomEnvironment} from 'three/examples/jsm/environments/RoomEnvironment.js';
const controls=[], loaders=[], panels=[...document.querySelectorAll('main')];
let view=0;
const labels=[
 ['正面 · 上下对称','背面 · 后置接口','正中腰带隐藏合缝，白色圆钮为固定浮雕。下方小孔用于拾音。','下方接口留进气间隙，上方开两条通风缝。'],
 ['前方拆解','后方拆解','圆弧上下壳各高 37 mm，定位舌只允许一个方向装配。','四颗 M2 × 30 螺丝由底部深孔拧入，配合上壳侧插螺母。'],
 ['从后方看底仓','板身与卡口','白板中心右移 1.27 mm，偏左的 ESP32 插口回到中线。','橙色是卡口避让区，实物只占相邻两处。'],
 ['正面透视','背面透视','浅绿色表示线束空间，六轴独立固定。','后口到插座约 15 mm，需用原线确认插头能完全插入。'],
 ['标准窗 · 29 mm','宽窗 · 30.2 mm','按 30 mm 发光区模拟，四边各遮挡 0.5 mm。','按 30 mm 发光区模拟，四角各遮一个直角边 2 mm 的小三角。'],
 ['方形 A05','鼓形 A06','同一比例 · 71.2 × 75 × 74 mm','同一比例 · 主体直径 104.1 mm，高 74 mm'],
 ['侧面 · 轮廓','俯视 · 平顶','上下端平面等大，底部的四个紧固孔不突出桌面。','顶面与底面直径约 77.4 mm，30 mm 棱镜居中。']
];
function coat(m,i){
 const square=i===2;
 const name=m.name;
 if(name==='D10'){
   m.material=new T.MeshPhysicalMaterial({transparent:true,opacity:.27,color:0x79c8ed,side:T.DoubleSide,depthWrite:false,roughness:.08,metalness:.28,clearcoat:1,envMapIntensity:1.7});
   m.add(new T.LineSegments(new T.EdgesGeometry(m.geometry,30),new T.LineBasicMaterial({color:0x568fa7,transparent:true,opacity:.65})));
   const plate=new T.Mesh(new T.PlaneGeometry(29.9,42),new T.MeshBasicMaterial({side:T.DoubleSide,color:0x96def5,transparent:true,opacity:.35,depthWrite:false}));
   plate.rotation.x=Math.PI/4;plate.position.y=58.8;m.add(plate);
   return;
 }
 const mat=m.material;mat.side=T.DoubleSide;
 if(!['Upper','Lower'].includes(name)){
   if(name==='D2'){
     for(const [w,h,z,c] of [[7.95,2.15,-34.03,0x101820],[6.2,.48,-34.11,0xb0bdc4]]){
       let a=new T.Mesh(new T.BoxGeometry(w,h,.1),new T.MeshStandardMaterial({color:c}));
       a.position.set(0,-8.3,z);m.add(a);
     }
   }
   if(name==='Nuts')mat.color.set(0xe4a638);
   if(name==='Screws')mat.color.set(0x53667d);
   return;
 }
 let g=m.geometry;if(g.index)m.geometry=g=g.toNonIndexed();
 const pos=g.getAttribute('position'),colors=new Float32Array(pos.count*3),vec=new T.Vector3(),c=new T.Color();
 for(let j=0;j<pos.count;j+=3){
   vec.set(0,0,0);
   for(let k=0;k<3;k++){
     vec.x+=pos.getX(j+k)/3;vec.y+=pos.getY(j+k)/3;vec.z+=pos.getZ(j+k)/3;
   }
   const {x,y,z}=vec,t=y+27,ax=Math.abs(x),az=Math.abs(z);
   const radius=Math.hypot(x,y),rr=Math.hypot(x,z);
   let hue=name==='Upper'?0xda1426:0xf8f5e9;
   if(square){
   if(Math.abs(y)<3.59 && (ax>34.7||az>34.7||(ax>27&&az>27)))hue=0x19222e;
   if(z>35.15 && radius<11.1 && Math.abs(y)>.001){
     hue=0x161d26;
     if(z>36.36){
       hue=radius<6?0xfffdf4:0xe3ddd4;
     }
   }
   if(t<1.57)hue=0x29303c;
   if(t>73.48&&t<73.99&&rr>23.7&&rr<28)hue=0x922234;
   if(z< -33.1&&z> -34.99&&Math.abs(t-62)<1.01&&ax<16.1)hue=0x401622;

   }else{
     const cy=y-10,rad=Math.hypot(x,cy);
     if(Math.abs(cy)<3.61 && rr>51.05)hue=0x141e2b;
     if(z>49.1&&rad<12.52 && Math.abs(cy)>.001)hue=0x141e2b;
     if(z>52.83&&rad<10.25)hue=rad<6.4?0xfffef5:0xf1eadd;
     if(t>73.48&&t<73.99&&rr>23.7&&rr<28)hue=0xa41c2a;
     // Smooth only the circular skin. Keep edges of holes and the parting band crisp.
     let normal=g.getAttribute('normal');
     for(let k=j;k<j+3;k++){
        const px=pos.getX(k),py=pos.getY(k)-10,pz=pos.getZ(k),r=Math.hypot(px,pz);
        if(Math.abs(Math.hypot(r+8.55,py)-60)<.05 && Math.abs(py)>3.55){
           const f=(r+8.55)/r/60, nx=px*f, ny=py/60, nz=pz*f;
           if(nx*normal.getX(k)+ny*normal.getY(k)+nz*normal.getZ(k)>.988)normal.setXYZ(k,nx,ny,nz);
        }
     }
   }
   c.set(hue);for(let k=0;k<3;k++)c.toArray(colors,3*(j+k));
 }
 g.setAttribute('color',new T.BufferAttribute(colors,3));
 mat.vertexColors=true;mat.color.set(0xffffff);mat.metalness=.085;mat.roughness=.41;
}
function setup(root,i){
 const renderer=new T.WebGLRenderer({antialias:true,alpha:true,preserveDrawingBuffer:true});
 root.appendChild(renderer.domElement);renderer.setPixelRatio(Math.min(2,devicePixelRatio));
 renderer.toneMapping=T.ACESFilmicToneMapping;renderer.toneMappingExposure=1.07;
 const scene=new T.Scene(),camera=new T.OrthographicCamera(-70,70,70,-70,.1,1500);
 const pm=new T.PMREMGenerator(renderer);scene.environment=pm.fromScene(new RoomEnvironment(),.04).texture;scene.environmentIntensity=.72;
 const ctl=new OrbitControls(camera,renderer.domElement);ctl.enablePan=false;ctl.minZoom=.55;ctl.maxZoom=3.5;
 const spot=new T.DirectionalLight(0xfff5e8,2.12);spot.position.set(-66,139,106);scene.add(spot);
 const rim=new T.DirectionalLight(0xc9e6ff,1.55);rim.position.set(43,83,-120);scene.add(rim);
 scene.add(new T.HemisphereLight(0xe9f7ff,0x818392,.67));
 const ct=document.createElement('canvas');ct.width=ct.height=256;const ctx=ct.getContext('2d');
 const grad=ctx.createRadialGradient(128,128,5,128,128,128);
 for(const [s,c] of [[0,.62],[.45,.47],[.68,.24],[.85,.07],[1,0]])grad.addColorStop(s,'rgba(32,40,42,'+c+')');
 ctx.fillStyle=grad;ctx.fillRect(0,0,256,256);
 const shadow=new T.Mesh(new T.PlaneGeometry(138,120),new T.MeshBasicMaterial({transparent:true,map:new T.CanvasTexture(ct),depthWrite:false}));
 shadow.rotation.x=-Math.PI/2;shadow.position.set(4,-27.25,-1);scene.add(shadow);
 const parts={},squareParts={};let span=128;
 function draw(){
   const w=root.clientWidth,h=root.clientHeight;if(!w||!h)return;
   let r=w/h,l=span*.5*Math.max(1,1/r);
   Object.assign(camera,{top:l,bottom:-l,left:-l*r,right:l*r});camera.updateProjectionMatrix();
   renderer.setSize(w,h,false);renderer.render(scene,camera);
 }
 function set(mode){
   const v=[[0,1],[2,2],[3,5],[4,4],[6,6],[0,0],[7,8]][mode][i];
   root.parentNode.querySelector('h2').textContent=labels[mode][i];
   root.parentNode.querySelector('p').textContent=labels[mode][i+2];
   const aim=v===2?60:v===3?-10:v===5?-12:v===6?46:v===8?18:v===7?23:19;
   span=v===2?227:v===3?127:v===5?125:v===6?57:v===8?132:150;
   ctl.target.set(0,aim,0);
   camera.position.set(...[[77,66,180],[-82,58,-180],[89,73,i?-178:178],[0,183,-101],[70,110,i?-165:165],[0,230,-0.01],[0,223,.01],[200,0,0],[0,223,.01]][v]).add(ctl.target);
   camera.zoom=1;ctl.update();
   const showSquare=mode===5&&i===0;
   for(const m of Object.values(parts))m.visible=false;
   for(const m of Object.values(squareParts))m.visible=false;
   for(const [n,m] of Object.entries(showSquare?squareParts:parts)){
     const cap=['Upper','Nuts','D10','D6','D7','D8','D13','D18','Clips'].includes(n);
     m.visible=!(v===3&&cap)&&(n!=='D17'||v===4);
     if(v===6)m.visible=['D13','Upper','D7'].includes(n);
     if(n==='D13'){
       m.scale.x=m.scale.z=v===6?30/27.72:1;
       m.material.color.set(v===6?0x49decd:0x193238);
       m.material.emissive.set(v===6?0x146865:0);
     }
     if(v===5)m.visible=['D0','D15','D16','Lower'].includes(n);
     if(n==='D15'||n==='D16'){m.material.color.set(0xf42f0b);m.visible=m.visible&&[3,4,5].includes(v)}
     if(n==='Lower'){
       if(!m.userData.contours){
          m.userData.contours=new T.LineSegments(new T.EdgesGeometry(m.geometry,33),new T.LineBasicMaterial({color:0x1f4652,transparent:true,opacity:.52}));
          m.add(m.userData.contours)
       }
       m.userData.contours.visible=v===5
     }
     if(n==='D17')m.material.depthWrite=false;
     if(n==='D0')m.material.color.set(0xbcd0d5);
     if(n==='Duct')m.material.color.set([0,1,7,8].includes(v)?0x1b2430:0x288c93);
     if(n==='Screws'&&v===3)m.visible=false;
     m.position.y=v===2?({D10:73,Upper:56,Nuts:56,D6:25,D7:25,D13:25,D8:25,D18:16,Clips:16,Screws:-10}[n]||0):0;
     if(n==='Upper'||n==='Lower'){
       const ghost=v===4;
       m.material.opacity=ghost?.12:1;m.material.transparent=ghost;m.material.depthWrite=!ghost;
       m.material.needsUpdate=true;
     }
   }
   shadow.visible=v!==2&&v!==8;draw();
 }
 function importScene(slot,list){
   return new Promise((res,rej)=>new GLTFLoader().parse(Uint8Array.from(atob(window.assets[slot]),c=>c.charCodeAt(0)).buffer,'',g=>{
     g.scene.traverse(m=>{if(m.isMesh)list[m.name]=m});
     for(const m of Object.values(list)){
       m.geometry.scale(1000,1000,1000);coat(m,slot);m.visible=false;scene.add(m);
     }
     res();
   },rej));
 }
 return Promise.all([importScene(i,parts),i===0?importScene(2,squareParts):Promise.resolve()]).then(()=>{
    controls[i]=set;set(0);
    ctl.addEventListener('change',draw);root.ondblclick=()=>set(view);
    new ResizeObserver(draw).observe(root);
 });
}
Promise.all(panels.map(setup)).then(()=>{
 const btn=[...document.querySelectorAll('button')];
 btn.forEach((b,i)=>b.onclick=()=>{
   view=i;controls.forEach(f=>f(view));btn.forEach(c=>c.classList.toggle('active',b===c));
 });
 document.body.dataset.ready='1';
});
