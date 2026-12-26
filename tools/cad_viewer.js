import * as T from "three";
import {GLTFLoader} from 'three/examples/jsm/loaders/GLTFLoader.js';
import {OrbitControls} from 'three/examples/jsm/controls/OrbitControls.js';
import {RoomEnvironment} from 'three/examples/jsm/environments/RoomEnvironment.js';
const root=document.querySelector('main'),renderer=new T.WebGLRenderer({antialias:true,alpha:true,preserveDrawingBuffer:true});
const scene=new T.Scene(),camera=new T.OrthographicCamera(-90,90,85,-85,.1,1500);
root.appendChild(renderer.domElement);
renderer.setPixelRatio(Math.min(2,devicePixelRatio));
renderer.shadowMap.enabled=true;
renderer.shadowMap.type=T.PCFSoftShadowMap;
renderer.toneMapping=T.ACESFilmicToneMapping;renderer.toneMappingExposure=1.12;
const controls=new OrbitControls(camera,renderer.domElement);
controls.enablePan=false;controls.minZoom=.42;controls.maxZoom=4;
const sun=new T.DirectionalLight(0xfff7de,1.86);
sun.position.set(-68,145,110);sun.castShadow=true;
Object.assign(sun.shadow.camera,{left:-145,right:145,top:175,bottom:-130,near:.5,far:550});
sun.shadow.mapSize.set(2048,2048);sun.shadow.normalBias=.08;sun.shadow.bias=-.00017;
scene.add(sun,new T.HemisphereLight(0xc2e7ff,0x8688ac,.92));
const env=new T.PMREMGenerator(renderer);scene.environment=env.fromScene(new RoomEnvironment(),.03).texture;scene.environmentIntensity=.37;
const floor=new T.Mesh(new T.PlaneGeometry(900,900),new T.ShadowMaterial({opacity:.19,color:0x182b31}));
floor.rotation.x=-Math.PI/2;floor.position.y=-27.04;floor.receiveShadow=true;scene.add(floor);
const byId=id=>document.getElementById(id);
const parts={},names=['正面','背面','拆解','底仓','透视'];
const config=[
 [[112,82,180],11,124,'居中光窗','30.6 mm 方槽，深 3.2 mm。立方体由壳体承托。'],
 [[-104,72,-211],8,126,'后置 Type-C','插口净宽 15.6 mm，净高 8.6 mm。插线后须复核高度。'],
 [[110,92,184],55,220,'拆分装配','由下向上为底仓、屏幕压条、屏幕、上壳与立方体。'],
 [[0,250,37],-12,102,'保留白色面包板','白色板继续分电。前方绿色导音件把气流引向板载麦克风。'],
 [[-102,98,180],10,128,'内部布置','外壳透明显示。橙色为接头空间，柔性线束未画出。']
];
let current=0, span=130;
function draw(){
  const w=root.clientWidth,h=root.clientHeight,r=w/h;
  if(!w||!h)return;
  let hy=.5*span*Math.max(1,1/r);
  Object.assign(camera,{left:-hy*r,right:hy*r,top:hy,bottom:-hy});
  camera.updateProjectionMatrix();renderer.setSize(w,h);renderer.render(scene,camera);
}
function mode(n){
  current=n;const [dir,y,height,head,body]=config[n];span=height;
  for(const [name,m] of Object.entries(parts)){
    const shell=name==='top_shell'||name==='bottom_cover';
    const upper=['TFT_board','Screen','LCD_glass','LCD_header','clips','Prism','top_shell'].includes(name);
    m.visible=!(upper&&n===3);
    m.position.y=n===2?(name==='Prism'?85:name==='top_shell'?64:name==='clips'?12:upper?23:0):0;
    if(shell){
      m.material.transparent=n===4;m.material.opacity=n===4?.18:1;
      m.material.depthWrite=n!==4;m.material.needsUpdate=true;m.castShadow=n!==4;
    }
  }
  controls.target.set(0,y,0);
  camera.position.set(...dir).add(controls.target);camera.zoom=1;controls.update();
  byId('title').innerText=head;byId('summary').innerText=body;
  document.querySelectorAll('button').forEach((b,j)=>b.classList.toggle('active',j===n));
  draw();
}
new GLTFLoader().parse(Uint8Array.from(atob(window.asset),c=>c.charCodeAt(0)).buffer,'',g=>{
  g.scene.traverse(m=>{if(m.isMesh)parts[m.name]=m});
  for(const [name,m] of Object.entries(parts)){
    m.geometry.scale(1000,1000,1000);
    m.castShadow=m.receiveShadow=true;m.material.side=T.FrontSide;
    const palette={Microphone:0x563f7f,Jumpers:0xca802a,IMU:0x1672a5,IMU_leads:0xbd862f,
       'ESP32-C3':0x152736,LCD_header:0xd4863b,LCD_glass:0x092d38,Screen:0x063f4f,
       TFT_board:0x195c85,duct:0x00978c,clips:0x35475c,Breadboard:0xf8f6ee};
    if(palette[name])m.material.color.set(palette[name]);
    if(name==='Type-C'){
      const mask=new T.Mesh(new T.BoxGeometry(7.8,2.1,.08),new T.MeshStandardMaterial({color:0x1d2330}));
      mask.position.set(0,-8.5,-33.99);
      const blade=new T.Mesh(new T.BoxGeometry(6,.44,.09),new T.MeshStandardMaterial({color:0xaea698}));
      blade.position.set(0,-8.5,-34.06);m.add(mask,blade);
    }
    if(name==='Prism'){
      m.castShadow=false;
      m.material=new T.MeshPhysicalMaterial({color:0x79cad6,transparent:true,opacity:.25,roughness:.11,metalness:.18,side:T.DoubleSide,depthWrite:false,clearcoat:1});
      const edges=new T.LineSegments(new T.EdgesGeometry(m.geometry,30),new T.LineBasicMaterial({color:0x468c9b,transparent:true,opacity:.58}));
      m.add(edges);
      // Optical split plane is schematic.
      const diag=new T.Mesh(new T.PlaneGeometry(29.8,42.2),new T.MeshBasicMaterial({color:0x59cbd9,side:T.DoubleSide,transparent:true,opacity:.25,depthWrite:false}));
      diag.position.y=40.8;diag.rotation.x=.785398; m.add(diag);
    }
    if(name==='top_shell'||name==='bottom_cover'){
      m.material.color.set(name==='top_shell'?0xefe9dc:0xc9c6ba);m.material.roughness=.59;
    }
    if(name==='Breadboard'){
      const hole=new T.InstancedMesh(new T.BoxGeometry(1.16,.08,1.16),new T.MeshStandardMaterial({color:0x43515c}),170);
      let i=0;for(let s of [-1,1])for(let j=0;j<5;j++)for(let k=-8;k<=8;k++)
        hole.setMatrixAt(i++,new T.Matrix4().makeTranslation(s*(3.81+j*2.54),-13.99,-8.9+2.54*k));
      m.add(hole);
    }
    scene.add(m);
  }
  names.forEach((label,i)=>{const btn=document.createElement('button');btn.textContent=label;btn.onclick=()=>mode(i);byId('modes').appendChild(btn)});
  controls.addEventListener('change',draw);
  new ResizeObserver(draw).observe(root);
  root.ondblclick=()=>mode(current);
  mode(0);document.body.dataset.loaded='1';
},e=>{byId('title').innerText=e.message});
