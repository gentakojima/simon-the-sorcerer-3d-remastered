"""Summarize optional foreground DirectDraw presentation timings on exit."""
from collections import defaultdict
from itertools import groupby
from pathlib import Path
import math
import statistics
import struct
import tempfile


def measurements(path: Path):
    # The adapter writes a pair of DWORDs per foreground frame. A zero
    # interval starts a new sample after a book, loading or focus change.
    if not path.is_file():
        return {}
    raw=path.read_bytes()
    records=struct.iter_unpack("<II",raw[:len(raw)//8*8])
    by_mode=defaultdict(list)
    for mode,group in groupby(records,key=lambda item:item[0] if item[1] else 0):
        if mode not in range(1,10):
            continue
        times=[us for _,us in group]
        end=sum(times)
        elapsed=0
        for us in times:
            elapsed+=us
            # Match the warm-up and tail trim of renderer-benchmark.csv.
            if 450000<elapsed<end-250000:
                by_mode[mode].append(us)
    return dict(by_mode)


def results(path):
    for mode,samples in sorted(measurements(path).items()):
        # Avoid presenting a few transition frames as a scene benchmark.
        if len(samples)<5 or sum(samples)<1_000_000:
            continue
        samples.sort()
        scene={1:"Menu",8:"Dialogue choices",9:"Speech"}.get(mode)
        if not scene:
            device=("Keyboard","Mouse","Controller")[(mode-2)%3]
            scene=f"Play · {device} · hints "+("on" if mode<5 else "off")
        yield (scene,len(samples),1_000_000*len(samples)/sum(samples),
               statistics.median(samples)/1000,samples[math.ceil(.95*len(samples))-1]/1000)


def benchmark(game,launch):
    """No changes to saved options or controls. Remove all samples on exit."""
    with tempfile.TemporaryDirectory(prefix=".s3d-bench-",dir=game) as folder:
        path=Path(folder)
        code=launch(path.name)
        rows=list(results(path/"frames.bin"))
        if rows:
            print("Foreground frames · mean FPS · median / 95th percentile frame time")
            for label,n,fps,median,p95 in rows:
                print(f"{label} · {n} frames · {fps:.1f} FPS · {median:.1f} / {p95:.1f} ms")
        else:
            print("No stable menu or gameplay sample. Stay in each scene for a few seconds.")
        return code
