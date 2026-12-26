from pathlib import Path
import shutil
src=Path('cad/A05-R1')
dst=Path('cad/A05-R2')
dst.mkdir(exist_ok=True)
s=(src/'series.scad').read_text(encoding='utf8').replace('A05-R1','A05-R2')
s=s.replace('            posts(SPLIT,9);', '''            // Four tie points for two diagonal elastic retainers.
            for(x=[-21,21],y=[-21,21])translate([x,y,0]){
                translate([0,0,H-.15])cylinder(d=3.4,h=2.7);
                translate([0,0,H+2.4])cylinder(d=5.4,h=.9);
            }
            posts(SPLIT,9);''')
(dst/'series.scad').write_text(s,encoding='utf8')
for n in ['bottom_cover.stl','duct.stl','lcd_clip.stl']:
 shutil.copy2(src/n,dst/n)
for n in ['a05r1_export.mjs','a05r1_verify.py']:
 p=Path('tools')/n
 q=Path('tools')/n.replace('a05r1','a05r2')
 q.write_text(p.read_text(encoding='utf8').replace('A05-R1','A05-R2').replace('a05r1','a05r2'),encoding='utf8')
