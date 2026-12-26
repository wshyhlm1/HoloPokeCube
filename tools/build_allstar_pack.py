#!/usr/bin/env python3
"""
全息宝可梦 · 10只全明星 + 百变怪全员10形态 + 10套3D微缩动漫情景背景 高清打包器

功能：
1. 读取 11 张 Nano Banana 高清 3D 盲盒四宫格原图（10只主角 + 7只百变怪豆豆眼变身）
2. 基于 3D 胖丁/卡比兽高清原图无缝精绘「豆豆眼胖丁」「豆豆眼卡比兽」与「3D高光豆豆眼精灵球」，
   让百变怪 100% 覆盖其他全部 9 只小精灵 + 豆豆眼精灵球 = 11 形态大满贯！
3. 生成 10 套 3D 微缩景观生态盒风经典动漫情景背景（120x120 微距景深虚化，实机双线性放大至 240x240 带视差！）
4. 全部以 4:4:4 高质量 JPEG 写入 D:/eps32/firmware/include/hd_sprites.h (PROGMEM)
5. 输出全明星 10 景实机总览图、百变怪全员变身总览图与 20fps 流畅多动作动态预览 GIF
"""

import io
import math
import os
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFilter

ART_DIR = Path(os.environ.get("ART_DIR", "assets/art"))
PROJ_DIR = Path(__file__).resolve().parent.parent
OUT_HEADER = PROJ_DIR / "firmware" / "include" / "hd_sprites.h"
CACHE_DIR = PROJ_DIR / ".venv" / "allstar_frames"

SPRITE_SIZE = 176   # 高清 3D 盲盒角色边长（占 240x240 黄金视觉比例，留出奔跑/跳跃/转身余量）
BG_SIZE     = 120   # 微缩情景背景（实机以 2.12x 双线性抗锯齿渲染，自带微距散景虚化与 3D 视差！）
JPEG_Q_CHAR = 86
JPEG_Q_BG   = 86


def find_latest(prefix: str) -> Path:
    hits = sorted(ART_DIR.glob(f"{prefix}*.jpg"), key=lambda p: p.stat().st_mtime, reverse=True)
    if not hits:
        raise FileNotFoundError(f"Missing Nano Banana source matching {prefix}*.jpg")
    return hits[0]


def clean_and_center(tile: Image.Image, target_size: int = SPRITE_SIZE, pad_ratio: float = 0.05) -> Image.Image:
    """四角连通外轮廓智能压纯黑底（100% 保护月亮伊布黑毛/杰尼龟黑墨镜不透底！）+ 自动居中超采样"""
    arr = np.asarray(tile.convert("RGB"), dtype=np.float32)
    lum = np.max(arr, axis=2)
    h, w = lum.shape

    # 从四周边框做快速 BFS 泛洪，只把真正连到外部的纯黑背景标记为透明，角色内部暗色像素保底 >= 18 不透底！
    dark = lum < 24.0
    bg_mask = np.zeros((h, w), dtype=bool)
    q = []
    for x in range(w):
        if dark[0, x]: bg_mask[0, x] = True; q.append((0, x))
        if dark[h - 1, x]: bg_mask[h - 1, x] = True; q.append((h - 1, x))
    for y in range(1, h - 1):
        if dark[y, 0]: bg_mask[y, 0] = True; q.append((y, 0))
        if dark[y, w - 1]: bg_mask[y, w - 1] = True; q.append((y, w - 1))
    head = 0
    while head < len(q):
        cy, cx = q[head]; head += 1
        for ny, nx in ((cy - 1, cx), (cy + 1, cx), (cy, cx - 1), (cy, cx + 1)):
            if 0 <= ny < h and 0 <= nx < w and not bg_mask[ny, nx] and dark[ny, nx]:
                bg_mask[ny, nx] = True
                q.append((ny, nx))

    arr[bg_mask] = 0.0
    # 角色内部暗部（如月亮伊布黑毛、杰尼龟黑墨镜、大眼珠）提亮下限到 18，避免 RGB565 透明键色误抠！
    inner_dark = (~bg_mask) & (lum < 18.0)
    arr[inner_dark] = np.maximum(arr[inner_dark], 18.0)

    margin = max(2, int(min(h, w) * 0.02))
    fg = ~bg_mask
    ys, xs = np.where(fg[margin : h - margin, margin : w - margin])
    if len(xs) > 100:
        x0 = max(0, int(xs.min()) + margin - 6)
        x1 = min(w, int(xs.max()) + margin + 6)
        y0 = max(0, int(ys.min()) + margin - 6)
        y1 = min(h, int(ys.max()) + margin + 6)
    else:
        x0, y0, x1, y1 = 0, 0, w, h

    crop = Image.fromarray(np.clip(arr[y0:y1, x0:x1], 0, 255).astype(np.uint8), mode="RGB")
    cw, ch = crop.size
    inner = int(target_size * (1.0 - 2 * pad_ratio))
    scale = min(inner / max(1, cw), inner / max(1, ch))
    nw, nh = max(1, int(round(cw * scale))), max(1, int(round(ch * scale)))
    resized = crop.resize((nw, nh), Image.Resampling.LANCZOS)

    # 缩放后再清一次极暗外边并保护内部
    r_arr = np.asarray(resized, dtype=np.uint8).copy()
    r_arr[np.max(r_arr, axis=2) < 12] = 0
    canvas = Image.new("RGB", (target_size, target_size), (0, 0, 0))
    canvas.paste(Image.fromarray(r_arr, mode="RGB"), ((target_size - nw) // 2, (target_size - nh) // 2))
    return canvas


def split_2x2(img_path: Path) -> list[Image.Image]:
    im = Image.open(img_path).convert("RGB")
    w, h = im.size
    hw, hh = w // 2, h // 2
    boxes = [(0, 0, hw, hh), (hw, 0, w, hh), (0, hh, hw, h), (hw, hh, w, h)]
    return [clean_and_center(im.crop(b)) for b in boxes]


def make_ditto_face_variant(base_tile: Image.Image, eye_boxes: list[tuple[int, int, int, int]],
                            mouth_box: tuple[int, int, int, int], skin_sample_pt: tuple[int, int],
                            eye_centers: list[tuple[int, int]], smile_y: int, smile_half_w: int) -> Image.Image:
    """在 3D 盲盒原图上用平滑肤色过渡遮盖原五官，并精细绘制 3D 立体百变怪豆豆眼与微笑线"""
    im = base_tile.copy().convert("RGB")
    arr = np.asarray(im, dtype=np.float32)
    sx, sy = skin_sample_pt
    patch = arr[max(0, sy - 6) : sy + 7, max(0, sx - 6) : sx + 7]
    skin_rgb = np.median(patch.reshape(-1, 3), axis=0)

    # 生成柔和蒙版覆盖原有大眼与嘴部，使肤色顺滑过渡不生硬
    mask = Image.new("L", im.size, 0)
    md = ImageDraw.Draw(mask)
    for bx in eye_boxes:
        md.ellipse(bx, fill=255)
    md.ellipse(mouth_box, fill=255)
    mask = mask.filter(ImageFilter.GaussianBlur(radius=3.5))
    m_arr = (np.asarray(mask, dtype=np.float32) / 255.0)[..., None]

    # 结合轻微局部亮度梯度保持 3D 球体明暗立体感
    blurred = np.asarray(im.filter(ImageFilter.GaussianBlur(radius=14)), dtype=np.float32)
    fill_col = skin_rgb * 0.65 + blurred * 0.35
    blended = arr * (1.0 - m_arr) + fill_col * m_arr
    out = Image.fromarray(np.clip(blended, 0, 255).astype(np.uint8), mode="RGB")

    # 4x 超采样绘制立体圆润百变怪小豆豆眼 + 呆萌弧形细嘴
    s = 4
    hi = out.resize((im.width * s, im.height * s), Image.Resampling.LANCZOS)
    d = ImageDraw.Draw(hi)
    for ex, ey in eye_centers:
        r = 3.6 * s
        d.ellipse((ex * s - r, ey * s - r, ex * s + r, ey * s + r), fill=(26, 20, 24))
        d.ellipse((ex * s - r * 0.45, ey * s - r * 0.5, ex * s + r * 0.05, ey * s), fill=(110, 100, 108))

    cx = sum(p[0] for p in eye_centers) / 2.0
    pts = []
    for k in range(-10, 11):
        u = k / 10.0
        px = (cx + u * smile_half_w) * s
        py = (smile_y + (1.0 - u * u) * 3.0) * s
        pts.append((px, py))
    d.line(pts, fill=(48, 32, 36), width=int(2.2 * s), joint="curve")
    return hi.resize(im.size, Image.Resampling.LANCZOS)


def make_ditto_pokeball(size: int = SPRITE_SIZE) -> Image.Image:
    """高光 3D 盲盒质感「百变怪豆豆眼红白精灵球」（纯黑无缝全息底）"""
    s = 2
    W = size * s
    y, x = np.mgrid[0:W, 0:W].astype(np.float32)
    cx, cy = W / 2.0, W / 2.0
    R = W * 0.40
    nx = (x - cx) / R
    ny = (y - cy) / R
    r2 = nx * nx + ny * ny
    inside = r2 <= 1.0
    nz = np.sqrt(np.clip(1.0 - r2, 0.0, 1.0))

    # 柔和主光 + 边缘轮廓光 (Rim Light) 还原 3D 盲盒渲染质感
    lx, ly, lz = -0.35, -0.55, 0.76
    diff = np.clip(nx * lx + ny * ly + nz * lz, 0.0, 1.0)
    spec = np.clip(nx * (-0.28) + ny * (-0.42) + nz * 0.86, 0.0, 1.0) ** 28
    rim  = (1.0 - nz) ** 2.6 * 0.42

    # 上半鲜红、下半奶白、中缝哑光黑
    base = np.zeros((W, W, 3), dtype=np.float32)
    top_mask = ny < -0.08
    bot_mask = ny > 0.08
    mid_mask = (~top_mask) & (~bot_mask)
    base[top_mask] = [235, 58, 66]
    base[bot_mask] = [245, 242, 236]
    base[mid_mask] = [28, 30, 38]

    # 中央按钮环
    br = np.sqrt(nx * nx + ny * ny)
    base[(br < 0.27) & (br >= 0.17)] = [28, 30, 38]
    base[br < 0.17] = [250, 250, 252]

    lit = base * (0.28 + 0.76 * diff[..., None]) + np.array([255, 248, 240]) * (spec[..., None] * 0.65)
    lit += np.array([255, 200, 220]) * rim[..., None]
    lit[~inside] = 0.0

    im = Image.fromarray(np.clip(lit, 0, 255).astype(np.uint8), mode="RGB")
    d = ImageDraw.Draw(im)
    # 灵魂豆豆眼长在红盖上半部！
    for ex in (cx - R * 0.30, cx + R * 0.30):
        ey = cy - R * 0.42
        er = R * 0.075
        d.ellipse((ex - er, ey - er, ex + er, ey + er), fill=(22, 18, 22))
        d.ellipse((ex - er * 0.4, ey - er * 0.4, ex, ey), fill=(120, 110, 115))
    pts = [(cx + u * R * 0.28, cy - R * 0.25 + (1 - u * u) * R * 0.07) for u in np.linspace(-1, 1, 15)]
    d.line(pts, fill=(32, 20, 22), width=max(3, int(R * 0.05)), joint="curve")

    return im.resize((size, size), Image.Resampling.LANCZOS)


# ============================================================================
# 10 套「3D 微缩景观生态盒风」动漫经典情景背景生成器（240x240 渲染 -> 120x120 微距景深）
# ============================================================================
def grad_bg(w: int, h: int, top_rgb, mid_rgb, bot_rgb, mid_y=0.62) -> np.ndarray:
    y = np.linspace(0.0, 1.0, h, dtype=np.float32)[:, None]
    c0 = np.array(top_rgb, dtype=np.float32)
    c1 = np.array(mid_rgb, dtype=np.float32)
    c2 = np.array(bot_rgb, dtype=np.float32)
    t1 = np.clip(y / mid_y, 0.0, 1.0)[..., None]
    t2 = np.clip((y - mid_y) / (1.0 - mid_y), 0.0, 1.0)[..., None]
    col = np.where(y[..., None] < mid_y, c0 * (1 - t1) + c1 * t1, c1 * (1 - t2) + c2 * t2)
    return np.repeat(col, w, axis=1)


def add_glow(arr: np.ndarray, cx: float, cy: float, radius: float, rgb, strength: float = 0.85):
    h, w, _ = arr.shape
    yy, xx = np.mgrid[0:h, 0:w].astype(np.float32)
    d2 = ((xx - cx) ** 2 + (yy - cy) ** 2) / (radius * radius)
    g = np.exp(-d2 * 2.2) * strength
    arr += g[..., None] * np.array(rgb, dtype=np.float32)


def add_bokeh(im: Image.Image, pts: list[tuple[int, int, int, tuple[int, int, int, int]]]) -> Image.Image:
    ov = Image.new("RGBA", im.size, (0, 0, 0, 0))
    d = ImageDraw.Draw(ov)
    for x, y, r, rgba in pts:
        d.ellipse((x - r, y - r, x + r, y + r), fill=rgba)
    ov = ov.filter(ImageFilter.GaussianBlur(radius=2.2))
    return Image.alpha_composite(im.convert("RGBA"), ov).convert("RGB")


def render_diorama_backgrounds() -> list[Image.Image]:
    """生成 10 套柔焦微缩立体景深宝可梦经典动漫情景背景"""
    W = 240
    bgs: list[Image.Image] = []

    # 0: ⚡ 皮卡丘 - 真新镇星夜风车山坡与精灵中心暖灯
    a = grad_bg(W, W, (10, 16, 48), (28, 44, 96), (12, 34, 48), 0.65)
    add_glow(a, 192, 46, 48, (255, 232, 145), 0.72)
    add_glow(a, 54, 152, 42, (255, 190, 110), 0.35)
    im = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8))
    d = ImageDraw.Draw(im)
    d.ellipse((174, 28, 210, 64), fill=(255, 245, 195))
    # 起伏柔焦青翠山坡 + 远方风车剪影 + 暖灯精灵小屋
    d.ellipse((-40, 142, 165, 265), fill=(18, 56, 62))
    d.ellipse((70, 150, 280, 275), fill=(24, 78, 72))
    d.ellipse((-20, 178, 260, 280), fill=(16, 48, 46))
    # 远山小风车
    d.polygon([(52, 146), (59, 106), (65, 146)], fill=(20, 32, 62))
    for ang in (0.3, 1.87, 3.44, 5.01):
        d.line((62, 108, 62 + int(math.cos(ang) * 26), 108 + int(math.sin(ang) * 26)), fill=(160, 185, 225), width=3)
    # 远方精灵中心红顶暖窗
    d.rounded_rectangle((164, 140, 194, 162), radius=5, fill=(32, 42, 74))
    d.pieslice((162, 128, 196, 152), 180, 360, fill=(175, 58, 72))
    d.rectangle((172, 147, 186, 156), fill=(255, 220, 130))
    im = im.filter(ImageFilter.GaussianBlur(radius=1.4))
    im = add_bokeh(im, [(28, 42, 3, (255, 245, 190, 190)), (88, 30, 2, (200, 225, 255, 180)),
                        (142, 64, 3, (255, 235, 150, 160)), (32, 196, 5, (255, 225, 95, 130)),
                        (212, 192, 6, (120, 245, 190, 110))])
    bgs.append(im)

    # 1: 🩷 呆呆兽 - 城都粉霞荷花钓鱼木桥
    a = grad_bg(W, W, (38, 18, 68), (156, 72, 118), (28, 42, 86), 0.56)
    add_glow(a, 62, 74, 60, (255, 195, 170), 0.72)
    add_glow(a, 62, 175, 58, (255, 155, 165), 0.38)
    im = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8))
    d = ImageDraw.Draw(im)
    d.ellipse((38, 50, 86, 98), fill=(255, 228, 205))
    # 柔波水面与倒影
    for y in range(136, 240, 6):
        w0 = 24 + (y * 13) % 36
        d.rounded_rectangle((46 + (y % 17), y, 46 + (y % 17) + w0, y + 3), radius=1, fill=(215, 140, 175))
    # 木质钓鱼栈桥 + 立体荷叶荷花
    d.rounded_rectangle((148, 150, 250, 170), radius=4, fill=(92, 54, 48))
    d.ellipse((14, 176, 66, 196), fill=(36, 112, 98))
    d.ellipse((172, 196, 224, 214), fill=(32, 98, 92))
    d.ellipse((32, 170, 48, 184), fill=(255, 145, 185))
    im = im.filter(ImageFilter.GaussianBlur(radius=1.5))
    im = add_bokeh(im, [(180, 45, 4, (255, 210, 230, 150)), (215, 92, 6, (255, 175, 210, 110)),
                        (30, 214, 5, (140, 230, 255, 130))])
    bgs.append(im)

    # 2: 🟣 百变怪 - 梦幻紫粉霓虹果冻舞台
    a = grad_bg(W, W, (26, 10, 56), (82, 28, 120), (22, 12, 46), 0.72)
    add_glow(a, 120, 90, 95, (235, 120, 255), 0.42)
    add_glow(a, 45, 40, 55, (95, 225, 255), 0.35)
    add_glow(a, 195, 40, 55, (255, 110, 195), 0.35)
    im = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8))
    d = ImageDraw.Draw(im)
    # 舞台光束与反光圆形地台
    d.polygon([(40, 0), (85, 0), (165, 220), (80, 220)], fill=(90, 45, 140))
    d.ellipse((12, 172, 228, 228), fill=(52, 20, 92), outline=(230, 130, 255), width=3)
    d.ellipse((42, 184, 198, 216), fill=(72, 28, 122))
    im = im.filter(ImageFilter.GaussianBlur(radius=2.0))
    im = add_bokeh(im, [(36, 62, 10, (255, 130, 220, 110)), (204, 72, 12, (110, 235, 255, 110)),
                        (76, 38, 6, (255, 230, 140, 130)), (172, 148, 9, (220, 130, 255, 120)),
                        (44, 154, 7, (120, 240, 255, 120))])
    bgs.append(im)

    # 3: 🌊 拉普拉斯 - 橘子群岛北极光冰山海湾
    a = grad_bg(W, W, (5, 14, 42), (16, 56, 98), (8, 28, 68), 0.68)
    # 丝绸极光波带
    yy, xx = np.mgrid[0:W, 0:W].astype(np.float32)
    aur_y = 58.0 + 18.0 * np.sin(xx * 0.032) + 8.0 * np.cos(xx * 0.065)
    aur = np.exp(-((yy - aur_y) / 22.0) ** 2) * 0.65
    a += aur[..., None] * np.stack([35 + 90 * (xx / W), 230 - 70 * (xx / W), 195 + 55 * (xx / W)], axis=2)
    im = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8))
    d = ImageDraw.Draw(im)
    # 远景透光冰山
    d.polygon([(8, 168), (44, 104), (82, 168)], fill=(95, 175, 220))
    d.polygon([(44, 104), (82, 168), (52, 168)], fill=(175, 232, 255))
    d.polygon([(176, 168), (208, 118), (238, 168)], fill=(78, 155, 205))
    im = im.filter(ImageFilter.GaussianBlur(radius=1.5))
    im = add_bokeh(im, [(124, 34, 3, (230, 255, 255, 190)), (185, 58, 4, (130, 255, 220, 150)),
                        (38, 44, 3, (200, 240, 255, 160))])
    bgs.append(im)

    # 4: 🦆 可达鸭 - 萤火虫荷塘木桥与暖黄纸灯笼
    a = grad_bg(W, W, (10, 24, 52), (26, 72, 92), (12, 34, 58), 0.66)
    add_glow(a, 44, 86, 46, (255, 200, 105), 0.65)
    add_glow(a, 196, 86, 46, (255, 200, 105), 0.65)
    im = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8))
    d = ImageDraw.Draw(im)
    # 暖黄灯笼与拱形木桥栏杆
    d.rounded_rectangle((36, 74, 52, 98), radius=6, fill=(255, 215, 125))
    d.rounded_rectangle((188, 74, 204, 98), radius=6, fill=(255, 215, 125))
    d.rectangle((0, 166, 240, 188), fill=(86, 56, 38))
    for rx in range(18, 240, 38):
        d.rectangle((rx, 146, rx + 7, 174), fill=(68, 42, 28))
    d.rectangle((0, 148, 240, 154), fill=(104, 68, 44))
    im = im.filter(ImageFilter.GaussianBlur(radius=1.6))
    im = add_bokeh(im, [(78, 52, 4, (255, 245, 130, 175)), (156, 42, 5, (255, 235, 110, 160)),
                        (120, 74, 3, (175, 255, 170, 155)), (34, 208, 6, (255, 210, 110, 120)),
                        (206, 212, 6, (120, 235, 255, 120))])
    bgs.append(im)

    # 5: 👻 恶作剧耿鬼 - 紫苑镇幽灵古塔月夜石窗
    a = grad_bg(W, W, (8, 4, 22), (38, 16, 74), (10, 6, 24), 0.70)
    add_glow(a, 120, 76, 80, (175, 120, 255), 0.55)
    im = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8))
    d = ImageDraw.Draw(im)
    # 哥特式拱形石窗 + 幽月
    d.ellipse((78, 34, 162, 118), fill=(210, 195, 255))
    d.pieslice((36, 18, 204, 172), 180, 360, outline=(24, 14, 46), width=16)
    d.rectangle((0, 0, 44, 240), fill=(16, 10, 34))
    d.rectangle((196, 0, 240, 240), fill=(16, 10, 34))
    d.line((120, 22, 120, 185), fill=(24, 14, 46), width=6)
    d.line((42, 104, 198, 104), fill=(24, 14, 46), width=6)
    d.ellipse((14, 178, 226, 236), fill=(36, 14, 72))
    im = im.filter(ImageFilter.GaussianBlur(radius=1.8))
    im = add_bokeh(im, [(58, 152, 7, (90, 235, 255, 150)), (184, 148, 8, (215, 105, 255, 150)),
                        (66, 62, 5, (140, 245, 255, 125))])
    bgs.append(im)

    # 6: 🦊 伊布 - 星愿樱花森林遗迹与微光石台
    a = grad_bg(W, W, (26, 16, 56), (92, 46, 104), (24, 44, 52), 0.68)
    add_glow(a, 120, 176, 86, (255, 195, 230), 0.45)
    add_glow(a, 120, 48, 65, (255, 230, 180), 0.35)
    im = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8))
    d = ImageDraw.Draw(im)
    # 柔焦樱花树冠 + 发光圆石祭坛
    d.ellipse((-40, -25, 110, 85), fill=(165, 88, 132))
    d.ellipse((135, -30, 285, 88), fill=(175, 96, 142))
    d.ellipse((24, 172, 216, 226), fill=(76, 66, 98), outline=(255, 215, 235), width=3)
    d.ellipse((52, 184, 188, 214), fill=(102, 88, 128))
    im = im.filter(ImageFilter.GaussianBlur(radius=1.8))
    im = add_bokeh(im, [(42, 92, 5, (255, 185, 215, 170)), (192, 108, 6, (255, 200, 225, 160)),
                        (118, 42, 4, (255, 245, 195, 180)), (164, 162, 5, (165, 245, 255, 140))])
    bgs.append(im)

    # 7: 🐢 杰尼龟 - 夏日海滨星夜灯塔沙滩
    a = grad_bg(W, W, (8, 22, 58), (24, 78, 132), (168, 136, 96), 0.72)
    add_glow(a, 188, 72, 56, (255, 235, 140), 0.62)
    im = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8))
    d = ImageDraw.Draw(im)
    # 远景红白灯塔 + 旋转灯光 + 海浪白沫沙滩
    d.polygon([(176, 162), (183, 76), (196, 76), (204, 162)], fill=(242, 235, 220))
    d.rectangle((181, 98, 199, 114), fill=(220, 68, 76))
    d.rectangle((179, 130, 201, 146), fill=(220, 68, 76))
    d.ellipse((182, 66, 197, 80), fill=(255, 240, 150))
    d.rectangle((0, 156, 240, 186), fill=(24, 108, 168))
    d.rounded_rectangle((-10, 180, 250, 192), radius=6, fill=(215, 248, 255))
    im = im.filter(ImageFilter.GaussianBlur(radius=1.5))
    im = add_bokeh(im, [(42, 46, 3, (235, 248, 255, 190)), (96, 30, 3, (255, 245, 190, 180)),
                        (48, 168, 6, (125, 235, 255, 140))])
    bgs.append(im)

    # 8: 🎤 胖丁 - 梦幻聚光灯森林迷你音乐舞台
    a = grad_bg(W, W, (28, 14, 52), (108, 42, 92), (36, 22, 48), 0.72)
    add_glow(a, 120, 32, 90, (255, 185, 225), 0.52)
    add_glow(a, 120, 190, 75, (145, 225, 255), 0.35)
    im = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8))
    d = ImageDraw.Draw(im)
    # 交错梦幻聚光灯束 + 温暖木质圆舞台
    d.polygon([(20, 0), (65, 0), (175, 210), (95, 210)], fill=(125, 58, 115))
    d.polygon([(175, 0), (220, 0), (145, 210), (65, 210)], fill=(86, 68, 138))
    d.ellipse((16, 174, 224, 232), fill=(116, 72, 62), outline=(255, 200, 225), width=3)
    im = im.filter(ImageFilter.GaussianBlur(radius=2.0))
    im = add_bokeh(im, [(38, 86, 8, (255, 155, 205, 145)), (202, 82, 9, (125, 225, 255, 145)),
                        (120, 46, 7, (255, 240, 170, 150)), (62, 152, 6, (255, 190, 225, 130))])
    bgs.append(im)

    # 9: 😴 卡比兽 - 满月樱花木桥与微缩红苹果园
    a = grad_bg(W, W, (14, 24, 58), (44, 72, 108), (28, 72, 58), 0.65)
    add_glow(a, 120, 62, 74, (255, 238, 178), 0.72)
    im = Image.fromarray(np.clip(a, 0, 255).astype(np.uint8))
    d = ImageDraw.Draw(im)
    d.ellipse((86, 28, 154, 96), fill=(255, 246, 205))
    # 果树剪影 + 拱形木桥 + 草坪散落圆润红苹果
    d.ellipse((-30, 82, 76, 172), fill=(22, 62, 64))
    d.ellipse((164, 86, 270, 176), fill=(24, 68, 66))
    d.arc((-20, 148, 260, 240), 195, 345, fill=(115, 76, 52), width=18)
    d.ellipse((-20, 172, 260, 268), fill=(32, 86, 62))
    for ax, ay in ((32, 198), (52, 208), (194, 200), (212, 190)):
        d.ellipse((ax - 7, ay - 7, ax + 7, ay + 7), fill=(225, 58, 64))
    im = im.filter(ImageFilter.GaussianBlur(radius=1.6))
    im = add_bokeh(im, [(48, 42, 4, (255, 245, 200, 170)), (198, 48, 5, (255, 205, 225, 150)),
                        (26, 132, 5, (255, 175, 195, 135)), (214, 138, 5, (255, 220, 135, 135))])
    bgs.append(im)

    return [b.resize((BG_SIZE, BG_SIZE), Image.Resampling.LANCZOS) for b in bgs]


def encode_jpg(im: Image.Image, q: int) -> bytes:
    buf = io.BytesIO()
    im.save(buf, format="JPEG", quality=q, subsampling=0, optimize=True)
    return buf.getvalue()


def main():
    CACHE_DIR.mkdir(parents=True, exist_ok=True)

    # 1. 读取 10 只主角（共 40 帧）与 7 只已有豆豆眼百变怪变身
    pets = {
        "pikachu":    split_2x2(find_latest("pikachu_2x2_holo_")),
        "slowpoke":   split_2x2(find_latest("slowpoke_2x2_holo_sheet_")),
        "ditto_src":  split_2x2(find_latest("ditto_4grid_hologram_")),
        "ditto_ext1": split_2x2(find_latest("ditto_extra1_2x2_")),
        "lapras":     split_2x2(find_latest("lapras_2x2_holo_")),
        "psyduck":    split_2x2(find_latest("psyduck_2x2_hologram_sprite_")),
        "gengar":     split_2x2(find_latest("gengar_holo_2x2_sheet_")),
        "eevee":      split_2x2(find_latest("eevee_evolutions_2x2_grid_")),
        "squirtle":   split_2x2(find_latest("squirtle_2x2_holo_v2_")),
        "jigglypuff": split_2x2(find_latest("jigglypuff_2x2_holo_")),
        "snorlax":    split_2x2(find_latest("snorlax_2x2_holo_")),
    }

    # 2. 基于 3D 胖丁(日常态) & 3D 卡比兽(日常态) 精准合成最后 2 只豆豆眼变身 + 3D 豆豆眼精灵球！
    #    坐标已按 SPRITE_SIZE=176 精细校准
    ditto_jiggly = make_ditto_face_variant(
        pets["jigglypuff"][0],
        eye_boxes=[(38, 56, 90, 110), (92, 54, 144, 108)],
        mouth_box=(72, 96, 108, 124),
        skin_sample_pt=(90, 82),
        eye_centers=[(71, 86), (110, 85)],
        smile_y=101,
        smile_half_w=17,
    )
    ditto_snorlax = make_ditto_face_variant(
        pets["snorlax"][0],
        eye_boxes=[(58, 42, 86, 58), (94, 42, 122, 58)],
        mouth_box=(74, 56, 106, 72),
        skin_sample_pt=(90, 48),
        eye_centers=[(74, 50), (105, 50)],
        smile_y=60,
        smile_half_w=14,
    )
    ditto_ball = make_ditto_pokeball(SPRITE_SIZE)

    # 3. 整理 10 位主角数组（每只 4 态）
    # 顺序: 0皮卡丘, 1呆呆兽, 2百变怪(默认4态), 3拉普拉斯, 4可达鸭, 5耿鬼, 6伊布, 7杰尼龟, 8胖丁, 9卡比兽
    pet_order = ["pikachu", "slowpoke", "ditto", "lapras", "psyduck", "gengar", "eevee", "squirtle", "jigglypuff", "snorlax"]
    pet_frames: dict[str, list[Image.Image]] = {
        "pikachu":    pets["pikachu"],
        "slowpoke":   pets["slowpoke"],
        "ditto":      pets["ditto_src"],  # 占位，实际百变怪走下方 11 形态全员表！
        "lapras":     pets["lapras"],
        "psyduck":    pets["psyduck"],
        "gengar":     pets["gengar"],
        "eevee":      pets["eevee"],
        "squirtle":   pets["squirtle"],
        "jigglypuff": pets["jigglypuff"],
        "snorlax":    pets["snorlax"],
    }

    # 百变怪全员 11 形态表：
    # 0=果冻本体, 1=皮卡丘, 2=呆呆兽, 3=拉普拉斯, 4=可达鸭, 5=耿鬼, 6=伊布, 7=杰尼龟, 8=胖丁, 9=卡比兽, 10=豆豆眼精灵球!
    ditto_forms = [
        pets["ditto_src"][0],   # 0: 果冻本体
        pets["ditto_src"][1],   # 1: 豆豆眼皮卡丘
        pets["ditto_ext1"][0],  # 2: 豆豆眼呆呆兽
        pets["ditto_ext1"][1],  # 3: 豆豆眼拉普拉斯
        pets["ditto_src"][2],   # 4: 豆豆眼可达鸭
        pets["ditto_ext1"][2],  # 5: 豆豆眼耿鬼
        pets["ditto_src"][3],   # 6: 豆豆眼伊布
        pets["ditto_ext1"][3],  # 7: 豆豆眼杰尼龟
        ditto_jiggly,           # 8: 豆豆眼胖丁
        ditto_snorlax,          # 9: 豆豆眼卡比兽
        ditto_ball,             # 10: 豆豆眼红白精灵球
    ]

    # 4. 生成 10 套 3D 微缩景观动漫情景背景
    bg_list = render_diorama_backgrounds()

    # 5. 编码所有 JPEG 并写入 firmware/include/hd_sprites.h
    blobs: list[tuple[str, bytes]] = []
    # 主角表（跳过 ditto 避免重复存 4 张，ditto 直接索引 ditto_forms）
    pet_refs = {}
    for name in pet_order:
        if name == "ditto":
            continue
        pet_refs[name] = []
        for idx, tile in enumerate(pet_frames[name]):
            sym = f"jpg_{name}_{idx}"
            b = encode_jpg(tile, JPEG_Q_CHAR)
            blobs.append((sym, b))
            pet_refs[name].append(sym)

    ditto_syms = []
    for idx, tile in enumerate(ditto_forms):
        sym = f"jpg_ditto_f{idx}"
        b = encode_jpg(tile, JPEG_Q_CHAR)
        blobs.append((sym, b))
        ditto_syms.append(sym)

    bg_syms = []
    for idx, bg in enumerate(bg_list):
        sym = f"jpg_bg_{idx}"
        b = encode_jpg(bg, JPEG_Q_BG)
        blobs.append((sym, b))
        bg_syms.append(sym)

    total_kb = sum(len(b) for _, b in blobs) / 1024.0
    print(f"=== 共编码 {len(blobs)} 张高清 JPEG (36主角态 + 11百变怪全员态 + 10动漫情景背景)，总 Flash: {total_kb:.1f} KB ===")

    with open(OUT_HEADER, "w", encoding="utf-8") as f:
        f.write("#pragma once\n#include <stdint.h>\n#include <pgmspace.h>\n\n")
        f.write("// 自动生成：10只全明星3D宝可梦 + 百变怪全员11形态豆豆眼 + 10套3D微缩动漫情景背景\n")
        f.write(f"constexpr int HD_SPRITE_SIZE  = {SPRITE_SIZE};\n")
        f.write(f"constexpr int HD_BG_SIZE      = {BG_SIZE};\n")
        f.write("constexpr int HD_PET_COUNT    = 10;\n")
        f.write("constexpr int HD_DITTO_FORMS  = 11;\n\n")

        for sym, data in blobs:
            f.write(f"const uint8_t {sym}[{len(data)}] PROGMEM = {{\n")
            for i in range(0, len(data), 22):
                f.write("  " + ",".join(f"0x{x:02X}" for x in data[i : i + 22]) + ",\n")
            f.write("};\n\n")

        f.write("struct HdSpriteRef { const uint8_t* data; uint32_t len; };\n\n")
        f.write("// 10 主角各 4 态（索引 2=百变怪 的前 4 态指向果冻/皮卡/呆呆/拉普，完整 11 态见 HD_DITTO_SPRITES）\n")
        f.write("const HdSpriteRef HD_SPRITES[HD_PET_COUNT][4] = {\n")
        for name in pet_order:
            if name == "ditto":
                syms = ditto_syms[:4]
            else:
                syms = pet_refs[name]
            f.write("  { " + ", ".join(f"{{{s}, sizeof({s})}}" for s in syms) + " },\n")
        f.write("};\n\n")

        f.write("// 百变怪全员 11 形态：0果冻 1皮卡 2呆呆 3拉普 4可达 5耿鬼 6伊布 7杰尼 8胖丁 9卡比 10精灵球\n")
        f.write("const HdSpriteRef HD_DITTO_SPRITES[HD_DITTO_FORMS] = {\n")
        for s in ditto_syms:
            f.write(f"  {{{s}, sizeof({s})}},\n")
        f.write("};\n\n")

        f.write("// 10 套 3D 微缩景观生态盒风动漫情景背景 (120x120 微距虚化，实机双线性放大至 240x240)\n")
        f.write("const HdSpriteRef HD_BACKGROUNDS[HD_PET_COUNT] = {\n")
        for s in bg_syms:
            f.write(f"  {{{s}, sizeof({s})}},\n")
        f.write("};\n")

    print(f"[OK] 已写入: {OUT_HEADER}")

    # 6. 生成 2 张直观审查拼图 + 1 个 20fps 实机多动作合成演示 GIF！
    def composite_card(bg_im: Image.Image, sp_im: Image.Image, dx=0, dy=6, sx=1.0, sy=1.0, ang=0.0, flip=False) -> Image.Image:
        bg240 = bg_im.resize((256, 256), Image.Resampling.BILINEAR)
        # 视差裁剪 240x240
        bx = max(0, min(16, 8 - int(dx * 0.25)))
        by = max(0, min(16, 8 - int(dy * 0.2)))
        base = bg240.crop((bx, by, bx + 240, by + 240))

        sp = sp_im.transpose(Image.Transpose.FLIP_LEFT_RIGHT) if flip else sp_im
        nw, nh = max(16, int(sp.width * sx)), max(16, int(sp.height * sy))
        sp = sp.resize((nw, nh), Image.Resampling.BILINEAR).rotate(ang, resample=Image.Resampling.BILINEAR, expand=True, fillcolor=(0, 0, 0))

        b_arr = np.asarray(base, dtype=np.float32)
        s_arr = np.asarray(sp, dtype=np.float32)
        ox = (240 - sp.width) // 2 + int(dx)
        oy = (240 - sp.height) // 2 + int(dy)
        x0, y0 = max(0, ox), max(0, oy)
        x1, y1 = min(240, ox + sp.width), min(240, oy + sp.height)
        if x1 > x0 and y1 > y0:
            sub = s_arr[y0 - oy : y1 - oy, x0 - ox : x1 - ox]
            # 模拟实机纯黑透明键色叠加（平滑抗锯齿过渡）
            lum = np.max(sub, axis=2)
            a = np.clip((lum - 8.0) / 10.0, 0.0, 1.0)[..., None]
            b_arr[y0:y1, x0:x1] = b_arr[y0:y1, x0:x1] * (1.0 - a) + sub * a
        return Image.fromarray(np.clip(b_arr, 0, 255).astype(np.uint8), mode="RGB")

    # (A) 10 只全明星「动漫情景 + 3D 主角」5x2 总览图
    grid = Image.new("RGB", (5 * 248 + 8, 2 * 248 + 8), (15, 20, 32))
    preview_states = [1, 2, 0, 2, 2, 2, 1, 1, 1, 1]  # 每只挑最具动画片名场面的动作！
    for i, name in enumerate(pet_order):
        sp = ditto_forms[0] if name == "ditto" else pet_frames[name][preview_states[i]]
        card = composite_card(bg_list[i], sp)
        grid.paste(card, (8 + (i % 5) * 248, 8 + (i // 5) * 248))
    grid.save(PROJ_DIR / "allstar_showcase.png")
    grid.save(ART_DIR / "allstar_showcase.png")
    print("[OK] 已生成 10 只全明星动漫情景总览图: allstar_showcase.png")

    # (B) 百变怪「全员 11 形态豆豆眼大满贯」总览图 (6x2，最后1格留黑)
    dgrid = Image.new("RGB", (6 * 184 + 7 * 6, 2 * 184 + 3 * 6), (16, 12, 28))
    for i, sp in enumerate(ditto_forms):
        dgrid.paste(sp, (6 + (i % 6) * 190, 6 + (i // 6) * 190))
    dgrid.save(PROJ_DIR / "ditto_all_forms.png")
    dgrid.save(ART_DIR / "ditto_all_forms.png")
    print("[OK] 已生成百变怪全员 11 形态豆豆眼总览图: ditto_all_forms.png")

    # (C) 生成 20fps 流畅多动作动态预览 GIF（展示左右巡逻转身、起跳压扁回弹、贴脸放大、全员变身与背景视差！）
    gif_frames = []
    fps = 18
    per_pet = 34  # 每只演示 ~1.9 秒，共 340 帧
    for i, name in enumerate(pet_order):
        for f in range(per_pet):
            t = f / float(fps)
            # 演示多种动作编排：前段左右巡逻+自动转身，中段起跳压扁回弹，后段贴脸放大+大招！
            if name == "ditto":
                sp = ditto_forms[(f // 6) % len(ditto_forms)]
                dx = math.sin(t * 4.5) * 20
                dy = -abs(math.sin(t * 6.5)) * 18 + 8
                sx = 1.0 + 0.08 * math.sin(t * 9)
                sy = 1.0 - 0.07 * math.sin(t * 9)
                ang = math.sin(t * 5) * 8
                flip = False
            else:
                st = 0 if t < 0.65 else (1 if t < 1.25 else 2)
                sp = pet_frames[name][st]
                # 左右巡逻 + 自动镜像转身
                walk = math.sin(t * 3.6)
                dx = walk * 24.0
                flip = (math.cos(t * 3.6) < 0) and (name in ("pikachu", "squirtle", "eevee", "jigglypuff", "lapras"))
                jump = max(0.0, math.sin(t * 8.5))
                peek = 0.14 * max(0.0, math.sin((t - 0.8) * 3.0)) if st >= 1 else 0.0
                sx = 1.0 + peek + (0.08 if jump < 0.15 else -0.05 * jump)
                sy = 1.0 + peek + (-0.07 if jump < 0.15 else 0.08 * jump)
                dy = 8 - jump * 18
                ang = math.sin(t * 7.2) * 7.0
            card = composite_card(bg_list[i], sp, dx=dx, dy=dy, sx=sx, sy=sy, ang=ang, flip=flip)
            gif_frames.append(card)

    gif_frames[0].save(PROJ_DIR / "scenes_hd.gif", save_all=True, append_images=gif_frames[1:],
                       duration=int(1000 / fps), loop=0, optimize=True)
    gif_frames[0].save(ART_DIR / "scenes_hd.gif", save_all=True, append_images=gif_frames[1:],
                       duration=int(1000 / fps), loop=0, optimize=True)
    print(f"[OK] 已生成 10 只全明星多动作流畅 GIF: scenes_hd.gif ({len(gif_frames)} 帧)")


if __name__ == "__main__":
    main()
