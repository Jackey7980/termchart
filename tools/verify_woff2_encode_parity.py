#!/usr/bin/env python3
"""WOFF2 编码对拍：本库写出的变换版 WOFF2 用 fontTools 解压并与源 TTF 语义比对。

与 verify_woff2_parity.py（解码方向：fontTools 压缩 → 本库解压）互补：
  1) 源 TTF（fontTools 生成，含重叠简单字形 flag、带指令字形、复合字形、长 loca 大字形）
     经 tools/woff2_encode_probe.cpp 调 to_woff2 写出；
  2) 检查 WOFF2 目录：glyf/loca 均为 transformVersion 0 且 loca.transformLength == 0；
  3) 用 fontTools 的 woff2_decompress 解压（其 glyf/loca/hmtx 重建实现作为独立基准），
     再用 verify_woff2_parity 的目录/语义断言逐表/逐字形比对源 TTF。
用法：
  PYTHONPATH=C:/temp/pydeps python tools/verify_woff2_encode_parity.py \
      --fixtures build/woff2_parity_fixtures --work build/woff2_encode_parity \
      [--lib build/ninja/libtermchart.a] [--cxx g++]
"""
import argparse
import os
import struct
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, "tools"))
import verify_woff2_parity as vwp  # noqa: E402  (复用目录/语义断言)


def read_u128(data, pos):
    val = 0
    for _ in range(5):
        b = data[pos]
        pos += 1
        val = (val << 7) | (b & 0x7F)
        if not (b & 0x80):
            break
    return val, pos


def parse_woff2_dir(data):
    if data[:4] != b"wOF2":
        raise AssertionError("bad WOFF2 signature")
    num_tables = struct.unpack_from(">H", data, 12)[0]
    pos = 48
    entries = []
    for _ in range(num_tables):
        flag = data[pos]
        pos += 1
        idx = flag & 0x3F
        version = flag >> 6
        if idx == 63:
            tag = data[pos:pos + 4].decode("latin1")
            pos += 4
        else:
            tag = vwp.KNOWN_TAGS[idx] if "KNOWN_TAGS" in dir(vwp) else None
            # verify 脚本没有导出 KNOWN_TAGS 时用显式索引（glyf=10/loca=11/hmtx=3）
            if tag is None:
                tag = {10: "glyf", 11: "loca", 3: "hmtx"}.get(idx, f"#{idx}")
        orig_len, pos = read_u128(data, pos)
        entry = {"tag": tag, "version": version, "orig_length": orig_len}
        if tag in ("glyf", "loca") and version == 0:
            tlen, pos = read_u128(data, pos)
            entry["transform_length"] = tlen
        entries.append(entry)
    return entries


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--fixtures", required=True)
    ap.add_argument("--work", default=os.path.join(ROOT, "build", "woff2_encode_parity"))
    ap.add_argument("--lib", default=os.path.join(ROOT, "build", "ninja", "libtermchart.a"))
    ap.add_argument("--cxx", default=os.environ.get("CXX", "g++"))
    args = ap.parse_args()

    cxx = args.cxx
    if cxx == "g++" and os.name == "nt" and os.path.exists(r"C:\Program Files\mingw64\bin\g++.exe"):
        cxx = r"C:\Program Files\mingw64\bin\g++.exe"
    os.makedirs(args.work, exist_ok=True)
    probe = os.path.join(args.work, "woff2_encode_probe")
    if os.name == "nt":
        probe += ".exe"
    cmd = [cxx, "-std=c++20", "-O1", "-DTERMCHART_STATIC", "-I" + ROOT,
           "-I" + os.path.join(ROOT, "include"),
           os.path.join(ROOT, "tools", "woff2_encode_probe.cpp"), args.lib, "-o", probe]
    subprocess.run(cmd, check=True)

    sources = ["default", "longloca"]
    checked = 0
    for name in sources:
        src = os.path.join(args.fixtures, name + ".ttf")
        if not os.path.exists(src):
            print(f"skip missing source: {src}")
            continue
        ours = os.path.join(args.work, name + ".ours.woff2")
        subprocess.run([probe, src, ours], check=True)
        with open(ours, "rb") as f:
            w2 = f.read()
        directory = parse_woff2_dir(w2)
        tags = [e["tag"] for e in directory]
        assert "glyf" in tags and "loca" in tags, f"{name}: missing glyf/loca"
        gi = tags.index("glyf")
        li = tags.index("loca")
        assert li == gi + 1, f"{name}: loca must immediately follow glyf, got {tags}"
        assert directory[gi]["version"] == 0, f"{name}: glyf not transformed"
        assert directory[li]["version"] == 0, f"{name}: loca not transformed"
        assert directory[li]["transform_length"] == 0, f"{name}: loca transformLength != 0"

        ref_ttf = os.path.join(args.work, name + ".decoded.ttf")
        vwp.woff2_decompress(ours, ref_ttf)
        with open(src, "rb") as f:
            src_bytes = f.read()
        with open(ref_ttf, "rb") as f:
            dec_bytes = f.read()
        vwp.ours_bytes = dec_bytes
        vwp.assert_directory(vwp.read_sfnt_directory(dec_bytes),
                             vwp.read_sfnt_directory(src_bytes), "encode:" + name)
        vwp.compare_font_semantics(ref_ttf, src, "encode:" + name)
        print(f"PASS encode {name}: woff2 {len(w2)} bytes, glyf orig={directory[gi]['orig_length']} "
              f"transform={directory[gi]['transform_length']}")
        checked += 1
    if checked == 0:
        print("no fixtures found; run tools/gen_woff2_fixtures.py first", file=sys.stderr)
        sys.exit(2)
    print("WOFF2 encode parity: ALL PASS")


if __name__ == "__main__":
    main()
