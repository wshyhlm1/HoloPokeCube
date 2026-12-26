"""Pack the square A05-R3 merchant and trial orders. Run from the project root."""
from pathlib import Path
import hashlib, zipfile, json, io, subprocess, tempfile
import manifold3d as md
import numpy as np
import trimesh as tr

root = Path("cad/A05-R3")
jobs = [
    ("01_Top_29mm_x1.stl", "standard/top_shell.stl", 1, [71.2, 73.06, 50.3]),
    ("02_Bottom_x1.stl", "bottom_cover.stl", 1, [71.2, 74.96, 29.5]),
    ("03_LCD_Clip_x2.stl", "lcd_clip.stl", 2, [8.2, 24.0, 1.9]),
    ("04_Duct_x1.stl", "duct.stl", 1, [6.2, 26.5, 18.3]),
]
trials = [
    ("T1_Board_USB_x1.stl", "trial/board_USB.stl", 1, [44.0, 53.15, 27.0]),
    ("T2_Screen_29mm_x1.stl", "standard/screen_trial.stl", 1, [51.0, 51.0, 11.95]),
    ("T3_LCD_Clip_x2.stl", "lcd_clip.stl", 2, [8.2, 24.0, 1.9]),
    ("T4_Corner_Top_x1.stl", "trial/corner_top.stl", 1, [14.1, 14.1, 11.0]),
    ("T5_Corner_Bottom_x1.stl", "trial/corner_bottom.stl", 1, [14.1, 14.1, 27.0]),
    ("T6_Duct_x1.stl", "duct.stl", 1, [6.2, 26.5, 18.3]),
    ("T7_Lip_Top_x1.stl", "trial/lip_top.stl", 1, [6.2, 22, 6]),
    ("T8_Lip_Bottom_x1.stl", "trial/lip_bottom.stl", 1, [6.2, 22, 8.5]),

]

checks = json.loads((root / "standard/checks.json").read_text(encoding="utf-8"))
assert not checks["conflicts"] and max(checks["sweep_overlap_mm3"].values()) < 0.0001
assert checks["window"] == "standard" and checks["pairs"] == 300

labels = {
    "Trial": ["面包板托位与后口", "屏幕座与四角挂点", "屏幕压条", "上壳角件 · 螺母侧槽",
              "下壳角件 · 沉孔", "麦克风导音件", "上壳定位槽样件", "下壳定位舌样件"],
    "Merchant": ["上壳 · 标准窗及四角挂点", "下壳 · 加厚底脚及定位舌", "屏幕压条", "麦克风导音件"],
}


def order(tag, items):
    trial = tag == "Trial"
    title = "局部试配" if trial else "整壳首件"
    count = sum(x[2] for x in items)
    rows = []
    for (filename, _, n, size), label in zip(items, labels[tag], strict=True):
        dims = " × ".join(f"{v:.2f}" for v in size)
        rows.append(f'<tr><td>{filename}</td><td>{label}</td><td class="q{n}">{n}</td><td>{dims}</td></tr>')
    doc = (root / "sla_template.html").read_text(encoding="utf-8")
    start, rest = doc.split("<!-- TRIAL -->")
    pilot, rest = rest.split("<!-- MERCHANT -->")
    whole, end = rest.split("<!-- COMMON -->")
    doc = start + (pilot if trial else whole) + end
    return (doc.replace("@TITLE@", title).replace("@TAG@", tag.upper())
            .replace("@COUNT@", str(count)).replace("@FILES@", str(len(items)))
            .replace("@ROWS@", "\n".join(rows)))


def solid(m):
    return md.Manifold(md.Mesh(np.array(m.vertices, np.float32), np.array(m.faces, np.uint32)))


def inspect_geometry(parts):
    # The exported meshes are shifted to z=0 individually.
    probes = {}
    for name, mesh in parts.items():
        prefix = name.split("_")[0]
        if prefix not in ("01", "T2", "T4"):
            continue
        model = solid(mesh)
        if prefix in ("01", "T4"):
            for x in (-29.6, 29.6) if prefix == "01" else (29.6,):
                for y in (-29.6, 29.6) if prefix == "01" else (29.6,):
                    hit = model.ray_cast((x,y,-1), (x,y,12))[0]
                    assert abs(hit.position[2] - 7.5) < .001
            probes[prefix + "_corner_blind_mm"] = 7.5
        if prefix in ("01", "T2"):
            z = 38.35 if prefix == "01" else 0
            for x in (-19.8,19.8):
                for y in (-9,9):
                    hit = model.ray_cast((x,y,z-1), (x,y,z+10))[0]
                    assert abs(hit.position[2] - z - 4.95) < .001
            probes[prefix + "_screen_blind_mm"] = 4.95
    if "T4_corner_blind_mm" in probes:
        for low, high, dz in (("T5","T4",27), ("T8","T7",6)):
            a, b = [solid(next(m for name,m in parts.items() if name.startswith(i))) for i in (low,high)]
            vol = (a ^ b.translate((0,0,dz))).volume()
            assert abs(vol) < .0001
            probes[high + "_" + low + "_overlap_mm3"] = round(vol,6)
    return probes


def pack(work, tag, items, brief):
    name = f"A05-R3_{tag}.zip"
    path = work / name
    report, parts = {}, {}
    pdf = f"00_A05-R3_SLA_{tag}.pdf"
    with zipfile.ZipFile(path, "w", zipfile.ZIP_DEFLATED) as z:
        z.write(work / (brief + ".pdf"), pdf)
        for target, src, _, _ in items:
            z.write(root / src, target)
    with zipfile.ZipFile(path) as z:
        assert z.testzip() is None and z.namelist() == [pdf] + [x[0] for x in items]
        assert z.read(pdf) == (work / (brief + ".pdf")).read_bytes()
        for target, src, num, size in items:
            data = z.read(target)
            assert data == (root / src).read_bytes() and target.endswith(f"_x{num}.stl")
            m = tr.load_mesh(io.BytesIO(data), file_type="stl")
            assert m.is_volume and m.is_watertight and m.is_winding_consistent and m.body_count == 1
            assert np.allclose(m.extents, size, atol=0.005, rtol=0), (target, m.extents, size)
            parts[target] = m
            report[target] = dict(count=num, mm=size, cm3_each=round(float(m.volume/1000),6),
                                  sha256=hashlib.sha256(data).hexdigest())
    total = sum(parts[n].volume * info["count"] for n, info in report.items()) / 1000
    summary = dict(stl_files=len(parts), pieces=sum(x[2] for x in items), cm3=round(float(total),6),
                   pdf=pdf, sha256=hashlib.sha256(path.read_bytes()).hexdigest(), probes=inspect_geometry(parts))
    print(name, summary)
    return report, summary


with tempfile.TemporaryDirectory(dir=root, prefix="build_") as folder:
    work = Path(folder)
    batches = [("Merchant", jobs, "order"), ("Trial", trials, "trial_order")]
    for tag, items, brief in batches:
        doc = order(tag, items)
        assert all(doc.count(n) == 1 for n, *_ in items)
        (work / (brief + ".html")).write_text(doc, encoding="utf-8")
    subprocess.run(["node", "tools/a05r3_pdf.cjs", str(work)], check=True)
    data = {"summary": {}}
    for tag, items, brief in batches:
        data[tag], data["summary"][tag] = pack(work, tag, items, brief)
    (work / "package_check.json").write_text(json.dumps(data, indent=2), encoding="utf-8")
    for file in work.iterdir():
        file.replace(root / file.name)
