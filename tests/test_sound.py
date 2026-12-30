"""Sound checks: python3 tests/test_sound.py. The first half suits any effect, the second is for this one."""
import sys
import numpy as np
import harness as h
from harness import PARAMS, S, db, noise, rms, run, sine, value

fails = 0
def check(name, ok, info=""):
    global fails
    fails += not ok
    print("PASS" if ok else "FAIL", name, info)

# ---- Any effect ------------------------------------------------------------
PEAK = 4.0        # loudest allowed output for noise peaking near 1
CLICK = -45       # dB, highest allowed click when a control jumps. Raise only for effects that chop on purpose

rng = np.random.default_rng(7)
def wild(n, sr):  # every control jumping about at random
    hold = sr // 10
    return {p: np.repeat(value(p, rng.random(n // hold + 1)), hold)[:n] for p in PARAMS}

for sr in (44100, 48000, 96000, 192000):
    x = noise(3, sr, .3); y = run(x, sr, 64, **wild(len(x), sr))
    check(f"stable at {sr} Hz with controls jumping", np.isfinite(y).all() and np.abs(y).max() < PEAK, f"peak {np.abs(y).max():.2f}, {100 * h.cpu:.1f}% of one core")
x = noise(2)
check("same sound at any buffer size", np.allclose(run(x, block=1), run(x, block=1024), atol=1e-5))
x = np.vstack([noise(1), np.zeros((int(S * (h.TAIL * 2 + 1)), 2))])
check("goes quiet after the music stops", db(np.abs(run(x)[-S // 4:]).max()) < -60)
check("silence stays silent", db(np.abs(run(np.zeros((S, 2)))).max()) < -90)
for p in PARAMS:
    x = sine(100); n = len(x); k = np.full(n, float(value(p, 0))); k[n // 3:2 * n // 3] = value(p, 1)
    d = np.abs(np.diff(run(x, **{p: k})[:, 0], 3))
    check(f"no click when {p} jumps", db(d[S // 2:].max() / .4) < CLICK, f"{db(d[S // 2:].max() / .4):.0f} dB")

# ---- This effect: replace these --------------------------------------------
x = noise()
check("Mix at 0 leaves the sound untouched", np.allclose(run(x, mix=0), x, atol=1e-6))
x = sine(5000); g = db(rms(run(x, cutoff=500)[S:]) / rms(x))
check("Cutoff removes highs", g < -30, f"{g:.0f} dB at 5 kHz")
x = sine(60); g = db(rms(run(x, cutoff=500)[S:]) / rms(x))
check("Cutoff keeps the bass", abs(g) < .5, f"{g:+.1f} dB at 60 Hz")
y = run(noise(), mono=1)[S:]
check("Mono makes both sides equal", np.allclose(y[:, 0], y[:, 1], atol=1e-5))

print("all passed" if not fails else f"{fails} failed")
sys.exit(bool(fails))
