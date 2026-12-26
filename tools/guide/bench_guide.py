"""Exercise real C3 display, IMU queue and shake logic with serial replay."""
import time,re,sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]))
from perf import monitor
def listen(seconds):
    until=time.monotonic()+seconds
    lines=[]
    while time.monotonic()<until:
        line=s.readline().decode(errors='replace').strip()
        if line:
            lines.append(line)
            if line.startswith(('[GUIDE]','[TANK]','[VIEW]','[SCENE]','[INPUT]')):print(line,flush=True)
    return '\n'.join(lines)
with monitor('COM3') as s:
    try:
        s.write(b'?')
        assert 'enabled=1 entryMs=5000' in listen(1)
        s.write(b'1p')
        listen(1.2)
        s.write(b'S')
        assert 'open=1' not in listen(6.2)
        print('PASS short shake',flush=True)
        for tank,cmd,hold in [(0,b'V',8.6),(1,b'Z',10.5),(1,b'Y',6.6)]:
            if cmd==b'Z':s.write(b'q');listen(1.2)
            print('profile',cmd,flush=True)
            s.write(cmd)
            output=listen(hold)
            match=re.search(r'open=1 elapsed=(\d+) tank=(\d) scene=0',output)
            assert match and int(match[1])==5000 and int(match[2])==tank,output[-500:]
            assert 'LCD ready' in output and 'open=0' not in output and '[GUIDE] ready=1' in output
            assert 'gesture=2' not in output
            s.write(b'Y')
            output=listen(1.4)
            match=re.search(r'open=0 elapsed=(\d+)',output)
            assert match and 220<=int(match[1])<=650 and 'open=1' not in output,output[-500:]
            s.write(b'?')
            output=listen(1)
            assert f'active={tank}' in output
            assert 'imu=70' in output and 'double=1' in output
            print('PASS',tank,cmd,flush=True)
    finally:
        s.write(b'P1')
        listen(.6)
