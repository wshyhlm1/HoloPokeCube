import * as T from 'three';
import {OrbitControls} from 'three/examples/jsm/controls/OrbitControls.js';
import {GLTFLoader} from 'three/examples/jsm/loaders/GLTFLoader.js';
import {RoomEnvironment} from 'three/examples/jsm/environments/RoomEnvironment.js';
const controls=[], loaders=[], panels=[...document.querySelectorAll('main')];
let view=0;
const schemes=[
  [0xf6f1e3,0x7eb2a6,0x2d585b],
  [0x303d53,0x263343,0xfa8820],
  [0x175458,0xc98952,0xf2c677]
];
function coat(m,i){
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
   let hue=schemes[i][name==='Upper'?0:1];
   if(i===0){
      if((z>35&&ax<4)|| (z>34&&Math.hypot(x,y)<5.28&&Math.hypot(x,y)>4.03))hue=0xc1985b;
      if(Math.abs(y)<.74&&(ax>34||az>34)&&Math.hypot(x,y)>5.25)hue=0x305354;
      if(t<1.58)hue=0x385757;
   }
   if(i===1){
      if((t>24.79&&t<28.52)||(t>73.35&&t<73.99)||(ax>36.52&&az<14&&t<25))hue=schemes[i][2];
      if(az>35&&t>46&&t<59&&ax<24&&az<36.49)hue=0xff9636;
      if(t<9.1||ax>37.02&&t>30)hue=0x151e2d;
   }
   if(i===2){
      if(t>25.48&&t<28.52||t>73.28&&t<73.99)hue=schemes[i][2];
      if(t<3.22)hue=0x553c32;
      if(t>5.4&&t<23.55&&Math.hypot(x,z)>45&&Math.hypot(x,z)<46.92)hue=0x995127;
   }
   if(Math.abs(t-27)<.001)hue=schemes[i][0];
   c.set(hue);for(let k=0;k<3;k++)c.toArray(colors,3*(j+k));
 }
 g.setAttribute('color',new T.BufferAttribute(colors,3));
 mat.vertexColors=true;mat.color.set(0xffffff);mat.metalness=i===1?.32:.04;mat.roughness=i===1?.38:.57;
}
function setup(root,i){
 const renderer=new T.WebGLRenderer({antialias:true,alpha:true,preserveDrawingBuffer:true});
 root.appendChild(renderer.domElement);renderer.setPixelRatio(Math.min(2,devicePixelRatio));
 renderer.toneMapping=T.ACESFilmicToneMapping;renderer.toneMappingExposure=1.22;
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
 const parts={};let span=128;
 function draw(){
   const w=root.clientWidth,h=root.clientHeight;if(!w||!h)return;
   let r=w/h,l=span*.5*Math.max(1,1/r);
   Object.assign(camera,{top:l,bottom:-l,left:-l*r,right:l*r});camera.updateProjectionMatrix();
   renderer.setSize(w,h,false);renderer.render(scene,camera);
 }
 function set(v){
   const aim=v===2?60:v===3?-10:v===5?-12:20;
   span=v===2?227:v===3?109:v===5?102:145;
   ctl.target.set(0,aim,0);
   camera.position.set(...[[93,77,180],[-82,58,-180],[89,73,178],[0,219,67],[70,110,165],[0,230,0.01]][v]).add(ctl.target);
   camera.zoom=1;ctl.update();
   for(const [n,m] of Object.entries(parts)){
     const cap=['Upper','Nuts','D10','D6','D7','D8','D13','D18','Clips'].includes(n);
     m.visible=!(v===3&&cap)&&(n!=='D17'||v===4);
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
     m.position.y=v===2?({D10:73,Upper:56,Nuts:56,D6:25,D7:25,D13:25,D8:25,D18:16,Clips:16,Screws:-10}[n]||0):0;
     if(n==='Upper'||n==='Lower'){
       const ghost=v===4;
       m.material.opacity=ghost?.12:1;m.material.transparent=ghost;m.material.depthWrite=!ghost;
       m.material.needsUpdate=true;
     }
   }
   shadow.visible=v!==2;draw();
 }
 return new Promise((res,rej)=>new GLTFLoader().parse(Uint8Array.from(atob(window.assets[i]),c=>c.charCodeAt(0)).buffer,'',g=>{
   g.scene.traverse(m=>{if(m.isMesh)parts[m.name]=m});
   for(const m of Object.values(parts)){
     m.geometry.scale(1000,1000,1000);coat(m,i);scene.add(m);
   }
   controls[i]=set;set(0);
   ctl.addEventListener('change',draw);root.ondblclick=()=>set(view);
   new ResizeObserver(draw).observe(root);res();
 },rej));
}
Promise.all(panels.map(setup)).then(()=>{
 const btn=[...document.querySelectorAll('button')];
 btn.forEach((b,i)=>b.onclick=()=>{
   view=i;controls.forEach(f=>f(view));btn.forEach(c=>c.classList.toggle('active',b===c));
 });
 document.body.dataset.ready='1';
});
