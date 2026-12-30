"""Runs src/Engine.h from Python. Needs numpy and g++."""
import os, subprocess, tempfile
import numpy as np

_here = os.path.dirname(os.path.abspath(__file__))
_tmp = tempfile.mkdtemp()
exe = _tmp + "/render"
subprocess.check_call(["g++", "-std=c++17", "-O2", "-Wall", "-Wextra", _here + "/render.cpp", "-o", exe])

_lines = subprocess.check_output([exe, "params"], text=True).split("\n")
PARAMS = {}
for line in _lines[:-2]:
    i, lo, hi, d, log, tog = line.split("\t")
    PARAMS[i] = dict(min=float(lo), max=float(hi), initial=float(d), log=log == "1", toggle=tog == "1")
TAIL = float(_lines[-2])
S = 44100
cpu = 0.0  # share of one core used by the last run


def value(p, n):
    """Control position 0..1 to its real value."""
    q = PARAMS[p]
    if q["toggle"]: return (np.asarray(n) >= .5) * 1.0
    return q["min"] * (q["max"] / q["min"]) ** np.asarray(n, float) if q["log"] else q["min"] + np.asarray(n, float) * (q["max"] - q["min"])


def run(x, sr=S, block=256, **controls):
    """x: frames x 2. Controls: a number or one value per frame, in real units. Others stay at their initial value."""
    global cpu
    unknown = set(controls) - set(PARAMS)
    if unknown: raise KeyError(f"no such control: {unknown}")
    k = np.stack([np.broadcast_to(np.asarray(controls.get(p, q["initial"]), "<f4"), len(x)) for p, q in PARAMS.items()], 1)
    np.asarray(x, "<f4").tofile(_tmp + "/i"); np.ascontiguousarray(k, "<f4").tofile(_tmp + "/k")
    cpu = float(subprocess.check_output([exe, _tmp + "/i", _tmp + "/o", _tmp + "/k", str(sr), str(block)]))
    return np.fromfile(_tmp + "/o", "<f4").reshape(-1, 2)


def db(v): return 20 * np.log10(max(float(v), 1e-12))
def rms(v): return float(np.sqrt(np.mean(np.square(v, dtype=float))))
def sine(hz, seconds=3, sr=S, level=.4): return np.repeat(level * np.sin(2 * np.pi * hz * np.arange(int(sr * seconds)) / sr)[:, None], 2, 1).astype("f4")
def noise(seconds=3, sr=S, level=.1, seed=1): return np.random.default_rng(seed).normal(0, level, (int(sr * seconds), 2)).astype("f4")
