import {createOpenSCAD} from '../.venv/node_modules/openscad-wasm/openscad.js';
import fs from 'node:fs';
const style=Number(process.argv[2]);
const src=fs.readFileSync('cad/collection/series.scad','utf8').split('// EXPORT_SWITCH')[0].replace('STYLE=1;', 'STYLE='+style+';');
const path='.venv/cad/style'+style+'/';
fs.mkdirSync(path,{recursive:true});
const parts={top_shell:'top_shell();',bottom_cover:'bottom_cover();',lcd_clip:'lcd_clip();',duct:'duct();',fit_frame:'fit_frame();',clips:'clips();'};
for(let i=0;i<15;i++)parts['device'+i]='device('+i+');';
for(const [name,command] of Object.entries(parts)){
 if(!['top_shell','bottom_cover'].includes(name) && style!==1)continue;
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
