"""Recompute the packaged frame summary without an Android SDK or phone."""
import csv
import sys
from pathlib import Path
from frames import summarize

def verify(root):
    with (root/'summary.csv').open(encoding='utf8', newline='') as f:
        rows = list(csv.DictReader(f))
    totals={}
    for row in rows:
        with (root/row['file']).open(encoding='utf8', newline='') as f:
            times = [int(r['elapsed_ns']) for r in csv.DictReader(f)]
        if not times or times[0] != 0 or any(a >= b for a,b in zip(times,times[1:])):
            raise ValueError('Invalid timestamps for '+row['file'])
        data = summarize(times)
        keys = ['intervals','seconds','fps','median_ms','p95_ms','over_25ms','over_50ms']
        for key, value in zip(keys, data):
            if float(row[key]) != value:
                raise ValueError(f"{row['file']} {key} expected {row[key]}, computed {value}")
        if row.get('cpu_pct'):
            expected = round(float(row['core_s'])*100/float(row['window_s']),2)
            if abs(expected - float(row['cpu_pct']))>0.011:
                raise ValueError('CPU calculation mismatch for '+row['file'])
        worst = max(b-a for a,b in zip(times,times[1:])) / 1e6
        print(f"{row['file']}   {data[2]:.2f} fps   p95 {data[4]:.2f} ms   max {worst:.2f} ms")
        if root.name in ('alpha3','alpha4') and row.get('target')=='60':
            build=row['build']
            sample=totals.setdefault(build,[0.,0.,0.,0])
            sample[0]+=float(row['core_s'])
            sample[1]+=float(row['window_s'])
            sample[2]+=times[-1]/1e9
            sample[3]+=int(row['intervals'])
    if not rows:
        raise ValueError('No summary rows')
    for name,(core,wall,seconds,frames) in totals.items():
        print(f"{name} at 60: {100*core/wall:.2f}% of one virtual core, {frames/seconds:.2f} FPS, {wall:.2f} s")

if __name__=='__main__':
    if len(sys.argv)>1:
        verify(Path(sys.argv[1]))
    else:
        for path in ('measurements','alpha2','alpha3','alpha4'):
            verify(Path(__file__).with_name(path))
