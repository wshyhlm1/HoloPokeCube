"""Series C. Run from project root after building styles 1 / 2 / 3."""
import sys, json, itertools, math
import numpy as np, trimesh as tr, manifold3d as md
from pathlib import Path
M=md.Manifold
root=Path('cad/collection')
base=Path('.venv/cad/style1')
def read(d,name):
    mesh=tr.load_mesh(d/(name+'.stl'))
    if not mesh.is_volume: raise ValueError((name,mesh.is_watertight,mesh.is_winding_consistent))
    return M(md.Mesh(np.array(mesh.vertices,np.float32),np.array(mesh.faces,np.uint32)))
def tm(m):
    a=m.to_mesh()
    return tr.Trimesh(a.vert_properties[:,:3],a.tri_verts,process=True)
def save(m,name):
    a=tm(m)
    a.apply_translation([0,0,-a.bounds[0,2]])
    a.export(name)
    b=tr.load_mesh(name)
    assert b.is_volume and len(m.decompose())==1,(name,b.is_volume,len(m.decompose()))
    return [round(float(v),2) for v in b.extents]
def overlap(a,b):return (a^b).volume()
def screw(s,k):
    p=(s*29.6,k*29.6,0)
    return (M.cylinder(30,1,quality=32).translate((0,0,2.3))+M.cylinder(1.65,1.95,quality=32).translate((0,0,.65))).translate(p)
def nut(s,k,offset=0):
    n=M.cylinder(1.6,4/math.sqrt(3),quality=6)-M.cylinder(2,1.02,quality=32).translate((0,0,-.2))
    return n.translate((offset,0,0)).rotate((0,0,math.degrees(math.atan2(-k,-s)))).translate((s*29.6,k*29.6,29.3))
def make(style):
    folder=Path('.venv/cad/style'+str(style))
    out=root/('ABC'[style-1]);out.mkdir(exist_ok=True)
    bottom=read(folder,'bottom_cover')
    top=read(folder,'top_shell')
    parts={'Lower':bottom,'Upper':top,'Clips':read(base,'clips'),'Duct':read(base,'duct')}
    for i in range(15):parts['D'+str(i)]=read(base,'device'+str(i))
    corners=list(itertools.product((-1,1),repeat=2))
    parts['Screws']=sum([screw(*p) for p in corners],M())
    parts['Nuts']=sum([nut(*p) for p in corners],M())
    failures=[]
    for a,b in itertools.combinations(parts,2):
        vol=overlap(parts[a],parts[b])
        if vol>1e-4:failures.append([a,b,round(vol,5)])
    print('style',style,'conflicts',failures,flush=True)
    wrong=[overlap(bottom,top.rotate((0,0,a))) for a in (90,180,270)]
    approach=[overlap(bottom,top.translate((0,0,d))) for d in (.05,.5,1,1.5,2,2.5,5)]
    nutInsertion=max(overlap(top,nut(s,k,i/2)) for s,k in corners for i in range(21))
    print('misaligned',wrong,'insertion',nutInsertion,'approach',max(approach),flush=True)
    assert not failures and min(wrong)>1 and nutInsertion<1e-4 and max(approach)<1e-4
    summary={'style':style,'pairs':210,'misaligned_overlap_mm3':wrong,'nut_insertion_overlap_mm3':nutInsertion,'approach_overlap_mm3':approach}
    for m,name in [(top,'top_shell'),(bottom,'bottom_cover')]:
        summary[name]=save(m,out/(name+'.stl'))
    if style==1:
        for item in ['lcd_clip','duct','fit_frame']:save(read(base,item),root/(item+'.stl'))
        # Cut a fastener corner and the long mating tongue out of the real shells.
        coupons=root/'trial';coupons.mkdir(exist_ok=True)
        for label,lo,sz in [('corner',(21.5,21.5,-1),(16,16,39)),('lip',(28,-11,21),(9,22,12))]:
            box=M.cube(sz).translate(lo)
            for half,m in [('top',top),('bottom',bottom)]:
                save(m^box,coupons/(label+'_'+half+'.stl'))
    (out/'checks.json').write_text(json.dumps(summary,indent=2))
    print(summary,flush=True)
    scene=tr.Scene()
    for name,m in parts.items():
        mesh=tm(m)
        mesh.apply_transform(np.array([[-.001,0,0,0],[0,0,.001,-.027],[0,.001,0,0],[0,0,0,1]]))
        mesh.unmerge_vertices()
        mesh.vertex_normals=np.repeat(mesh.face_normals,3,axis=0)
        c={'Upper':['ece6da','324c66','1d5054'][style-1],'Lower':['7bbcb2','dd7c24','b97138'][style-1],
        'D10':'6eccee','Nuts':'c4a44d','Screws':'849198','Duct':'26988b','D1':'192233','D6':'1c4968','D7':'10262d','D8':'c7883c','D9':'c7883c','D13':'193238'}.get(name,'667d94')
        rgba=[max(1,round((x/255)**2.2*255)) for x in bytes.fromhex(c)]+[70 if name=='D10' else 255]
        mesh.visual=tr.visual.TextureVisuals(material=tr.visual.material.PBRMaterial(baseColorFactor=rgba,roughnessFactor=.5,metallicFactor=.05,alphaMode='BLEND' if name=='D10' else 'OPAQUE'))
        scene.add_geometry(mesh,geom_name=name,node_name=name)
    scene.export(out/'assembly.glb',include_normals=True)
for style in sys.argv[1:] or ['1','2','3']:make(int(style))
