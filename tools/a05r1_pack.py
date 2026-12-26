"""Repack the square A05-R1 order. Run from the project root."""
from pathlib import Path
import hashlib, zipfile, json, io
import numpy as np
import trimesh as tr
root=Path("cad/A05-R1")
jobs=[
 ('01_Top_29mm_x1.stl','standard/top_shell.stl',1,[71.2,73.06,47.0]),
 ('02_Bottom_x1.stl','bottom_cover.stl',1,[71.2,74.96,29.5]),
 ('03_LCD_Clip_x2.stl','lcd_clip.stl',2,[8.2,24,1.9]),
 ('04_Duct_x1.stl','duct.stl',1,[6.2,26.5,18.3])]
trials=[
 ('T1_Board_USB_x1.stl','trial/board_USB.stl',1,[44,53.15,27]),
 ('T2_Screen_29mm_x1.stl','standard/screen_trial.stl',1,[51,51,8.65]),
 ('T3_LCD_Clip_x2.stl','lcd_clip.stl',2,[8.2,24,1.9])]
checks=json.loads((root/'standard/checks.json').read_text())
assert not checks['conflicts'] and max(checks['sweep_overlap_mm3'].values())<0.0001
assert checks['window']=='standard' and checks['pairs']==300
brief=(root/'order.html').read_text(encoding='utf-8')
assert all(brief.count(name)==1 for name,_,_,_ in jobs)
pilot="""A05-R1 方形标准窗｜可选局部试配件
仅作局部核样，单独报价。本包共 3 款 4 件，单位 mm，100% 原尺寸，不喷漆。
T1 面包板与后置 Type-C 定位样件 × 1，保留导轨，清理后口与卡槽。
T2 屏幕及棱镜安装样件 × 1，光窗 29 × 29，清理压条螺丝孔与方槽。
T3 屏幕压条 × 2，清孔。
与整套同材料、同工艺。不要与整套重复加工，分件交付。
"""
def pack(tag,items):
    path=root/f'A05-R1_{tag}.zip'
    report={}
    with zipfile.ZipFile(path,'w',zipfile.ZIP_DEFLATED) as z:
        if tag=='Merchant':
            z.write(root/'order.pdf','00_A05-R1_Order.pdf')
        else:z.writestr('00_Trial.txt',pilot.encode('utf-8-sig'))
        for target,src,num,size in items:z.write(root/src,target)
    with zipfile.ZipFile(path) as z:
        assert z.testzip() is None and len(z.namelist())==len(items)+1
        for target,src,num,size in items:
            data=z.read(target)
            assert data==(root/src).read_bytes()
            m=tr.load_mesh(io.BytesIO(data),file_type='stl')
            assert m.is_volume and m.is_watertight and m.is_winding_consistent and m.body_count==1
            assert np.allclose(m.extents,size,atol=.005),m.extents
            report[target]=dict(count=num,mm=size,cm3_each=round(float(m.volume/1000),5),sha256=hashlib.sha256(data).hexdigest())
    print(path, sum(i['count'] for i in report.values()), 'parts, cm3', sum(i['count']*i['cm3_each'] for i in report.values()))
    return report
data={tag:pack(tag,items) for tag,items in [('Merchant',jobs),('Trial',trials)]}
(root/'package_check.json').write_text(json.dumps(data,indent=2),encoding='utf8')
