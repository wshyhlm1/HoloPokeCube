const fs=require('node:fs'),path=require('node:path');
const {buildSync}=require('../.venv/cad/node_modules/esbuild');
const {chromium}=require('../.venv/cad/node_modules/playwright-core');
const bundle=buildSync({entryPoints:['tools/cad_viewer.js'],nodePaths:[path.resolve('.venv/cad/node_modules')],minify:true,bundle:true,write:false}).outputFiles[0].text;
const asset=fs.readFileSync('cad/assembly_preview.glb').toString('base64');
const html=`<!doctype html><html lang="zh-CN"><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>HoloCube · 面包板版 B</title>
<style>
*{box-sizing:border-box}body{margin:0;color:#173a3e;background:#e2ebe7;font-family:"Microsoft Yahei UI",sans-serif;display:grid;grid-template-columns:1fr 316px;height:100dvh}
main{position:relative;min-height:0;min-width:0;background:radial-gradient(ellipse at 56% 38%,#f8f9f0 0,#dbe8e6 67%,#c6d8d9)}
canvas{display:block;position:absolute;inset:0}aside{padding:35px 26px;background:#fbfaf6;display:flex;flex-direction:column;gap:22px;overflow:auto}
small{font-weight:bold;font-size:11px;letter-spacing:.15em;color:#177b73}h1{margin:8px 0 0;font-size:26px;letter-spacing:-.04em}
p{font-size:14px;line-height:1.75;margin:6px 0;color:#436364}#modes{display:flex;flex-wrap:wrap;gap:6px}
button{border:none;padding:10px 8px;border-radius:8px;background:#e4eeea;font:inherit;font-size:14px;color:inherit;cursor:pointer}
button:hover{background:#cce1db}button.active{background:#146b62;color:white}h2{margin:0;font-size:18px}
table{border-collapse:collapse;font-size:13px;width:100%;color:#55706f}td{border-top:1px solid #d5e1d9;padding:12px 0}td+td{text-align:right;font-weight:bold;color:#123e43}
footer{margin-top:auto;color:#5e716f;font-size:12px;line-height:1.7}b{color:#b8682c}
@media(max-width:750px){body{grid-template-columns:1fr;grid-template-rows:55dvh auto}aside{padding:15px 20px;gap:13px;overflow:visible}#modes{order:-1}button{padding:8px 10px}}
</style><main></main><aside>
<header><small>HOLOCUBE　/　B · 02</small><h1>棱镜桌宠</h1><p>面包板保留版 · 装配预览</p></header>
<nav id="modes"></nav>
<section><h2 id="title">载入模型</h2><p id="summary"></p></section>
<table><tr><td>立方体</td><td>30 × 30 × 30 mm</td></tr><tr><td>底座</td><td>70 × 70 × 56 mm</td></tr><tr><td>装配总高</td><td>82.8 mm</td></tr><tr><td>通光口</td><td>28.4 mm</td></tr></table>
<footer><b>试配版</b>　接口与线束待实测<br>拖动旋转 · 滚轮缩放 · 双击复位<br>前钮凸出 0.6 mm，光学斜面为示意。</footer></aside>
<script>window.asset='${asset}'</script><script>${bundle.replaceAll('</script>','<\\/script>')}</script></html>`;
const file='cad/preview.html';
fs.writeFileSync(file,html);
if(process.argv.includes('--render'))(async()=>{
 const app=await chromium.launch({executablePath:'C:/Program Files/Google/Chrome/Application/chrome.exe',headless:true,args:['--enable-unsafe-swiftshader','--use-angle=swiftshader']});
 try{
  const page=await app.newPage({viewport:{width:1066,height:740},deviceScaleFactor:1});
  page.on('pageerror',e=>console.error(e));page.on('console',msg=>{if(msg.type()==='error')console.error(msg.text())});
  await page.goto(require('url').pathToFileURL(path.resolve(file)).href);await page.waitForSelector('body[data-loaded="1"]',{timeout:15000});
  for(let i=0;i<5;i++){
    await page.locator('button').nth(i).click();
    await page.waitForSelector('button.active');
    await page.locator('main').screenshot({path:'.venv/cad/view'+i+'.png'});
    if(i===1||i===3)await page.screenshot({path:i===1?'cad/rear.png':'cad/tray.png'});
    if(i===0)await page.screenshot({path:'cad/assembly.png'});
    console.log(i,await page.locator('h2').textContent());
  }
 }finally{await app.close()}
})();
