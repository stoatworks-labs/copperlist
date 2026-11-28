"""Every parameter must actually change the picture.

A uniform name that does not match between the C++ and the GLSL is silently
ignored, and a control whose value never reaches the demo is dead just as
quietly: everything compiles, links, loads and renders. Nothing else in this
repo catches that.

So: render each parameter at two positions and report any that made no
difference at all.

    python3 tools/sweep.py [--size WxH] [--jobs N] [--binary PATH]

Exit code 1 means something is dead.

------------------------------------------------------------------ the traps

**Most of the demo moves, so most controls need time to pass.** Every render
is thirty host frames in (field 24 at 50 Hz), so a speed, a spin or a travel
has had fields to act in.

**Colour Cycle rotates three registers.** Its top rate is a step every other
field, and at field 24 that is twelve steps -- a whole number of turns of a
three-entry range, which reads as dead against 0. It is swept 35 frames in
(field 28, fourteen steps).

**Spin X and Spin Y are symmetric about 0.5**, and so is a cube: swept to
0.75 rather than 1.

**Wave Length needs a wave**, and it has one by default (Wave Height 0.4).

**Pixel Aspect only exists under Fit and Fit Smooth**; Integer is whole
multiples and ignores it. Swept with Scaling = Fit.

**Background only shows in the letterbox**, and at 320x180 Integer has none:
it is x1, 320 wide, and cropped top and bottom. Swept with Scaling = Fit,
which always leaves side bars at 16:9.

**Every name must be unique.** `--set` finds a parameter by name.

**A dropdown holds its element VALUE**, and its SDK range reads back 0..1
(the fleet trap), so `cptest --list` prints the real range.

**Never sweep the About block**, which opens a web browser, and not the Text:
it is a string, and `--list` says so.
"""
import argparse
import atexit
import concurrent.futures
import os
import pathlib
import re
import shutil
import subprocess
import sys
import tempfile
import zlib

ROOT = pathlib.Path(__file__).resolve().parent.parent
BIN = str(ROOT / "build" / "cptest")
# Two renders a control, gone at exit: verify.sh sweeps twice a run, and the
# folders used to stay in $TMPDIR, fifty PNGs each.
SCRATCH = tempfile.mkdtemp(prefix="cpsweep")
atexit.register(shutil.rmtree, SCRATCH, True)

WIDTH, HEIGHT = 480, 270
FRAMES = 30

# Parameters that cannot or must not be swept, with the reason.
SKIP = {}

# Spin 0 and Spin 1 are -16 and +16 steps a field: at field 24 a cube turned
# one way and the same cube turned the other are near mirror images, and a
# cube is symmetric. The top of the sweep is 0.75 (+8) instead.
CONTEXT = {
    "Colour Cycle": {"_frames": 35},
    "Spin X": {"_high": 0.75},
    "Spin Y": {"_high": 0.75},
    "Pixel Aspect": {"Scaling": 1},
    "Background": {"Scaling": 1},
}


def parameters():
    """id, name, kind, low, high from the harness's own declaration."""
    out = subprocess.run([BIN, "--list"], capture_output=True, text=True)
    if out.returncode != 0:
        print("could not list parameters:", out.stdout, out.stderr)
        sys.exit(1)

    found = []
    for line in out.stdout.splitlines():
        m = re.match(
            r"\s*(\d+)\s+(.+?)\s{2,}(\S+)\s+([\d.eE+-]+)\s+\[\s*([\d.eE+-]+)\s*\.\.\s*([\d.eE+-]+)\s*\]",
            line,
        )
        if m:
            found.append(
                (int(m.group(1)), m.group(2).strip(), m.group(3),
                 float(m.group(5)), float(m.group(6)))
            )
        else:
            m = re.match(r"\s*(\d+)\s+(.+?)\s{2,}(about|text|buffer)\s", line)
            if m:
                found.append((int(m.group(1)), m.group(2).strip(), m.group(3), 0.0, 0.0))
    return found


def render(path, overrides, frames):
    args = [BIN, "--out", path, "--size", f"{WIDTH}x{HEIGHT}", "--frames", str(frames)]
    merged = {k: v for k, v in overrides.items() if not k.startswith("_")}
    for name, value in merged.items():
        args += ["--set", f"{name}={value}"]
    r = subprocess.run(args, capture_output=True, text=True)
    if r.returncode != 0:
        print("render failed:", " ".join(args), r.stdout, r.stderr)
        sys.exit(1)
    return pathlib.Path(path).read_bytes()


def pixels(png):
    """Raw RGBA out of the harness's own PNG (filter 0 rows), so nothing else
    is a dependency."""
    i = 8
    idat = b""
    width = height = 0
    while i < len(png):
        length = int.from_bytes(png[i:i + 4], "big")
        kind = png[i + 4:i + 8]
        data = png[i + 8:i + 8 + length]
        if kind == b"IHDR":
            width = int.from_bytes(data[0:4], "big")
            height = int.from_bytes(data[4:8], "big")
        elif kind == b"IDAT":
            idat += data
        i += 12 + length
    raw = zlib.decompress(idat)
    stride = width * 4
    out = bytearray()
    for row in range(height):
        out += raw[row * (stride + 1) + 1:(row + 1) * (stride + 1)]
    return out


def difference(a, b):
    pa, pb = pixels(a), pixels(b)
    if len(pa) != len(pb):
        return 1.0, len(pa)
    changed = sum(1 for x, y in zip(pa, pb) if x != y)
    return changed / max(len(pa), 1), changed


def sweep_one(job):
    pid, name, low, high, context = job
    frames = context.get("_frames", FRAMES)

    lo = dict(context)
    hi = dict(context)
    lo[name] = context.get("_low", low)
    hi[name] = context.get("_high", high)

    a = render(f"{SCRATCH}/{pid}_lo.png", lo, frames)
    b = render(f"{SCRATCH}/{pid}_hi.png", hi, frames)
    fraction, count = difference(a, b)
    # Progress as it happens, on stderr, so a run that is cut off by a CI
    # timeout still says how far it got.
    print(f"  swept {pid:3d} {name}", file=sys.stderr, flush=True)
    return pid, name, fraction, count


def main():
    global WIDTH, HEIGHT, BIN

    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("--size", default="%dx%d" % (WIDTH, HEIGHT))
    ap.add_argument("--jobs", type=int, default=0)
    ap.add_argument("--binary", default=BIN)
    args = ap.parse_args()
    BIN = args.binary
    if "x" in args.size:
        WIDTH, HEIGHT = (int(v) for v in args.size.split("x", 1))
    jobs = args.jobs or min(8, os.cpu_count() or 1)

    if not pathlib.Path(BIN).exists():
        print(f"{BIN} is not built")
        return 1

    skipped = []
    work = []
    for pid, name, kind, low, high in parameters():
        if kind == "about":
            skipped.append((name, "a button that opens a web browser"))
            continue
        if kind in ("text", "buffer") or name in SKIP:
            skipped.append((name, SKIP.get(name, kind)))
            continue
        context = CONTEXT.get(name, {})
        work.append((pid, name, low, high, context))

    results = []
    with concurrent.futures.ThreadPoolExecutor(max_workers=jobs) as pool:
        for r in pool.map(sweep_one, work):
            results.append(r)

    dead = []
    for pid, name, fraction, count in sorted(results):
        if count == 0:
            dead.append(name)
            print(f"DEAD  {pid:4d}  {name}")
        else:
            print(f"ok    {pid:4d}  {name}  ({count} subpixels, {fraction * 100:.2f}%)")

    print()
    for name, why in skipped:
        print(f"skip  {name}: {why}")

    print(f"\n{len(results)} swept, {len(dead)} dead, {len(skipped)} skipped, {jobs} at a time")
    if dead:
        print("\nDEAD CONTROLS: " + ", ".join(dead))
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
