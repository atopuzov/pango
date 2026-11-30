#!/usr/bin/env python3
"""Run golden-render and compare its PNG output with the golden PNGs.

Usage: golden-compare.py [--update] <golden-render> <backend> <fonts-dir>
                         <golden-dir> <input-dir>

Python standard library only. Files are compared byte for byte. If a file
differs, the script decodes both PNGs and reports the number of pixels
that differ.
"""
import glob
import os
import struct
import subprocess
import sys
import tempfile
import zlib


def decode_png(data):
    """Return (width, height, bpp, rows) for an 8-bit non-interlaced PNG."""
    pos = 8
    idat = b""
    width = height = ctype = 0
    while pos < len(data):
        n, kind = struct.unpack(">I4s", data[pos:pos + 8])
        body = data[pos + 8:pos + 8 + n]
        pos += 12 + n
        if kind == b"IHDR":
            width, height, _depth, ctype = struct.unpack(">IIBB", body[:10])
        elif kind == b"IDAT":
            idat += body
    bpp = {0: 1, 2: 3, 4: 2, 6: 4}[ctype]
    raw = zlib.decompress(idat)
    stride = width * bpp
    rows = []
    prev = bytearray(stride)
    p = 0
    for _ in range(height):
        f = raw[p]
        line = bytearray(raw[p + 1:p + 1 + stride])
        p += 1 + stride
        for i in range(stride):
            a = line[i - bpp] if i >= bpp else 0
            b = prev[i]
            c = prev[i - bpp] if i >= bpp else 0
            if f == 1:
                line[i] = (line[i] + a) & 255
            elif f == 2:
                line[i] = (line[i] + b) & 255
            elif f == 3:
                line[i] = (line[i] + (a + b) // 2) & 255
            elif f == 4:
                pa, pb, pc = abs(b - c), abs(a - c), abs(a + b - 2 * c)
                pr = a if pa <= pb and pa <= pc else (b if pb <= pc else c)
                line[i] = (line[i] + pr) & 255
        rows.append(line)
        prev = line
    return width, height, bpp, rows


def describe_diff(a, b):
    try:
        wa, ha, bpp, ra = decode_png(a)
        wb, hb, _, rb = decode_png(b)
    except Exception as e:  # report only
        return "cannot decode PNG (%s)" % e
    if (wa, ha) != (wb, hb):
        return "size differs: %dx%d vs %dx%d" % (wa, ha, wb, hb)
    count = 0
    for la, lb in zip(ra, rb):
        for x in range(wa):
            if la[x * bpp:(x + 1) * bpp] != lb[x * bpp:(x + 1) * bpp]:
                count += 1
    return "%d pixels differ" % count


def main():
    args = sys.argv[1:]
    update = False
    if args and args[0] == "--update":
        update = True
        args = args[1:]
    if len(args) != 5:
        print(__doc__)
        return 2
    binary, backend, fonts, golden, indir = args

    inputs = sorted(glob.glob(os.path.join(indir, "test-*.txt")) +
                    glob.glob(os.path.join(indir, "*.markup")))
    if not inputs:
        print("no inputs in", indir)
        return 2

    with tempfile.TemporaryDirectory() as out:
        if update:
            out = golden
            os.makedirs(out, exist_ok=True)
        r = subprocess.run([binary, backend, fonts, out] + inputs)
        if r.returncode != 0:
            print("golden-render failed")
            return 1
        if update:
            return 0
        failed = 0
        for inp in inputs:
            name = os.path.basename(inp) + ".png"
            with open(os.path.join(out, name), "rb") as f:
                new = f.read()
            try:
                with open(os.path.join(golden, name), "rb") as f:
                    old = f.read()
            except FileNotFoundError:
                print("not ok - %s: no golden file" % name)
                failed += 1
                continue
            if new != old:
                print("not ok - %s: %s" % (name, describe_diff(old, new)))
                failed += 1
            else:
                print("ok - %s" % name)
        return 1 if failed else 0


sys.exit(main())
