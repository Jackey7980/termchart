#!/usr/bin/env python3
"""编码器 golden 码流门禁：固定输入 → 固定输出字节 → SHA-256 对拍。

这是对「手写 H.264/H.265/AV1」宣称的字节级护栏：range coder 的 off-by-one、
CDF 初值、变换归一化系数、CABAC bin 顺序一旦改动，即使新码流仍能被外部解码器
解出来，哈希也会立刻变红。随机码流覆盖面由 nightly 各 verify_* 脚本负责，
这里只锁住少量代表性字节基线（不随运行种子变化）。

用法：
  python tools/verify_codec_bitstreams.py
  python tools/verify_codec_bitstreams.py --update   # 确认变化后重锁基线
退出码：0 全通过；1 有哈希分叉；2 环境不满足。
"""
from __future__ import annotations

import argparse
import glob
import hashlib
import json
import os
import shutil
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
MANIFEST = ROOT / "tests" / "golden" / "codec_bitstreams.json"
AV1_PROBE = ROOT / "build" / "ninja" / "tests" / "av1_stage8_probe.exe"

# id 一旦发布就不再改；改输入请新增 id，避免掩盖旧基线的真实变化。
CASES = [
    {"id": "av1_stage8_q100_dx64", "kind": "av1",
     "args": ["64", "0", "{out}", "{yuv}", "0", "100", "12"]},
    {"id": "av1_stage8_q61_dx-48_f2", "kind": "av1",
     "args": ["-48", "-16", "{out}", "{yuv}", "2", "61", "12"]},
    {"id": "hevc_tu_q26_grad_tu4", "kind": "hevc_tu",
     "args": ["26", "128", "64", "grad", "{out}", "4"]},
    {"id": "hevc_tu_q10_checker_auto", "kind": "hevc_tu",
     "args": ["10", "128", "64", "checker", "{out}", "0"]},
    {"id": "hevc_inter_q26_mixed", "kind": "hevc_inter",
     "args": ["26", "128", "64", "mixed", "{out}", "5", "1"]},
    {"id": "hevc_inter_q10_round", "kind": "hevc_inter",
     "args": ["10", "128", "64", "round", "{out}", "3", "1"]},
]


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


def build_av1_probe(cxx: str, out: Path) -> bool:
    if AV1_PROBE.is_file():
        shutil.copyfile(AV1_PROBE, out)
        return True
    srcs = [str(ROOT / "tools" / "av1_stage8_probe.cpp"),
            str(ROOT / "src" / "media" / "image" / "av1_encode.cpp"),
            str(ROOT / "src" / "media" / "encoder" / "bitstream" / "ep_nal.cpp")]
    srcs += sorted(glob.glob(str(ROOT / "src" / "media" / "encoder" / "av1" / "*" / "*.cpp")))
    lib = ROOT / "build" / "ninja" / "libtermchart.a"
    if not lib.is_file():
        print(f"FAIL: missing {lib}", file=sys.stderr)
        return False
    cmd = [cxx, "-std=c++20", "-O2", "-DTERMCHART_STATIC",
           "-Iinclude", "-Isrc", "-Isrc/media/image", "-o", str(out),
           *srcs, str(lib)]
    r = subprocess.run(cmd, cwd=ROOT, capture_output=True)
    if r.returncode:
        sys.stderr.write(r.stderr.decode(errors="replace")[-2000:])
    return r.returncode == 0


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--update", action="store_true", help="重锁 golden 哈希")
    ap.add_argument("--cxx", default=None)
    args = ap.parse_args()
    cxx = find_cxx(args.cxx)
    if not cxx:
        print("FAIL: C++ compiler not found", file=sys.stderr)
        return 2

    tmp = Path(tempfile.mkdtemp(prefix="termchart_golden_bs_"))
    try:
        probes: dict[str, Path] = {}
        if any(c["kind"] == "av1" for c in CASES):
            p = tmp / ("av1.exe" if os.name == "nt" else "av1")
            if not build_av1_probe(cxx, p):
                return 2
            probes["av1"] = p
        if any(c["kind"] == "hevc_tu" for c in CASES):
            import verify_hevc_tu_sizes as tu
            p = tmp / ("tu.exe" if os.name == "nt" else "tu")
            if not tu.build_probe(cxx, p):
                return 2
            probes["hevc_tu"] = p
        if any(c["kind"] == "hevc_inter" for c in CASES):
            import verify_hevc_inter as inter
            p = tmp / ("inter.exe" if os.name == "nt" else "inter")
            if not inter.build_probe(cxx, p):
                return 2
            probes["hevc_inter"] = p

        old = {}
        if MANIFEST.is_file():
            old = {c["id"]: c for c in json.loads(
                MANIFEST.read_text(encoding="utf-8"))["cases"]}
        fresh = []
        bad = 0
        for case in CASES:
            out = tmp / (case["id"] + ".265")
            yuv = tmp / (case["id"] + ".yuv")
            argv = [str(probes[case["kind"]])] + [
                str(out) if a == "{out}" else str(yuv) if a == "{yuv}" else a
                for a in case["args"]]
            r = subprocess.run(argv, cwd=ROOT, capture_output=True)
            if r.returncode or not out.exists():
                bad += 1
                print(f"FAIL {case['id']}: encode rc={r.returncode} "
                      f"{r.stderr.decode(errors='replace')[-160:]}")
                continue
            data = out.read_bytes()
            digest = hashlib.sha256(data).hexdigest()
            want = old.get(case["id"], {}).get("sha256")
            fresh.append({"id": case["id"], "kind": case["kind"],
                          "args": case["args"], "bytes": len(data),
                          "sha256": digest})
            if args.update:
                print(f"RELOCK {case['id']}: {digest} ({len(data)} B)")
            elif want is None:
                bad += 1
                print(f"FAIL {case['id']}: golden 基线缺失，用 --update 重锁")
            elif want != digest:
                bad += 1
                print(f"FAIL {case['id']}: sha256 {want} -> {digest} "
                      f"({len(data)} B)")
            else:
                print(f"PASS {case['id']}: {digest[:16]} ({len(data)} B)")

        if args.update:
            MANIFEST.parent.mkdir(parents=True, exist_ok=True)
            MANIFEST.write_text(json.dumps(
                {"format": 1, "cases": fresh}, ensure_ascii=False, indent=2) + "\n",
                encoding="utf-8")
            print(f"GOLDEN BITSTREAM ORACLE: RELOCKED {len(fresh)} cases -> {MANIFEST}")
            return 0 if bad == 0 else 1
        print(f"GOLDEN BITSTREAM ORACLE: {'PASS' if not bad else 'FAIL'} "
              f"cases={len(CASES)} bad={bad}")
        return 1 if bad else 0
    finally:
        shutil.rmtree(tmp, ignore_errors=True)


if __name__ == "__main__":
    raise SystemExit(main())
