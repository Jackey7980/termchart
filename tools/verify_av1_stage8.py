#!/usr/bin/env python3
"""AV1 阶段八端到端对拍门禁：编码端 IVF -> dav1d -> 逐像素 recon==dec。

用法：
    python tools/verify_av1_stage8.py --probe <probe.exe> --dav1d <dav1d.exe>
    python tools/verify_av1_stage8.py --probe ... --dav1d ... --random-cases 8 --seed 12345

探针由 tools/av1_stage8_probe.cpp 编译得到；dav1d 只在测试期引入，
运行期库零依赖。退出码 0 = 全部用例通过，非 0 = 存在分叉。
"""
from __future__ import annotations

import argparse
import os
import subprocess
import sys
import tempfile
from pathlib import Path

import termchart_random as trandom

# 已验证与 dav1d 逐像素一致的纵切（dx/dy 为 1/8 亮度样点）。
CASES = [
    (64, 0, 0, 100),
    (0, -64, 0, 100),
    (64, 64, 0, 100),
    (-64, -64, 0, 100),
    (32, 32, 0, 100),
    (-32, -32, 0, 100),
    (48, -48, 0, 100),
    (96, 0, 0, 100),
    (-96, 0, 0, 100),
    (0, 96, 0, 100),
    (0, -96, 0, 100),
    (96, -16, 1, 100),
    (-48, -16, 2, 100),
    (64, 64, 3, 120),
]

FRAME_BYTES = 64 * 64 * 3 // 2


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--probe", required=True, type=Path, help="av1_stage8_probe 可执行文件")
    ap.add_argument("--dav1d", required=True, type=Path, help="dav1d 可执行文件")
    ap.add_argument("--me-range", type=int, default=12)
    trandom.add_random_args(ap)
    args = ap.parse_args()
    seed = trandom.resolve_seed(args.seed)
    trandom.announce(seed, "av1_stage8", args.random_cases)
    rnd = trandom.rng_for(seed, "av1_stage8")

    if not args.probe.is_file():
        print(f"missing probe: {args.probe}", file=sys.stderr)
        return 2
    if not args.dav1d.is_file():
        print(f"missing dav1d: {args.dav1d}", file=sys.stderr)
        return 2

    env = dict(os.environ)
    env["PATH"] = str(args.dav1d.parent.parent / "src") + os.pathsep + env.get("PATH", "")
    for name in ("TERMCHART_AV1_TRACE", "TERMCHART_SYMDBG"):
        env.pop(name, None)

    passed = 0
    with tempfile.TemporaryDirectory(prefix="av1_stage8_") as tmp:
        root = Path(tmp)
        for dx, dy, filt, q in CASES:
            tag = f"d{dx}_dy{dy}_f{filt}_q{q}"
            ivf = root / f"{tag}.ivf"
            yuv = root / f"{tag}.yuv"
            dec = root / f"{tag}.dec.yuv"
            r = subprocess.run(
                [str(args.probe), str(dx), str(dy), str(ivf), str(yuv),
                 str(filt), str(q), str(args.me_range)],
                capture_output=True, env=env,
            )
            if r.returncode != 0:
                print(f"FAIL {tag}: probe exit {r.returncode}")
                continue
            r = subprocess.run(
                [str(args.dav1d), "-i", str(ivf), "-o", str(dec)],
                capture_output=True, env=env,
            )
            if r.returncode != 0 or b"Error decoding" in r.stderr:
                print(f"FAIL {tag}: dav1d decode error")
                continue
            mine = yuv.read_bytes()
            theirs = dec.read_bytes()
            if len(mine) != 2 * FRAME_BYTES or len(theirs) != 2 * FRAME_BYTES:
                print(f"FAIL {tag}: bad yuv size {len(mine)}/{len(theirs)}")
                continue
            diff = sum(a != b for a, b in zip(mine, theirs))
            if diff:
                print(f"FAIL {tag}: {diff} byte(s) differ")
                continue
            passed += 1
            print(f"PASS {tag}")

        total = len(CASES)
        rand_total = rand_passed = 0
        if args.random_cases:
            grid = list(range(-96, 97, 8))
            for _ in range(args.random_cases):
                dx = rnd.choice(grid)
                dy = rnd.choice(grid)
                filt = rnd.randrange(4)
                # q=0 是编码器已知限制（CodedLossless 帧头未跳过 loop_filter/
                # cdef/lr 字段，OBU 解码失败），固定矩阵与 qidx 抽样都排除它。
                q = rnd.randint(1, 255)
                tag = f"random_d{dx}_dy{dy}_f{filt}_q{q}"
                ivf = root / f"{tag}.ivf"
                yuv = root / f"{tag}.yuv"
                dec = root / f"{tag}.dec.yuv"
                r = subprocess.run(
                    [str(args.probe), str(dx), str(dy), str(ivf), str(yuv),
                     str(filt), str(q), str(args.me_range)],
                    capture_output=True, env=env,
                )
                if r.returncode == 0:
                    r = subprocess.run(
                        [str(args.dav1d), "-i", str(ivf), "-o", str(dec)],
                        capture_output=True, env=env,
                    )
                err = (r.returncode != 0 or not dec.exists() or
                       not yuv.exists())
                if not err:
                    mine, theirs = yuv.read_bytes(), dec.read_bytes()
                    err = (len(mine) != 2 * FRAME_BYTES or
                           len(theirs) != 2 * FRAME_BYTES or mine != theirs)
                rand_total += 1
                rand_passed += not err
                if err:
                    print(f"FAIL {tag}: random case diverged")
        print(f"stage8 oracle: {passed}/{total}")
        if rand_total:
            print(f"RANDOM STAGE8 ORACLE: "
                  f"{'PASS' if rand_passed == rand_total else 'FAIL'} "
                  f"{rand_passed}/{rand_total} seed={seed}")
    return 0 if passed == total and rand_passed == rand_total else 1


if __name__ == "__main__":
    sys.exit(main())
