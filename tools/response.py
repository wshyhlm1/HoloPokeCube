"""Replay timed IMU impulses and one microphone edge on a traced C3."""
import argparse
import re
import time
from pathlib import Path
from statistics import median
from perf import monitor


def capture(port, path):
    with path.open('x', encoding='utf8') as log, monitor(port) as board:
        board.timeout = .015
        pending = bytearray()

        def run(cmd, duration):
            board.write(cmd.encode())
            end = time.monotonic() + duration
            while time.monotonic() < end:
                pending.extend(board.read(board.in_waiting or 1))
                while b'\n' in pending:
                    line, _, tail = pending.partition(b'\n')
                    pending[:] = tail
                    print(line.decode(errors='replace').strip(), file=log, flush=True)

        def case(name):
            print('@'+name, file=log, flush=True)

        run('?', 1.2)
        if '[TANK] active=' not in path.read_text(encoding='utf8'):
            raise SystemExit('Expected HoloPokeCube')
        try:
            run('p', .3)
            case('fish-before')
            run('2s', 6.86)
            run('x', .95)
            case('fish-after')
            run('2s', 7.10)
            run('x', .95)
            case('blackout-after')
            run('1h', 6.08)
            run('x', .95)
            case('hide-after')
            run('6f', 5.48)
            run('x', .95)
            case('early-blow')
            run('7', .29)
            run('W', .95)
            case('double')
            run('8', .9)
            run('x', .23)
            run('x', .85)
            for key in ['1','3','4','t','1q']:
                case('tap-'+key)
                run(key, .85)
                for _ in range(3):
                    run('x', .83)
        finally:
            run('P?', .25)


def summarize(path):
    text = path.read_text(encoding='utf8')
    all_times = {-1: [], 1: []}
    for case in text.split('@')[1:]:
        events = re.findall(r'kind=(-?\d+) act=(\d+) ms=(\d+)', case)
        print(case.splitlines()[0], re.findall(r'sceneMs=(\d+)',case), events)
        for kind, act, ms in events:
            if case.startswith('tap-') and int(kind) in all_times:
                all_times[int(kind)].append(int(ms))
    for kind, times in all_times.items():
        if times:
            print(kind, 'n', len(times), 'median', median(times), 'range', min(times), max(times))


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('log', type=Path)
    parser.add_argument('--capture', metavar='PORT')
    args = parser.parse_args()
    if args.capture:
        capture(args.capture, args.log)
    summarize(args.log)
