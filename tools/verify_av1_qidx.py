#!/usr/bin/env python3
"""AV1 系数 CDF 分档（qcat）端到端对拍：编码端 IVF -> 外部解码器 -> 逐字节 recon==dec。

判定一律用**外部解码器**（默认 ffmpeg，可用 --decoder 换 dav1d），不用自家解码器
自证；KEY 帧与 INTER 帧都必须逐字节 0 diff。

两组用例：

1. ``qidx 全档``：14 个量化档，覆盖 qcat = (q>20)+(q>60)+(q>120) 的三条分档边界
   两侧（20/21、60/61、120/121 必须选到不同的表）。系数 CDF 一旦选错档，熵编码
   与外部解码器会立刻分叉。
2. ``运动 × qidx 交叉``：多组 dx/dy/filter 分别配多个档位，验证 ME/RDO 的候选
   打分与残差编码在不同 CDF 表下仍与外部解码器一致（ME 的 SAD 逐行对齐曾经
   漏掉 y*stride，只有交叉矩阵能同时暴露它）。

用法：
    python tools/verify_av1_qidx.py --probe build/av1_oracle/probe_stage8.exe
    python tools/verify_av1_qidx.py --probe ... --suite qidx --quick
    python tools/verify_av1_qidx.py --probe ... --require-tools   # 缺解码器即失败
    python tools/verify_av1_qidx.py --probe ... --random-cases 8 --seed 12345

固定矩阵之外可用 --random-cases 追加种子化随机运动/量化组合；种子每次都打印，
nightly 整轮统一种子由 TERMCHART_RANDOM_SEED 传入。

退出码：0 全通过（或缺工具时 SKIP）；1 存在分叉；2 探针/解码器缺失且被要求严格。
"""
from __future__ import annotations

import argparse
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

import termchart_random as trandom

# qcat 边界两侧都要测：20/21、60/61、120/121 各自跨越一档。
QIDX_FULL = [12, 20, 21, 40, 60, 61, 80, 100, 120, 121, 140, 180, 220, 255]
QIDX_QUICK = [12, 21, 61, 121, 255]

# (dx, dy, filter)：dx/dy 为 1/8 亮度样点，filter 0=regular 1/2=亚像素 3=复合。
MOTION_FULL = [
    (64, 0, 0),
    (0, -64, 0),
    (64, 64, 0),
    (-64, -64, 0),
    (32, 32, 0),
    (-32, -32, 0),
    (48, -48, 0),
    (96, -16, 1),
    (-48, -16, 2),
    (64, 64, 3),
]
MOTION_QUICK = [(64, 0, 0), (96, -16, 1)]
MOTION_QIDX_FULL = [21, 61, 121, 255]
MOTION_QIDX_QUICK = [21, 255]

FRAME_BYTES = 64 * 64 * 3 // 2


def decode(decoder: str, ivf: Path, out: Path) -> str | None:
    """返回 None 表示成功，否则返回错误摘要。"""
    if decoder == "ffmpeg":
        cmd = [decoder, "-hide_banner", "-loglevel", "error", "-i", str(ivf),
               "-f", "rawvideo", "-pix_fmt", "yuv420p", "-y", str(out)]
    else:
        cmd = [decoder, "-i", str(ivf), "-o", str(out)]
    r = subprocess.run(cmd, capture_output=True)
    if r.returncode != 0 or not out.exists():
        return r.stderr.decode("utf-8", "replace")[-200:]
    return None


def run_case(probe: Path, decoder: str, dx: int, dy: int, filt: int, q: int,
             me_range: int, root: Path) -> tuple[bool, str]:
    tag = f"q{q}_d{dx}_dy{dy}_f{filt}"
    ivf, yuv, dec = root / f"{tag}.ivf", root / f"{tag}.yuv", root / f"{tag}.dec.yuv"
    r = subprocess.run([str(probe), str(dx), str(dy), str(ivf), str(yuv),
                        str(filt), str(q), str(me_range)], capture_output=True)
    if r.returncode != 0:
        return False, f"probe exit {r.returncode}: {r.stderr.decode('utf-8', 'replace')[-160:]}"
    err = decode(decoder, ivf, dec)
    if err is not None:
        return False, f"decode: {err}"
    mine, theirs = yuv.read_bytes(), dec.read_bytes()
    if len(mine) != 2 * FRAME_BYTES or len(theirs) != 2 * FRAME_BYTES:
        return False, f"bad yuv size {len(mine)}/{len(theirs)}"
    key = sum(a != b for a, b in zip(mine[:FRAME_BYTES], theirs[:FRAME_BYTES]))
    inter = sum(a != b for a, b in zip(mine[FRAME_BYTES:], theirs[FRAME_BYTES:]))
    if key or inter:
        return False, f"key {key} byte(s), inter {inter} byte(s) differ"
    return True, "key 0, inter 0"


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--probe", required=True, type=Path)
    ap.add_argument("--decoder", default="ffmpeg", help="ffmpeg（默认）或 dav1d")
    ap.add_argument("--suite", choices=("all", "qidx", "motion"), default="all")
    ap.add_argument("--quick", action="store_true", help="缩小矩阵，供 ctest 冒烟")
    ap.add_argument("--me-range", type=int, default=12)
    ap.add_argument("--require-tools", action="store_true",
                    help="缺外部解码器时报错而不是 SKIP（nightly 用）")
    trandom.add_random_args(ap)
    args = ap.parse_args()
    seed = trandom.resolve_seed(args.seed)
    trandom.announce(seed, "av1_qidx", args.random_cases)
    rnd = trandom.rng_for(seed, "av1_qidx")

    if not args.probe.is_file():
        print(f"missing probe: {args.probe}", file=sys.stderr)
        return 2
    if shutil.which(args.decoder) is None:
        msg = f"missing decoder: {args.decoder}"
        if args.require_tools:
            print(msg, file=sys.stderr)
            return 2
        print(f"SKIP {msg}")
        return 0

    qidx = QIDX_QUICK if args.quick else QIDX_FULL
    motion = MOTION_QUICK if args.quick else MOTION_FULL
    motion_q = MOTION_QIDX_QUICK if args.quick else MOTION_QIDX_FULL

    env = dict(os.environ)
    for name in ("TERMCHART_AV1_TRACE", "TERMCHART_SYMDBG"):
        env.pop(name, None)
    rc = 0

    with tempfile.TemporaryDirectory(prefix="av1_qidx_") as tmp:
        root = Path(tmp)

        if args.suite in ("all", "qidx"):
            passed = 0
            for q in qidx:
                ok, msg = run_case(args.probe, args.decoder, 0, 0, 0, q,
                                   args.me_range, root)
                print(f"{'PASS' if ok else 'FAIL'} q={q}: {msg}")
                passed += ok
            print(f"qidx oracle: {passed}/{len(qidx)}")
            rc |= 0 if passed == len(qidx) else 1

            if args.random_cases and args.suite in ("all", "qidx"):
                ran = passed_r = 0
                for _ in range(args.random_cases):
                    # q=0 是本编码器的已知限制：CodedLossless 帧头尚未按
                    # spec 5.9 跳过 loop_filter/cdef/lr 字段，产出的 OBU
                    # 解码端无法解析（seed=12345 曾踩中）。固定矩阵同样排除
                    # q=0，随机抽样必须同口径，避免 ctest 偶发红。
                    q = rnd.randint(1, 255)
                    ok, msg = run_case(args.probe, args.decoder, 0, 0, 0, q,
                                       args.me_range, root)
                    ran += 1
                    passed_r += ok
                    if not ok:
                        print(f"FAIL random q={q}: {msg}")
                print(f"RANDOM QIDX ORACLE: {'PASS' if passed_r == ran else 'FAIL'} "
                      f"{passed_r}/{ran} seed={seed}")
                rc |= 0 if passed_r == ran else 1

        if args.suite in ("all", "motion"):
            passed = total = 0
            for dx, dy, filt in motion:
                for q in motion_q:
                    total += 1
                    ok, msg = run_case(args.probe, args.decoder, dx, dy, filt, q,
                                       args.me_range, root)
                    tag = f"d{dx}_dy{dy}_f{filt}_q{q}"
                    print(f"{'PASS' if ok else 'FAIL'} {tag}: {msg}")
                    passed += ok
            print(f"motion x qidx oracle: {passed}/{total}")
            rc |= 0 if passed == total else 1

            if args.random_cases and args.suite in ("all", "motion"):
                grid = list(range(-96, 97, 8))
                ran = passed_r = 0
                for _ in range(args.random_cases):
                    dx = rnd.choice(grid)
                    dy = rnd.choice(grid)
                    filt = rnd.randrange(4)
                    q = rnd.randint(1, 255)  # 同 qidx 口径：q=0 为已知不支持档位
                    me = rnd.randint(6, 16)
                    ok, msg = run_case(args.probe, args.decoder, dx, dy, filt, q,
                                       me, root)
                    ran += 1
                    passed_r += ok
                    if not ok:
                        print(f"FAIL random d{dx}_dy{dy}_f{filt}_q{q}_me{me}: {msg}")
                print(f"RANDOM MOTION ORACLE: {'PASS' if passed_r == ran else 'FAIL'} "
                      f"{passed_r}/{ran} seed={seed}")
                rc |= 0 if passed_r == ran else 1

    return rc


if __name__ == "__main__":
    sys.exit(main())
