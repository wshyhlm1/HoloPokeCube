from pathlib import Path
import json, trimesh as tr, math
r={}
for name in ['ball05','round06']:
 d=Path('cad')/name
 for p in d.rglob('*.stl'):
  m=tr.load_mesh(p)
  assert m.is_volume and m.body_count==1,p
 v={}
 for p,n in [('standard/top_shell',1),('bottom_cover',1),('duct',1),('lcd_clip',2)]:
  m=tr.load_mesh(d/(p+'.stl'))
  v[p]=round(float(n*m.volume/1000),4)
 v['total_cm3']=round(sum(v.values()),4)
 r[name]=v
r['solid_volume_change_percent']=round((r['round06']['total_cm3']/r['ball05']['total_cm3']-1)*100,2)
r['flat_diameter_mm']=round(2*(math.sqrt(60**2-37**2)-8.55),2)
print(r)
Path('cad/round06/compare_cost.json').write_text(json.dumps(r,indent=2))
