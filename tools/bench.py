"""Windows bench launcher. Only target a single native Espressif USB serial port."""
from pathlib import Path
import argparse
import subprocess
import sys

from serial.tools import list_ports


def main():
    if not sys.stdout.isatty():
        sys.stdout.reconfigure(encoding="utf-8")
    parser = argparse.ArgumentParser()
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--check", action="store_true")
    mode.add_argument("--monitor", action="store_true")
    opts = parser.parse_args()
    ports = list(list_ports.comports())
    for p in ports:
        print(p.device, p.description)
    candidates = [p.device for p in ports if (p.vid, p.pid) == (0x303A, 0x1001)]
    if not candidates:
        print("未发现乐鑫原生 USB 串口。请检查数据线、USB 接口或按 README 进入下载模式。")
        return 1
    if len(candidates) != 1:
        print("检测到多个乐鑫设备。请只保留要测试的 C3 再试。")
        return 1
    port = candidates[0]
    print(f"目标串口 {port}。USB 标识不能区分不同型号的乐鑫芯片。", flush=True)
    if opts.check:
        return 0
    pio = Path(sys.executable).with_name("pio.exe")
    cwd = Path(__file__).resolve().parents[1] / "firmware"
    if opts.monitor:
        return subprocess.call([pio, "device", "monitor", "-p", port, "-b", "115200"], cwd=cwd)
    return subprocess.call([pio, "run", "-e", "bringup", "-t", "upload", "--upload-port", port], cwd=cwd)


if __name__ == "__main__":
    raise SystemExit(main())
