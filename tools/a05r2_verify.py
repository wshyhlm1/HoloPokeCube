"""A05-R2. Run after exporting standard and wide."""
import sys, json, itertools, math
import numpy as np, trimesh as tr, manifold3d as md
from pathlib import Path
M=md.Manifold
root=Path('cad/A05-R2')
base=Path('.venv/cad/a05r2_standard')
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
    folder=base if style==1 else Path('.venv/cad/a05r2_wide')
    out=root/('standard' if style==1 else 'wide');out.mkdir(exist_ok=True)
    bottom=read(base,'bottom_cover')
    top=read(folder,'top_shell')
    parts={'Lower':bottom,'Upper':top,'Clips':read(base,'clips'),'Duct':read(base,'duct')}
    for i in range(19):parts['D'+str(i)]=read(base,'device'+str(i))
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
    # Test an uninterrupted vertical drop into the lower tray with the C3,
    # jumper housings and microphone mounted. Sweep each convex piece separately.
    drop={}
    for i in [0,1,2,3,9,11,12,15,16]:
        body=parts['D'+str(i)]
        drop[i]=max(overlap(bottom,M.batch_hull([p,p.translate((0,0,30))])) for p in body.decompose())
    duct=parts['Duct']
    ductsweep=max(overlap(bottom,duct.translate((0,0,h))) for h in range(0,28))
    # Continuous conservative sweep of the horizontal duct and its lower foot separately.
    path=(M.cube((6.2,26.5,34.8)).translate((-3.1,6.3,18))+
          M.cube((5.8,12,43.65)).translate((-2.9,19,4.5)))
    swept=max(overlap(parts[k],path) for k in ('Lower','D0','D1','D3','D4','D5','D9','D15','D16'))
    # IMU with plug, and the screen entering the cap from below with no clips fitted.
    imu=max(overlap(bottom,M.batch_hull([parts[k],parts[k].translate((0,0,30))])) for k in ['D4','D5'])
    lcd=max(overlap(top,M.batch_hull([parts[k],parts[k].translate((0,0,-49))])) for k in ['D6','D7','D8'])
    upper=['Upper','Clips','D6','D7','D8','D13','D18','Nuts']
    lower=['Lower','Duct','D0','D1','D2','D3','D4','D5','D9','D11','D12','D14','D15','D16','D17']
    closure=max(overlap(parts[u].translate((0,0,h)),parts[l]) for u in upper for l in lower for h in (.2,1,2,3,7,15,25))
    print('Duct, IMU, LCD, closure',swept,imu,lcd,closure)
    assert max(ductsweep,swept,imu,lcd,closure)<1e-4
    # The pickup channel must connect both openings after assembly.
    acoustic=(M.cylinder(2.89,1.1,quality=32).translate((0,9.3,17.51))+
              M.cylinder(30,1.2,quality=32).rotate((-90,0,0)).translate((0,9.3,20.4)))
    sound=max(overlap(parts[k],acoustic) for k in ['Lower','Duct','Upper'])
    assert sound<1e-4,sound
    # Overmould space, centred at three possible heights. This tests the case only.
    plug={h:overlap(bottom,M.cube((13.5,22,7)).translate((-6.75,-55.9,4.5+h-3.5))) for h in (13.6,14.2,15.2)}
    screen=parts['D7'].bounding_box()[5]-parts['D0'].bounding_box()[2]
    gap=(parts['Duct'] ^ M.cube((8,5,30)).translate((-4,7,0))).bounding_box()[2]-parts['D3'].bounding_box()[5]
    # Combine aperture, cable and board tolerances. Offset measured as seen from rear.
    usb=parts['D2']
    bx=lambda m:(m.bounding_box()[0]+m.bounding_box()[3])/2
    assert abs(bx(usb))<.001 and abs(bx(parts['D0'])-1.27)<.001
    def plugbox(x,h):
        return M.cube((13.5,22,7)).translate((x-6.75,-55.9,4.5+h-3.5))
    plug_max=max(overlap(bottom,plugbox(x,h)) for x in (-1.4,0,1.4) for h in plug)
    assert plug_max<1e-4,plug_max
    inlet=M.cube((8,9,.8)).translate((-4,-39,13.65))
    for m in [bottom,parts['D0'],parts['D1'],usb,parts['D16'],plugbox(0,13.6)]:
        assert overlap(m,inlet)<1e-4
    for x in [-10,10]:
        assert overlap(top,M.cube((9,9,1.6)).translate((x-4.5,-39,61.2)))<1e-4
    def light(side):return M.cube((side,side,6)).translate((-side/2,-side/2,69.41))
    clear=overlap(top,light(27.72))
    assert clear<1e-4
    area=overlap(top,light(30))/1.0
    print("optical",clear,area)
    assert abs(area-(59 if style==1 else 8))<.01
    # Mount adjustment, the clamp is tightened only after moving the PCB.
    travel=max(overlap(top,parts['D'+str(i)].translate((0,y,0))) for y in (-.7,0,.7) for i in (6,7,8))
    assert travel<1e-4,travel
    print('drop',drop,'plug',plug,'headroom',screen-60,'mic',gap,flush=True)
    assert max(drop.values())<1e-4 and max(plug.values())<1e-4 and screen>=63 and .39<gap<.61
    summary={'sweep_overlap_mm3':{'duct':swept,'imu':imu,'screen':lcd,'closure':closure,'sound_channel':sound},'window':out.name,'pcb_travel_check_mm':[-.7,.7],'lit27_72_blocked_mm2':round(clear,3),'lit30_blocked_mm2':round(area,3),'board_x_from_rear_mm':1.27,'usb_x_from_rear_mm':round(bx(usb),3),'usb_tolerance_overlap_mm3':plug_max,'inlet_test_mm':[8,.8],'vent_test_each_mm':[9,1.6],'pairs':math.comb(len(parts),2),'conflicts':failures,'drop_in_overlap_mm3':drop,'plug_overlap_mm3':plug,'screen_above_board_mm':round(screen,3),'headroom_vs_60_mm':round(screen-60,3),'pickup_gap_mm':round(gap,3),'misaligned_overlap_mm3':wrong,'nut_insertion_overlap_mm3':nutInsertion,'approach_overlap_mm3':approach}
    summary['top_shell']=save(top,out/'top_shell.stl')
    summary['frame']=save(read(folder,'fit_frame'),out/'fit_frame.stl')
    summary['bottom_cover']=save(bottom,root/'bottom_cover.stl')
    # Keep complete mounting geometry in a much smaller prototype of the lid.
    mount=top ^ M.cube((51,51,16)).translate((-25.5,-25.5,60))
    summary['lcd_gauge']=save(mount,out/'screen_trial.stl')
    if style==1:
        for item in ['lcd_clip','duct']:save(read(base,item),root/(item+'.stl'))
        # Cut a fastener corner and the long mating tongue out of the real shells.
        coupons=root/'trial';coupons.mkdir(exist_ok=True)
        for label,lo,sz in [('corner',(21.5,21.5,-1),(16,16,39)),('lip',(28,-11,21),(9,22,12))]:
            box=M.cube(sz).translate(lo)
            for half,m in [('top',top),('bottom',bottom)]:
                save(m^box,coupons/(label+'_'+half+'.stl'))
    # Keep the original rear wall depth for each design, including C's longer tunnel.
    mask=M.cube((44,66.65,12)).translate((-21,-51,-1))+M.cube((33,21,29)).translate((-16.5,-51,-1))
    gauge=(bottom^mask)-M.cube((26,36,9)).translate((-13,-27,-1))
    trials=root/'trial'
    trials.mkdir(exist_ok=True)
    summary['board_gauge']=save(gauge,trials/'board_USB.stl')
    (out/'checks.json').write_text(json.dumps(summary,indent=2))
    print(summary,flush=True)
    scene=tr.Scene()
    for name,m in parts.items():
        mesh=tm(m)
        mesh.apply_transform(np.array([[-.001,0,0,0],[0,0,.001,-.027],[0,.001,0,0],[0,0,0,1]]))
        mesh.unmerge_vertices()
        mesh.vertex_normals=np.repeat(mesh.face_normals,3,axis=0)
        c={'Upper':'eb393d','Lower':'f7f2df',
        'D0':'fbf4de','D15':'ff6937','D16':'ff6937','D17':'5ccfa3','D10':'6eccee','Nuts':'c4a44d','Screws':'849198','Duct':'26988b','D1':'192233','D6':'1c4968','D7':'10262d','D8':'c7883c','D9':'c7883c','D13':'193238'}.get(name,'667d94')
        rgba=[max(1,round((x/255)**2.2*255)) for x in bytes.fromhex(c)]+[70 if name in ('D10','D17') else 255]
        mesh.visual=tr.visual.TextureVisuals(material=tr.visual.material.PBRMaterial(baseColorFactor=rgba,roughnessFactor=.5,metallicFactor=.05,alphaMode='BLEND' if name in ('D10','D17') else 'OPAQUE'))
        scene.add_geometry(mesh,geom_name=name,node_name=name)
    scene.export(out/'assembly.glb',include_normals=True)
for style in sys.argv[1:] or ['1']:make(int(style))
