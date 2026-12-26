"""Measure real display intervals, IMU delivery and I2S throughput on the C3."""
import argparse
import math
import re
import time
from pathlib import Path
from statistics import mean


def monitor(port):
    import serial
    from serial.tools.list_ports import comports
    targets = [p for p in comports() if p.device == port and (p.vid, p.pid) == (0x303A, 0x1001)]
    if len(targets) != 1:
        raise SystemExit("Expected one Espressif USB device on " + port)
    # Default RTS/DTR transitions on closing a Windows USB port reset this C3.
    board = serial.Serial(None, 115200, timeout=.1)
    board.rts = board.dtr = False
    board.port = port
    return board


def capture(port, path):
    with path.open("x", encoding="utf-8") as f, monitor(port) as board:
        def run(cmd, seconds):
            board.write(cmd.encode())
            end = time.monotonic() + seconds
            while time.monotonic() < end:
                line = board.readline().decode(errors="replace").strip()
                if line:
                    print(line, file=f, flush=True)
        run("?", 1.8)
        if "[TANK] active=" not in path.read_text(encoding="utf-8"):
            raise SystemExit("No response from HoloPokeCube")
        try:
            run("p", .5)
            for key in "1234567890t":
                run(key, 1.5)
                run("w", 2.5)
            run("1q", 2)
            for reef in range(6):
                if reef:
                    run("j", 1)
                run("f", 2.6)
                run("w", 2.4)
        finally:
            board.write(b"P?")


def summarize(path):
    lines = path.read_text(encoding="utf-8")
    frames = [tuple(map(int, m)) for m in re.findall(
        r"\[F\] (-?\d+) (\d+) (\d+) (\d+) (\d+) (\d+)", lines)]
    if not frames:
        raise SystemExit("No frames captured")
    print("scene   n    FPS   p95ms  maxms  drawms  pushms  age95  >100ms  late%  gap15%")
    groups = {str(i): [f for f in frames if f[0] == i] for i in range(17)}
    groups["pets"] = [f for f in frames if 0 <= f[0] < 11]
    groups["tank"] = [f for f in frames if f[0] >= 11]
    for name, group in groups.items():
        if not group:
            continue
        _, dt, draw, push, _, age = zip(*group)
        fps = 1e6 / mean(dt)
        # Fraction of intervals missing their budget, and fraction of elapsed
        # time for which no new frame completed in the preceding 1/15 s.
        late = 100*sum(x*15 > 1_000_000 for x in dt)/len(dt)
        gap = 100*sum(max(0,x*15-1_000_000) for x in dt)/(15*sum(dt))
        def p95(seq):
            return sorted(seq)[math.ceil(len(seq)*.95)-1]
        available = [v for v in age if v != 0xffffffff]
        age95 = p95(available) if available else "N/A"
        print(f"{name:5} {len(dt):4} {fps:6.2f} {p95(dt)/1000:7.1f} {max(dt)/1000:6.1f}"
              f" {mean(draw)/1000:7.1f} {mean(push)/1000:7.1f} {age95:>6} "
              f"{sum(x > 100000 for x in dt):6} {late:6.2f} {gap:7.3f}")
    for tag in ("I2C", "IMU"):
        rows = [dict((k,int(v)) for k,v in re.findall(r"(\w+)=(\d+)", line))
                for line in lines.splitlines() if line.startswith("["+tag+"]")]
        rows = [r for r in rows if len(r) == 4]
        if len(rows)>1:
            delta = {k: rows[-1][k]-v for k,v in rows[0].items()}
            print(tag, delta)
            if tag == "I2C" and delta["reads"]:
                print("wire+bad / reads %.3f%%" % (100*(delta["wire"]+delta["bad"])/delta["reads"]))
            if tag == "IMU" and delta["cycles"]:
                print("failed / cycles %.3f%%" % (100*delta["failed"]/delta["cycles"]))
    if lines.count("[F]") != len(frames):
        print("Warning: incomplete frame records", lines.count("[F]")-len(frames))
    sequence = [int(x) for x in re.findall(r"\[F\] [^\n]*?#(\d+)", lines)]
    if sequence:
        lost = sum((b-a-1) % (1 << 32) for a,b in zip(sequence,sequence[1:]))
        print("Missing serial frame records:", lost, "numbered:", len(sequence))
    gaps = re.findall(r"maxGapMs=(\d+)", lines)
    if gaps:
        print("Maximum interval between good samples since boot (ms):", gaps[-1])
    print("Frames with IMU offline:", sum(f[5] == 0xffffffff for f in frames))
    print("Frames with IMU age > 200ms (incl. offline):", sum(f[5] > 200 for f in frames))
    reports = re.findall(r"Pet=\w+ .*?time=(\d+)", lines)
    counts = re.findall(r"\[IMU\] cycles=(\d+) failed=(\d+)", lines)
    if len(reports)==len(counts) and len(reports)>1:
        duration = (int(reports[-1])-int(reports[0]))/1000
        if duration>0:
            valid = [int(c)-int(f) for c,f in counts]
            print("Approx. good samples/s", round((valid[-1]-valid[0])/duration, 2))
    missing = [i for i in range(17) if not groups[str(i)]]
    if missing:
        print("Scenes outside capture:", missing)
    elapsed = sum(f[1] for f in frames[1:])/1e6
    if elapsed:
        print("I2S blocks/s", round((frames[-1][4]-frames[0][4])/elapsed, 2),
              "NO DMA reports", lines.count("MIC NO DMA"))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("log", type=Path)
    parser.add_argument("--capture", metavar="PORT", help="cycle scenes and gestures, leaving tank mode active")
    args = parser.parse_args()
    if args.capture:
        capture(args.capture, args.log)
    summarize(args.log)
