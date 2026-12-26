#!/usr/bin/env python3
"""
Google Flow / 任意 MP4 视频 -> ESP32-C3 240x240 流畅 MJPEG 序列帧头文件转换器

用法：
  当你用 Google Flow (Veo) 或其他 AI 视频工具生成了纯黑背景的宝可梦循环短视频 (如 pikachu_flow.mp4)：
  python tools\mp4_to_esp32.py pikachu_flow.mp4 firmware\include\flow_clip.h --fps 15 --size 184 --max-frames 36
"""

import argparse
import io
import subprocess
from pathlib import Path
from PIL import Image
import numpy as np


def main():
    ap = argparse.ArgumentParser(description="将 Flow 生成的 MP4 短动画转为 ESP32-C3 MJPEG 头文件")
    ap.add_argument("mp4", type=Path, help="输入 MP4 视频路径")
    ap.add_argument("out", type=Path, help="输出 C++ 头文件 (.h)")
    ap.add_argument("--fps", type=int, default=15, help="抽帧帧率（建议 12~18fps）")
    ap.add_argument("--size", type=int, default=184, help="输出边长（最大 240）")
    ap.add_argument("--quality", type=int, default=82, help="JPEG 画质 (70~90)")
    ap.add_argument("--max-frames", type=int, default=36, help="最大帧数限制（控制 Flash 体积）")
    args = ap.parse_args()

    # 优先使用项目 .venv 里的 imageio_ffmpeg
    ff = subprocess.check_output(
        [r"D:\eps32\.venv\Scripts\python.exe", "-c", "import imageio_ffmpeg; print(imageio_ffmpeg.get_ffmpeg_exe())"],
        text=True,
    ).strip()

    tmp_dir = Path(r"D:\eps32\.venv\flow_tmp")
    tmp_dir.mkdir(parents=True, exist_ok=True)
    for old in tmp_dir.glob("*.png"):
        old.unlink()

    vf = f"fps={args.fps},scale={args.size}:{args.size}:force_original_aspect_ratio=decrease,pad={args.size}:{args.size}:(ow-iw)/2:(oh-ih)/2:black"
    subprocess.run(
        [ff, "-y", "-i", str(args.mp4), "-vf", vf, "-vframes", str(args.max_frames), str(tmp_dir / "f_%04d.png")],
        check=True,
    )

    pngs = sorted(tmp_dir.glob("f_*.png"))
    if not pngs:
        raise SystemExit("未提取到视频帧，请检查输入 MP4 文件。")

    jpgs = []
    for p in pngs:
        im = Image.open(p).convert("RGB")
        arr = np.asarray(im, dtype=np.float32)
        lum = np.max(arr, axis=2)
        alpha = np.clip((lum - 12.0) / 14.0, 0.0, 1.0)
        clean = Image.fromarray(np.clip(arr * alpha[..., None], 0, 255).astype(np.uint8), mode="RGB")
        buf = io.BytesIO()
        clean.save(buf, format="JPEG", quality=args.quality, subsampling=0, optimize=True)
        jpgs.append(buf.getvalue())

    total_kb = sum(len(b) for b in jpgs) / 1024.0
    args.out.parent.mkdir(parents=True, exist_ok=True)
    with open(args.out, "w", encoding="utf-8") as f:
        f.write("#pragma once\n#include <stdint.h>\n#include <pgmspace.h>\n\n")
        f.write(f"// Flow 视频动画帧: {args.mp4.name} | {len(jpgs)}帧 @ {args.fps}fps | {args.size}x{args.size} | {total_kb:.1f} KB\n")
        f.write(f"constexpr int FLOW_CLIP_FRAMES = {len(jpgs)};\n")
        f.write(f"constexpr int FLOW_CLIP_FPS    = {args.fps};\n")
        f.write(f"constexpr int FLOW_CLIP_SIZE   = {args.size};\n\n")
        for i, b in enumerate(jpgs):
            f.write(f"const uint8_t flow_f{i}[{len(b)}] PROGMEM = {{\n")
            for j in range(0, len(b), 20):
                f.write("  " + ",".join(f"0x{x:02X}" for x in b[j : j + 20]) + ",\n")
            f.write("};\n")
        f.write("\nstruct FlowFrameRef { const uint8_t* data; uint32_t len; };\n")
        f.write("const FlowFrameRef FLOW_FRAMES[FLOW_CLIP_FRAMES] = {\n")
        for i in range(len(jpgs)):
            f.write(f"  {{flow_f{i}, sizeof(flow_f{i})}},\n")
        f.write("};\n")
    print(f"[OK] 已生成 Flow 视频头文件: {args.out} ({len(jpgs)} 帧, 总占用 {total_kb:.1f} KB)")


if __name__ == "__main__":
    main()
