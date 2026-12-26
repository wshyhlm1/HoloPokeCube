const fs=require('fs'),path=require('path');
const es=require('../.venv/cad/node_modules/esbuild'),{chromium}=require('../.venv/cad/node_modules/playwright-core');
const js=es.buildSync({entryPoints:['tools/a05r3_view.js'],bundle:true,write:false,minify:true,nodePaths:[path.resolve('.venv/cad/node_modules')]}).outputFiles[0].text;
const dir='cad/A05-R3/';
const selected=process.argv.includes('--wide')?'wide':'standard';
const assets=[selected,selected].map(i=>fs.readFileSync(dir+i+'/assembly.glb').toString('base64'));
const html=`<!doctype html><html lang="zh-CN"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>HoloCube · 精灵球桌宠</title>
<style>*{box-sizing:border-box}body{margin:0;background:#f7f6f2;color:#183739;font-family:"Microsoft YaHei UI","Microsoft YaHei",sans-serif;padding:32px 4vw 24px}header,footer,nav,section{display:flex;align-items:center;justify-content:space-between}header{gap:16px;flex-wrap:wrap}small{font:600 12px Arial;letter-spacing:2.3px;color:#587573}h1{font-size:26px;margin:7px 0 0;letter-spacing:1.1px}nav{gap:5px;flex-wrap:wrap}button{cursor:pointer;border:0;border-radius:50px;font:inherit;padding:10px 18px;color:#2a5053;background:#e7ede9;font-size:14px}button:hover{background:#ccdeda}.active{background:#1c5253;color:white}.grid{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:16px;margin:23px 0}article{padding:21px 0;background:#e2efe9;border-radius:18px;overflow:hidden}article:nth-child(2){background:#e2e7ee}article:nth-child(3){background:#f0e9dd}section{padding:0 20px}b{font:600 20px Arial;letter-spacing:1px}em{font:14px Arial;letter-spacing:.2px}main{position:relative;aspect-ratio:1/1;cursor:grab}canvas{position:absolute;inset:0;width:100%;height:100%}h2{margin:0 20px 8px;font-size:25px}p{margin:3px 20px;color:#465856;line-height:1.65;font-size:14px}footer{font-size:13px;gap:10px;flex-wrap:wrap;color:#546c6b}a{color:#176765} @media(max-width:930px){.grid{grid-template-columns:1fr;max-width:540px;margin:auto}article{margin-top:20px}footer{margin-top:16px}button{padding:8px 12px}}</style>
<style>body{max-width:1320px;margin:auto;color:#1c2537;background:#faf9f7;padding:24px 4vw 16px}small{color:#b72d33}button.active{background:#202637}button{background:#e8e8e6;color:#23283a}.grid{grid-template-columns:1fr 1fr;margin:20px 0 16px}article,article:nth-child(2){background:linear-gradient(#e6e8eb,#f0f0ee);padding:20px 0}article:nth-child(2){background:linear-gradient(#ede6df,#f2ede7)}main{aspect-ratio:1.27}h2{font-size:18px;margin:0}p{font-size:14px;margin-top:12px}em{font:12px Arial;letter-spacing:1.4px;color:#6d717c}@media(max-width:850px){.grid{grid-template-columns:1fr}section{gap:8px}}</style>
<header><div><small>HOLOCUBE　/　A05-R3</small><h1>方形精灵球 · ${selected==="standard"?"29 mm 标准窗":"30.2 mm 宽窗"}</h1></div><nav><button class="active">外观</button><button>拆解</button><button>底仓</button><button>走线</button></nav></header>
<div class="grid">${[0,1].map(i=>`<article><section><h2></h2><em>0${i+1} / 02</em></section><main></main><p></p></article>`).join('')}</div>
<footer>底座　71.2 × 74.96 × 77.3 mm（含挂点）　　含棱镜高 100.8 mm　　配色为上色示意<span>拖动旋转 · 滚轮缩放 · 双击复位</span></footer>
<script>window.assets=${JSON.stringify(assets)};</script><script>${js.replaceAll('</script>','<\\/script>')}</script></html>`;
fs.writeFileSync(dir+'preview.html',html);
if(process.argv.includes('--render'))(async()=>{
 const app=await chromium.launch({executablePath:'C:/Program Files/Google/Chrome/Application/chrome.exe',headless:true,args:['--enable-unsafe-swiftshader','--use-angle=swiftshader']});
 try{
 const page=await app.newPage({viewport:{width:1420,height:768},deviceScaleFactor:1.5});
 page.on('pageerror',e=>console.error(e));page.on('console',msg=>{if(msg.type()==='error')console.error(msg.text())});
 await page.goto(require('url').pathToFileURL(path.resolve(dir+'preview.html')).href);await page.waitForSelector('body[data-ready="1"]',{timeout:18000});
 for(const [i,n] of ['exterior','exploded','base','inside'].entries()){
   await page.locator('button').nth(i).click();
   await page.mouse.move(10,10);await page.screenshot({path:dir+n+'.png',fullPage:true});console.log(n);
   if(i===0)for(let k=0;k<2;k++){
      const box=await page.locator('main').nth(k).boundingBox();
      await page.screenshot({path:dir+'angle'+k+'.png',clip:{x:box.x+115,y:box.y+13,width:box.width-230,height:box.height-26}});
   }
 }
 }finally{await app.close()}
})();
