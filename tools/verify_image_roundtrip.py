#!/usr/bin/env python3
"""PNG / BMP / WebP 随机像素「编码 → 自家解码 → 逐像素一致」门禁。

像素完全由统一种子生成（种子每次打印，nightly 由 TERMCHART_RANDOM_SEED 下发），
因此每次跑的都是新码流，又能凭种子无损复现。PNG/WebP 走本库编码器，BMP 由
Python 按 24-bit 规范写出（本库只有 BMP 解码器）；三种格式都用 decode_image
回到 Bitmap，再做宽/高/通道/逐像素比对。

用法：
  python tools/verify_image_roundtrip.py --random-cases 12 --seed 12345
  python tools/verify_image_roundtrip.py --random-cases 200   # nightly

退出码：0 全通过；1 有分叉；2 环境不满足。
"""
from __future__ import annotations

import argparse
import hashlib
import os
import shutil
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

import termchart_random as trandom

ROOT = Path(__file__).resolve().parents[1]
PROBE_SRC = ROOT / "tools" / "image_roundtrip_probe.cpp"
FORMATS = ("png", "webp", "bmp")


def find_cxx(explicit: str | None) -> str | None:
    if explicit:
        return explicit
    if os.environ.get("CXX"):
        return os.environ["CXX"]
    for name in ("g++", "c++", "clang++"):
        p = shutil.which(name)
        if p:
            return p
    return None


def build_probe(cxx: str, out: Path) -> bool:
    lib = ROOT / "build" / "ninja" / "libtermchart.a"
    if not lib.is_file():
        print(f"FAIL: missing {lib} (先构建 ninja preset)", file=sys.stderr)
        return False
    cmd = [cxx, "-std=c++20", "-O2", "-DTERMCHART_STATIC",
           "-I" + str(ROOT / "include"), "-I" + str(ROOT / "src"),
           "-o", str(out), str(PROBE_SRC), str(lib)]
    r = subprocess.run(cmd, cwd=ROOT, capture_output=True)
    if r.returncode:
        sys.stderr.write(r.stderr.decode(errors="replace")[-2000:])
    return r.returncode == 0


def bmp_bytes(pixels: bytes, w: int, h: int, channels: int) -> bytes:
    """24-bit bottom-up BMP，行按 4 字节对齐；与自家解码器互不共享代码。"""
    stride = ((w * 3 + 3) // 4) * 4
    body = bytearray()
    for y in range(h - 1, -1, -1):
        row = bytearray()
        for x in range(w):
            i = (y * w + x) * channels
            row += bytes((pixels[i + 2], pixels[i + 1], pixels[i]))
        row += bytes(stride - len(row))
        body += row
    size = 54 + len(body)
    header = (b"BM" + struct.pack("<IHHI", size, 0, 0, 54) +
              struct.pack("<IiiHHIIiiII", 40, w, h, 1, 24, 0, len(body),
                          0, 0, 0, 0))
    return header + bytes(body)


def one_case(probe: Path, rnd, tmp: Path) -> tuple[str, bool, str]:
    fmt = rnd.choice(FORMATS)
    w, h = rnd.randrange(1, 65), rnd.randrange(1, 65)
    channels = rnd.choice((3, 4))
    pixels = bytes(rnd.randrange(256) for _ in range(w * h * channels))
    spec = tmp / "case.spec"
    spec.write_bytes(struct.pack("<IIBBBB", w, h, channels, 0, 0, 0) + pixels)
    src = tmp / "case.in"
    if fmt == "bmp":
        src.write_bytes(bmp_bytes(pixels, w, h, channels))
    out = tmp / "case.out"
    out.unlink(missing_ok=True)
    r = subprocess.run([str(probe), fmt, str(spec), str(src), str(out)],
                       capture_output=True)
    if r.returncode or not out.exists():
        return fmt, False, (r.stderr.decode(errors="replace")[-200:] or "probe failed")
    digest = hashlib.sha256(out.read_bytes()).hexdigest()
    return fmt, True, digest


def main() -> int:
    ap = argparse.ArgumentParser()
    trandom.add_random_args(ap)
    ap.add_argument("--cxx", default=None)
    args = ap.parse_args()
    seed = trandom.resolve_seed(args.seed)
    trandom.announce(seed, "image_roundtrip", args.random_cases)
    cxx = find_cxx(args.cxx)
    if not cxx:
        print("FAIL: C++ compiler not found", file=sys.stderr)
        return 2

    with tempfile.TemporaryDirectory(prefix="termchart_image_rt_") as td:
        tmp = Path(td)
        probe = tmp / ("probe.exe" if os.name == "nt" else "probe")
        if not build_probe(cxx, probe):
            return 2
        rnd = trandom.rng_for(seed, "image_roundtrip")
        bad = 0
        hashes: list[str] = []
        for i in range(args.random_cases):
            fmt, ok, result = one_case(probe, rnd, tmp)
            if ok:
                hashes.append(f"{fmt}:{result[:16]}")
                continue
            bad += 1
            print(f"  RANDOM IMAGE MISMATCH case={i} fmt={fmt}: {result}")
        print(f"RANDOM IMAGE ORACLE: {'PASS' if not bad else 'FAIL'} "
              f"cases={args.random_cases} bad={bad} seed={seed}")
        if hashes:
            print("RANDOM IMAGE HASH SAMPLE:", " ".join(hashes[:5]))
    return 1 if bad else 0


if __name__ == "__main__":
    raise SystemExit(main())
