import {createOpenSCAD} from '../.venv/node_modules/openscad-wasm/openscad.js';
import fs from 'node:fs';
const wide=process.argv[2]==='wide';
const src=fs.readFileSync('cad/round06/series.scad','utf8').split('// EXPORT_SWITCH')[0].replace('WIDE=false;', 'WIDE='+wide+';');
const path='.venv/cad/round06_'+(wide?'wide':'standard')+'/';
fs.mkdirSync(path,{recursive:true});
const parts={top_shell:'top_shell();',bottom_cover:'bottom_cover();',lcd_clip:'lcd_clip();',duct:'duct();',fit_frame:'fit_frame();',clips:'clips();'};
for(let i=0;i<19;i++)parts['device'+i]='device('+i+');';
for(const [name,command] of Object.entries(parts)){
 if(!['top_shell','bottom_cover'].includes(name) && wide && name!=="fit_frame")continue;
 if(wide&&name==='bottom_cover')continue;
 if(process.argv.length>3 && !process.argv.slice(3).includes(name))continue;
 const diagnostics=[];
 const oc=await createOpenSCAD({printErr:m=>diagnostics.push(m)});
 try{
   const stl=await oc.renderToStl(src+'\n'+command);
   if(!stl.includes('facet normal')||diagnostics.some(x=>x.includes('ERROR')))throw Error('invalid STL');
   fs.writeFileSync(path+name+'.stl',stl);
   console.log(name,stl.length,diagnostics.filter(x=>x.includes('WARNING')).join(' '));
 }catch(err){console.log(name,diagnostics.join('\n'));process.exitCode=1;}
}
