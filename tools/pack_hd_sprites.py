#!/usr/bin/env python3
"""
Nano Banana 3D 盲盒四宫格 -> ESP32-C3 原生 240x240 高清 JPEG 精灵打包器

功能：
1. 读取 Nano Banana 生成的 2x2 纯黑底高清 3D 角色图，自动切分为 4 格
2. 智能压黑暗底微噪点（保护柔光边缘过渡，确保放进 30mm 透明棱镜 100% 隐形无灰框）
3. 自动检测非黑主体包围盒，居中对齐并 LANCZOS 高清缩放到 184x184
4. 编码为 4:4:4 无色度抽样损失高质量 JPEG，写入 firmware/include/hd_sprites.h (PROGMEM)
5. 同时生成 240x240 实机 1:1 高清动图预览 (scenes_hd.gif) 与高清总览图 (pokemon_hd_showcase.png)
"""

import io
import math
import os
import subprocess
from pathlib import Path
import numpy as np
from PIL import Image, ImageDraw, ImageFilter

ART_DIR = Path(os.environ.get("ART_DIR", "assets/art"))
PROJ_DIR = Path(__file__).resolve().parent.parent
OUT_HEADER = PROJ_DIR / "firmware" / "include" / "hd_sprites.h"
CACHE_DIR = PROJ_DIR / ".venv" / "hd_frames"

SPRITE_SIZE = 184
JPEG_QUALITY = 88


def find_latest(prefix: str) -> Path | None:
    hits = sorted(ART_DIR.glob(f"{prefix}*.jpg"), key=lambda p: p.stat().st_mtime, reverse=True)
    return hits[0] if hits else None


def clean_and_center(tile: Image.Image, target_size: int = SPRITE_SIZE, pad_ratio: float = 0.06) -> Image.Image:
    """智能压纯黑底 + 自动居中裁切 + LANCZOS 高清缩放"""
    arr = np.asarray(tile.convert("RGB"), dtype=np.float32)
    lum = np.max(arr, axis=2)

    # 软阈值压纯黑：<=14 完全归零，14..30 平滑过渡，既杜绝灰框又保留梦幻外发光
    alpha = np.clip((lum - 14.0) / 16.0, 0.0, 1.0)
    arr = arr * alpha[..., None]

    # 检测非黑主体包围盒（稍微裁掉四边 2% 防止万一沾边）
    h, w = lum.shape
    margin = max(2, int(min(h, w) * 0.02))
    mask = lum[margin : h - margin, margin : w - margin] > 20.0
    ys, xs = np.where(mask)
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

    canvas = Image.new("RGB", (target_size, target_size), (0, 0, 0))
    canvas.paste(resized, ((target_size - nw) // 2, (target_size - nh) // 2))
    return canvas


def split_2x2(img_path: Path) -> list[Image.Image]:
    im = Image.open(img_path).convert("RGB")
    w, h = im.size
    hw, hh = w // 2, h // 2
    boxes = [(0, 0, hw, hh), (hw, 0, w, hh), (0, hh, hw, h), (hw, hh, w, h)]
    return [clean_and_center(im.crop(b)) for b in boxes]


def encode_jpeg_bytes(im: Image.Image) -> bytes:
    buf = io.BytesIO()
    im.save(buf, format="JPEG", quality=JPEG_QUALITY, subsampling=0, optimize=True)
    return buf.getvalue()


def main():
    CACHE_DIR.mkdir(parents=True, exist_ok=True)

    # 7 大宝可梦：每只 4 帧 (0=日常待机, 1=互动/开心/变身1, 2=大招爆发/变身2, 3=安睡/隐身/变身3)
    sources = {
        "pikachu":  find_latest("pikachu_"),
        "slowpoke": find_latest("slowpoke_2x2_holo_sheet_"),
        "ditto":    find_latest("ditto_4grid_hologram_"),
        "lapras":   find_latest("lapras_"),
        "psyduck":  find_latest("psyduck_2x2_hologram_sprite_"),
        "gengar":   find_latest("gengar_holo_2x2_sheet_"),
        "eevee":    find_latest("eevee_evolutions_2x2_grid_"),
    }

    print("=== 检测到的 Nano Banana 高清源图 ===")
    for k, v in sources.items():
        print(f"  {k:10s}: {v.name if v else 'MISSING'}")

    missing = [k for k, v in sources.items() if v is None]
    if missing:
        print(f"[WARN] 尚缺以下源图: {missing}，暂不覆盖头文件。")
        return 1

    order = ["pikachu", "slowpoke", "ditto", "lapras", "psyduck", "gengar", "eevee"]
    all_frames: dict[str, list[Image.Image]] = {}
    all_jpgs: list[tuple[str, bytes]] = []

    for name in order:
        tiles = split_2x2(sources[name])
        all_frames[name] = tiles
        for idx, tile in enumerate(tiles):
            tile.save(CACHE_DIR / f"{name}_{idx}.png")
            jpg = encode_jpeg_bytes(tile)
            all_jpgs.append((f"{name}_{idx}", jpg))

    total_kb = sum(len(b) for _, b in all_jpgs) / 1024.0
    print(f"=== 共编码 {len(all_jpgs)} 张 {SPRITE_SIZE}x{SPRITE_SIZE} 高清 JPEG，总占用 Flash: {total_kb:.1f} KB ===")

    # 写出 C++ 头文件 firmware/include/hd_sprites.h
    with open(OUT_HEADER, "w", encoding="utf-8") as f:
        f.write("#pragma once\n#include <stdint.h>\n#include <pgmspace.h>\n\n")
        f.write("// 自动生成：Nano Banana 3D 盲盒手办级 28 帧高清 JPEG 资源 (0 字节静态 RAM)\n")
        f.write(f"constexpr int HD_SPRITE_SIZE = {SPRITE_SIZE};\n")
        f.write("constexpr int HD_PET_COUNT = 7;\n")
        f.write("constexpr int HD_STATES_PER_PET = 4;\n\n")

        for sym, data in all_jpgs:
            f.write(f"const uint8_t jpg_{sym}[{len(data)}] PROGMEM = {{\n")
            for i in range(0, len(data), 20):
                chunk = ",".join(f"0x{b:02X}" for b in data[i : i + 20])
                f.write(f"  {chunk},\n")
            f.write("};\n\n")

        f.write("struct HdSpriteRef { const uint8_t* data; uint32_t len; };\n")
        f.write("const HdSpriteRef HD_SPRITES[HD_PET_COUNT][HD_STATES_PER_PET] = {\n")
        for name in order:
            items = ", ".join(f"{{jpg_{name}_{i}, sizeof(jpg_{name}_{i})}}" for i in range(4))
            f.write(f"  {{ {items} }},\n")
        f.write("};\n")

    print(f"[OK] 已写入: {OUT_HEADER}")

    # 生成 7x2=14 格高清总览展示图（每只展示日常态 + 招牌技能/变身态！）
    grid_w, grid_h = 7 * 240 + 8 * 8, 2 * 240 + 3 * 8
    showcase = Image.new("RGB", (grid_w, grid_h), (12, 16, 26))
    for col, name in enumerate(order):
        for row, state_idx in enumerate((0, 2)):
            cell = Image.new("RGB", (240, 240), (0, 0, 0))
            sp = all_frames[name][state_idx]
            cell.paste(sp, ((240 - SPRITE_SIZE) // 2, (240 - SPRITE_SIZE) // 2))
            showcase.paste(cell, (8 + col * 248, 8 + row * 248))
    showcase_path = PROJ_DIR / "pokemon_hd_showcase.png"
    showcase.save(showcase_path)
    showcase.save(ART_DIR / "pokemon_hd_showcase.png")
    print(f"[OK] 高清 14 格总览图: {showcase_path}")

    # 生成 240x240 流畅 20fps 高清模拟实机动态 GIF（带呼吸弹性缩放 + 摇摆 + 柔光粒子 + 状态切换！）
    gif_frames = []
    fps = 20
    per_pet_frames = 44  # 每只演示 2.2 秒
    for pet_idx, name in enumerate(order):
        tiles = all_frames[name]
        for fi in range(per_pet_frames):
            t = fi / float(fps)
            # 在 0 -> 1 -> 2 状态间丝滑切换演示
            st = 0 if t < 0.75 else (1 if t < 1.45 else 2)
            base_sp = tiles[st]

            # 挤压拉伸呼吸 + 音乐节拍弹跳 + 轻微摇摆（与 ESP32-C3 pushRotateZoomWithAA 完全一致！）
            beat = max(0.0, math.sin(t * 9.5)) ** 4
            sx = 1.0 + 0.045 * math.sin(t * 5.0) + 0.06 * beat
            sy = 1.0 - 0.035 * math.sin(t * 5.0) - 0.04 * beat
            angle = math.sin(t * 3.8) * 6.5
            dx = int(math.sin(t * 2.5) * 14)
            dy = int(-beat * 14 + math.sin(t * 4.5) * 4)

            nw = max(16, int(SPRITE_SIZE * sx))
            nh = max(16, int(SPRITE_SIZE * sy))
            tr = base_sp.resize((nw, nh), Image.Resampling.BILINEAR).rotate(
                angle, resample=Image.Resampling.BILINEAR, expand=True, fillcolor=(0, 0, 0)
            )
            frame = Image.new("RGB", (240, 240), (0, 0, 0))
            draw = ImageDraw.Draw(frame)

            # 极简柔光背景星点（纯黑透明棱镜友好）
            for k in range(14):
                px = (k * 43 + int(t * 18) + pet_idx * 19) % 236 + 2
                py = (k * 31 + 17 + int(math.sin(t * 3 + k) * 6)) % 220 + 8
                r = 2 if (k % 3 == 0) else 1
                col = [(255, 225, 110), (255, 160, 200), (220, 140, 255), (120, 235, 255),
                       (180, 130, 255), (190, 100, 255), (255, 195, 225)][pet_idx]
                draw.ellipse((px - r, py - r, px + r, py + r), fill=col)

            # 粘贴高清 3D 宝可梦（黑底滤色叠加）
            ox = (240 - tr.width) // 2 + dx
            oy = (240 - tr.height) // 2 + dy
            f_arr = np.asarray(frame, dtype=np.uint8).copy()
            t_arr = np.asarray(tr, dtype=np.uint8)
            x0, y0 = max(0, ox), max(0, oy)
            x1, y1 = min(240, ox + tr.width), min(240, oy + tr.height)
            if x1 > x0 and y1 > y0:
                sub = t_arr[y0 - oy : y1 - oy, x0 - ox : x1 - ox]
                f_arr[y0:y1, x0:x1] = np.maximum(f_arr[y0:y1, x0:x1], sub)
            frame = Image.fromarray(f_arr, mode="RGB")
            draw = ImageDraw.Draw(frame)

            # 底部迷你全息音乐律动光条
            bar_col = [(255, 215, 60), (255, 145, 185), (225, 130, 255), (85, 225, 255),
                       (165, 120, 255), (195, 75, 255), (255, 180, 215)][pet_idx]
            for bi in range(16):
                bh = int(3 + (14 * beat + 6) * (0.45 + 0.55 * math.sin(t * 10 + bi * 0.6)))
                bx = 24 + bi * 12
                draw.rounded_rectangle((bx, 234 - bh, bx + 7, 235), radius=2, fill=bar_col)

            gif_frames.append(frame)

    gif_path = PROJ_DIR / "scenes_hd.gif"
    gif_frames[0].save(
        gif_path,
        save_all=True,
        append_images=gif_frames[1:],
        duration=int(1000 / fps),
        loop=0,
        optimize=True,
    )
    gif_frames[0].save(
        ART_DIR / "scenes_hd.gif",
        save_all=True,
        append_images=gif_frames[1:],
        duration=int(1000 / fps),
        loop=0,
        optimize=True,
    )
    print(f"[OK] 高清流畅 20fps 动态预览 GIF: {gif_path} ({len(gif_frames)} 帧)")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
