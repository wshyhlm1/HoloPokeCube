"""Validate the assembled meshes in millimetres and export unscaled print parts."""
from pathlib import Path
import numpy as np
import trimesh as tr
import json,itertools
work=Path('.venv/cad/work')
out=Path('cad/prototype_B')
out.mkdir(exist_ok=True)
names=['Breadboard','ESP32-C3','Type-C','Microphone','IMU','IMU leads','TFT board','LCD glass','LCD header','Jumpers','Prism','C3 pins','Mic pins','Screen','IMU pad']
colors=['ebe9db','233244','a8bac6','36304c','1c77b0','d19648','146299','132633','dc8d38','e0a44c','8edbef','ebc55d','ebc55d','276b7a','6d8087']
shell={'top_shell':'f5f2e8','bottom_cover':'e7e5dc','clips':'415468','duct':'17ac9c'}
mesh={}
def read(stem):
    m=tr.load_mesh(work/(stem+'.stl'))
    if not m.is_volume:
        raise RuntimeError((stem,m.is_watertight,m.is_winding_consistent,m.volume))
    return m
for k in shell:
    mesh[k]=read(k)
for j,name in enumerate(names):
    mesh[name]=read('device'+str(j))
print('Watertight assembly meshes:',len(mesh))
checks=0
bad=[]
for a,b in itertools.combinations(mesh,2):
    ma,mb=mesh[a],mesh[b]
    checks+=1
    if (np.minimum(ma.bounds[1],mb.bounds[1])-np.maximum(ma.bounds[0],mb.bounds[0])<1e-5).any():continue
    cross=tr.boolean.intersection([ma,mb],engine='manifold')
    if cross.volume>1e-4:
        print('Collision',a,b,cross.volume,cross.bounds)
        bad.append([a,b,cross.volume])
if bad:raise RuntimeError(bad)
print(checks,'pairs clear within bounding models')
summary={'pairs':checks,'units':'mm','stl':{}}
for k in ['top_shell','bottom_cover','lcd_clip','duct','fit_frame']:
    m=read(k)
    assert len(m.split(only_watertight=False))==1,k
    m.apply_translation([-m.centroid[0],-m.centroid[1],-m.bounds[0,2]])
    m.export(out/(k+'.stl'))
    rt=tr.load_mesh(out/(k+'.stl'))
    assert rt.is_volume and np.allclose(rt.extents,m.extents,atol=.001)
    summary['stl'][k]={'size':rt.extents.round(3).tolist(),'cm3':round(float(rt.volume)/1000,3),'qty':2 if k=='lcd_clip' else 1}
    print(k,summary['stl'][k])
(out/'checks.json').write_text(json.dumps(summary,indent=2),encoding='utf8')
for cut in [False,True]:
    scene=tr.Scene()
    for n,raw in mesh.items():
        name=n.replace(' ','_')
        m=raw.copy()
        color=(shell[n] if n in shell else colors[names.index(n)])
        opacity='49' if n=='Prism' or (cut and n in ['top_shell','bottom_cover']) else 'ff'
        m.apply_transform(np.array([[-.001,0,0,0],[0,0,.001,-.027],[0,.001,0,0],[0,0,0,1]]))
        m.unmerge_vertices()
        m.vertex_normals=np.repeat(m.face_normals,3,axis=0)
        mat=tr.visual.material.PBRMaterial(baseColorFactor=list(bytes.fromhex(color+opacity)),
            metallicFactor=.05,roughnessFactor=.58,alphaMode='BLEND' if opacity!='ff' else 'OPAQUE',doubleSided=True)
        m.visual=tr.visual.TextureVisuals(material=mat)
        scene.add_geometry(m,geom_name=name,node_name=name)
    dest=Path('cad/assembly_preview.glb') if not cut else out/'inside.glb'
    scene.export(dest,include_normals=True)
    rt=tr.load_scene(dest)
    assert len(rt.geometry)==len(mesh)
    print(dest,rt.extents.round(6))
