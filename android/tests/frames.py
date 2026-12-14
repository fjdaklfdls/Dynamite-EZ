"""Capture presentation times for a selected local Android game window."""
import argparse
import csv
import re
import shlex
import statistics
import subprocess
import time
from pathlib import Path

def summarize(ns):
    ms=[(b-a)/1e6 for a,b in zip(ns,ns[1:])]
    if len(ms)<5:
        raise ValueError("Too few timestamps. Check SurfaceFlinger --latency support.")
    return (len(ms),round(sum(ms)/1e3,2),round(1000/statistics.mean(ms),2),
            round(statistics.median(ms),2),round(sorted(ms)[int(.95*len(ms))],2),
            sum(x>25 for x in ms),sum(x>50 for x in ms))

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('serial')
    p.add_argument('out',type=Path)
    p.add_argument('--package',default='org.dynamiteez.android')
    p.add_argument('--seconds',type=float,default=60)
    p.add_argument('--cpu',action='store_true',help='Also report process CPU time if the test device permits it')
    p.add_argument('--ui',action='store_true',help='Measure the Android view layer, e.g. Browse scrolling')
    args=p.parse_args()
    def adb(command):
        return subprocess.check_output(['adb','-s',args.serial,'shell',command],text=True,encoding='utf-8')
    lines=adb('dumpsys SurfaceFlinger --list').splitlines()
    if args.ui:
        prefix=args.package+'/'+args.package+'.EZActivity#'
        layer=next(re.search(re.escape(prefix)+r'[0-9]+',s).group(0) for s in lines if '{'+prefix in s)
    else:
        layer=next(re.search(r'(SurfaceView.*?#[0-9]+)',line).group(1)
                   for line in lines if args.package in line and 'SurfaceView' in line
                   and 'Background' not in line and ('(BLAST)' in line or line.startswith('SurfaceView')))
    if args.cpu:
        pid=int(adb('pidof '+shlex.quote(args.package)).strip())
        ticks=int(adb('getconf CLK_TCK'))
        def stat():
            proc,uptime=adb(f'cat /proc/{pid}/stat /proc/uptime').splitlines()
            fields=proc.rsplit(')',1)[1].split()
            return float(uptime.split()[0]),(int(fields[11])+int(fields[12]))/ticks
        wall0,cpu0=stat()
    def current():
        out=adb('dumpsys SurfaceFlinger --latency '+shlex.quote(layer))
        for line in out.splitlines()[1:]:
            if len(line.split())==3:
                actual=int(line.split()[1])
                if 0<actual<2**62:
                    yield actual
    start=time.monotonic()
    before=max(current(),default=0)
    frames=set()
    while time.monotonic()-start<args.seconds:
        time.sleep(.65)
        frames.update(current())
    if args.cpu:
        wall1,cpu1=stat()
        print(f'{cpu1-cpu0:.2f} core seconds in {wall1-wall0:.2f} seconds, {(cpu1-cpu0)*100/(wall1-wall0):.2f}% of one core')
    times=sorted(x for x in frames if x>before)
    if len(times)<6:
        raise SystemExit("Too few samples. Check that the selected layer is drawing.")
    with args.out.open('w',newline='') as f:
        writer=csv.writer(f)
        writer.writerow(['elapsed_ns'])
        writer.writerows((x-times[0],) for x in times)
    print('intervals seconds fps median_ms p95_ms over_25ms over_50ms')
    print(*summarize(times))
