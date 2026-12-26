const fs=require('fs'),path=require('path');
const es=require('../.venv/cad/node_modules/esbuild'),{chromium}=require('../.venv/cad/node_modules/playwright-core');
const js=es.buildSync({entryPoints:['tools/fit04_view.js'],bundle:true,write:false,minify:true,nodePaths:[path.resolve('.venv/cad/node_modules')]}).outputFiles[0].text;
const dir='cad/fit04/';
const assets=['A','B','C'].map(i=>fs.readFileSync(dir+i+'/assembly.glb').toString('base64'));
const data=[
 ['A','薄荷方糖','70 × 73.1','圆角瓷白上壳　·　薄荷绿底仓','最省桌面空间，腰线藏住接缝。'],
 ['B','深空机舱','78 × 76','深蓝切角　·　琥珀腰带','两侧凸肩方便抓握，适合经常拿起互动。'],
 ['C','林间音箱','Ø 94','松针绿顶盖　·　暖木色竖纹','圆柱造型，后置开口更深，需试插线头。']
];
const html=`<!doctype html><html lang="zh-CN"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>HoloCube · 三款装配设计</title>
<style>*{box-sizing:border-box}body{margin:0;background:#f7f6f2;color:#183739;font-family:"Microsoft YaHei UI","Microsoft YaHei",sans-serif;padding:32px 4vw 24px}header,footer,nav,section{display:flex;align-items:center;justify-content:space-between}header{gap:16px;flex-wrap:wrap}small{font:600 12px Arial;letter-spacing:2.3px;color:#587573}h1{font-size:26px;margin:7px 0 0;letter-spacing:1.1px}nav{gap:5px;flex-wrap:wrap}button{cursor:pointer;border:0;border-radius:50px;font:inherit;padding:10px 18px;color:#2a5053;background:#e7ede9;font-size:14px}button:hover{background:#ccdeda}.active{background:#1c5253;color:white}.grid{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:16px;margin:23px 0}article{padding:21px 0;background:#e2efe9;border-radius:18px;overflow:hidden}article:nth-child(2){background:#e2e7ee}article:nth-child(3){background:#f0e9dd}section{padding:0 20px}b{font:600 20px Arial;letter-spacing:1px}em{font:14px Arial;letter-spacing:.2px}main{position:relative;aspect-ratio:1/1;cursor:grab}canvas{position:absolute;inset:0;width:100%;height:100%}h2{margin:0 20px 8px;font-size:25px}p{margin:3px 20px;color:#465856;line-height:1.65;font-size:14px}footer{font-size:13px;gap:10px;flex-wrap:wrap;color:#546c6b}a{color:#176765} @media(max-width:930px){.grid{grid-template-columns:1fr;max-width:540px;margin:auto}article{margin-top:20px}footer{margin-top:16px}button{padding:8px 12px}}</style>
<header><div><small>HOLOCUBE　/　SERIES 04</small><h1>棱镜桌宠 · 外壳选型</h1></div><nav><button class="active">正面</button><button>背面</button><button>拆解</button><button>底仓</button><button>线束</button><button>卡口</button></nav></header>
<div class="grid">${data.map(([id,title,dims,material,copy])=>`<article><section><b>${id}</b><em>${dims} × 74 mm</em></section><main></main><h2>${title}</h2><p>${material}</p><p>${copy}</p></article>`).join('')}</div>
<footer>红色标出四个预留位，实物只占相邻两处　／　半透明绿色为理线空间　／　含棱镜高 100.8 mm <span>拖动旋转 · 滚轮缩放 · 双击复位</span></footer>
<script>window.assets=${JSON.stringify(assets)};</script><script>${js.replaceAll('</script>','<\\/script>')}</script></html>`;
fs.writeFileSync(dir+'compare.html',html);
if(process.argv.includes('--render'))(async()=>{
 const app=await chromium.launch({executablePath:'C:/Program Files/Google/Chrome/Application/chrome.exe',headless:true,args:['--enable-unsafe-swiftshader','--use-angle=swiftshader']});
 try{
 const page=await app.newPage({viewport:{width:1420,height:768},deviceScaleFactor:1});
 page.on('pageerror',e=>console.error(e));page.on('console',msg=>{if(msg.type()==='error')console.error(msg.text())});
 await page.goto(require('url').pathToFileURL(path.resolve(dir+'compare.html')).href);await page.waitForSelector('body[data-ready="1"]',{timeout:18000});
 for(const [i,n] of ['exterior','rear','exploded','base','inside','tabs'].entries()){
   await page.locator('button').nth(i).click();
   await page.mouse.move(10,10);await page.screenshot({path:dir+n+'.png',fullPage:true});console.log(n);
 }
 await page.setViewportSize({width:1360,height:660});
 await page.goto(require('url').pathToFileURL(path.resolve(dir+'joint.svg')).href);
 await page.screenshot({path:dir+'joint.png'});
 }finally{await app.close()}
})();
