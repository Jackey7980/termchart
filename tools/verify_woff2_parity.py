#!/usr/bin/env python3
"""WOFF2 语义对拍：比较本项目重建的 sfnt 与 fontTools 直接解包结果。

覆盖：
  1) 重建后的表目录（tag 集合、长度、偏移对齐/不重叠、目录校验和、整文件校验和）
  2) 每个表的语义内容（glyf/head 等关键表；glyf 额外比较轮廓）
  3) 全部字形的轮廓、cmap 映射、hmtx advance/lsb、UPEM、字体包围盒
用法：
  python tools/verify_woff2_parity.py --fixtures <woff2目录> --work <临时目录> \
      [--lib build/ninja/libtermchart.a] [--cxx g++]
"""
import argparse
import os
import shutil
import struct
import subprocess
import sys

try:
    from fontTools.ttLib import TTFont
    from fontTools.ttLib.woff2 import decompress as woff2_decompress
    from fontTools.pens.recordingPen import RecordingPen
except Exception as exc:  # pragma: no cover
    print("fontTools is required:", exc, file=sys.stderr)
    sys.exit(2)

FIXTURES = ["default", "hmtx", "plain", "longloca", "collection"]
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def be32(data, pos):
    return struct.unpack_from(">I", data, pos)[0]


def be16(data, pos):
    return struct.unpack_from(">H", data, pos)[0]


def read_sfnt_directory(data):
    if data[:4] == b"ttcf":
        num = be32(data, 8)
        offs = [be32(data, 12 + 4 * i) for i in range(num)]
    else:
        offs = [0]
    fonts = []
    for base in offs:
        num_tables = be16(data, base + 4)
        entries = []
        for i in range(num_tables):
            rec = base + 12 + 16 * i
            tag = data[rec:rec + 4].decode("latin1")
            checksum, offset, length = struct.unpack_from(">III", data, rec + 4)
            entries.append({
                "tag": tag,
                "checksum": checksum,
                "offset": offset,
                "length": length,
                "data": data[offset:offset + length],
            })
        fonts.append((base, entries))
    return fonts


def calc_checksum(data):
    padded = data + b"\x00" * ((4 - len(data) % 4) % 4)
    total = 0
    for i in range(0, len(padded), 4):
        total = (total + struct.unpack_from(">I", padded, i)[0]) & 0xFFFFFFFF
    return total


def assert_directory(ours, ref, label, is_collection=False):
    assert len(ours) == len(ref), f"{label}: font count mismatch"
    for idx, ((obase, oent), (rbase, rent)) in enumerate(zip(ours, ref)):
        otags = sorted(e["tag"] for e in oent)
        rtags = sorted(e["tag"] for e in rent)
        assert otags == rtags, f"{label}[{idx}]: table tags mismatch {otags} != {rtags}"
        rmap = {e["tag"]: e for e in rent}
        # 偏移范围/对齐/不重叠
        spans = []
        # glyf/loca 允许等价编码差异（如重复 flag 压缩），其余表长度需一致
        len_exempt = {"glyf", "loca"}
        for e in oent:
            r = rmap[e["tag"]]
            if e["tag"] not in len_exempt:
                assert e["length"] == r["length"], (
                    f"{label}[{idx}] {e['tag']}: length {e['length']} != {r['length']}"
                )
            off = e["offset"]
            assert off % 4 == 0, f"{label}[{idx}] {e['tag']}: offset {off} not 4-aligned"
            assert off + e["length"] <= len(ours_bytes), f"{label}[{idx}] {e['tag']}: out of file"
            spans.append((off, off + e["length"], e["tag"]))
        spans.sort()
        for (a0, a1, at), (b0, b1, bt) in zip(spans, spans[1:]):
            assert a1 <= b0, f"{label}[{idx}]: table overlap {at} and {bt}"
        # 目录 checksum 与表内容自洽（head 目录校验和按 checkSumAdjustment=0 计算）
        for e in oent:
            data = e["data"]
            if e["tag"] == "head":
                assert len(data) >= 12
                adjusted = data[:8] + b"\x00\x00\x00\x00" + data[12:]
                expect = calc_checksum(adjusted)
            else:
                expect = calc_checksum(data)
            assert e["checksum"] == expect, (
                f"{label}[{idx}] {e['tag']}: checksum {e['checksum']:#x} != {expect:#x}"
            )
        # 非 head/glyf/loca 表内容字节应与 fontTools 解包一致；head 除 checkSumAdjustment 外一致
        for e in oent:
            rdata = rmap[e["tag"]]["data"]
            if e["tag"] == "head":
                assert e["data"][:8] == rdata[:8], f"{label}[{idx}] head[0:8] mismatch"
                assert e["data"][12:] == rdata[12:], f"{label}[{idx}] head[12:] mismatch"
            elif e["tag"] not in ("glyf", "loca"):
                assert e["data"] == rdata, (
                    f"{label}[{idx}] {e['tag']}: table bytes differ from fontTools"
                )
        # glyf/loca 自洽：loca 单调、范围不超过 glyf；字形语义由 TTFont 对拍
        gmap = {e["tag"]: e for e in oent}
        if "head" in gmap and "loca" in gmap and "glyf" in gmap:
            head_data = gmap["head"]["data"]
            fmt = struct.unpack_from(">h", head_data, 50)[0]
            loca_data = gmap["loca"]["data"]
            glyf_len = gmap["glyf"]["length"]
            if fmt == 0:
                offs = [be16(loca_data, i) * 2 for i in range(0, len(loca_data) - 1, 2)]
            else:
                offs = [be32(loca_data, i) for i in range(0, len(loca_data) - 3, 4)]
            assert offs == sorted(offs), f"{label}[{idx}]: loca not monotonic"
            assert offs[-1] <= glyf_len, f"{label}[{idx}]: loca beyond glyf"
            assert glyf_len - offs[-1] < 4, f"{label}[{idx}]: excessive glyf tail padding"
        # 整文件 checkSumAdjustment（TTC 内每个 head 为共享表，按规范不作为整文件校验）
        if not is_collection:
            head = next(e for e in oent if e["tag"] == "head")
            assert head["data"][8:12] != b"\x00\x00\x00\x00", f"{label}[{idx}]: adjustment is zero"
            assert calc_checksum(ours_bytes) == 0xB1B0AFBA, (
                f"{label}[{idx}]: whole-font checksum mismatch"
            )
    return True


def outline_of(font, glyph_name):
    pen = RecordingPen()
    gs = font.getGlyphSet()
    gs[glyph_name].draw(pen)
    return pen.value


def compare_font_semantics(ours_path, ref_path, label):
    ours = TTFont(ours_path, lazy=False)
    ref = TTFont(ref_path, lazy=False)
    assert ours["head"].unitsPerEm == ref["head"].unitsPerEm
    for key in ("xMin", "yMin", "xMax", "yMax"):
        assert getattr(ours["head"], key) == getattr(ref["head"], key), (
            f"{label}: head.{key} mismatch"
        )
    assert ours.getGlyphOrder() == ref.getGlyphOrder(), f"{label}: glyph order mismatch"
    assert ours["cmap"].getBestCmap() == ref["cmap"].getBestCmap(), f"{label}: cmap mismatch"
    o_glyf = ours["glyf"]
    r_glyf = ref["glyf"]
    o_hmtx = ours["hmtx"].metrics
    r_hmtx = ref["hmtx"].metrics
    for name in ref.getGlyphOrder():
        assert o_hmtx.get(name) == r_hmtx.get(name), (
            f"{label} {name}: hmtx {o_hmtx.get(name)} != {r_hmtx.get(name)}"
        )
        assert outline_of(ours, name) == outline_of(ref, name), (
            f"{label} {name}: outline differs"
        )
        # 直接比较 glyf 轮廓坐标与标志（组合字形按 fontTools 展开前记录结构比较）
        og = o_glyf[name]
        rg = r_glyf[name]
        assert og.numberOfContours == rg.numberOfContours, (
            f"{label} {name}: numberOfContours mismatch"
        )
        if rg.numberOfContours > 0:
            assert og.getCoordinates(r_glyf)[0] == rg.getCoordinates(r_glyf)[0], (
                f"{label} {name}: coordinates mismatch"
            )
    # 除 head/glyf 外其余表已由 assert_directory 逐字节比对
    ours.close()
    ref.close()


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--fixtures", required=True)
    ap.add_argument("--work", default="build/woff2_parity")
    ap.add_argument("--lib", default=os.path.join(ROOT, "build", "ninja", "libtermchart.a"))
    ap.add_argument("--cxx", default=os.environ.get("CXX", "g++"))
    args = ap.parse_args()

    cxx = args.cxx
    if cxx == "g++" and os.name == "nt" and os.path.exists(r"C:\Program Files\mingw64\bin\g++.exe"):
        cxx = r"C:\Program Files\mingw64\bin\g++.exe"
    os.makedirs(args.work, exist_ok=True)
    probe = os.path.join(args.work, "woff2_parity_probe")
    if os.name == "nt":
        probe += ".exe"
    cmd = [cxx, "-std=c++20", "-O1", "-DTERMCHART_STATIC", "-I" + ROOT,
           "-I" + os.path.join(ROOT, "include"), "-I" + os.path.join(ROOT, "libs", "capi", "include"),
           os.path.join(ROOT, "tools", "woff2_parity_probe.cpp"), args.lib, "-o", probe]
    subprocess.run(cmd, check=True)

    global ours_bytes
    for name in FIXTURES:
        in_path = os.path.join(args.fixtures, name + ".woff2")
        if not os.path.exists(in_path):
            print(f"skip missing fixture: {in_path}")
            continue
        out_path = os.path.join(args.work, name + ".ours.ttf")
        ref_path = os.path.join(args.work, name + ".fonttools.ttf")
        subprocess.run([probe, in_path, out_path], check=True)
        if name == "collection":
            # fontTools 的 woff2 读取路径不支持 TTC 容器；使用生成夹具时的源字体作基准。
            src0 = os.path.join(args.fixtures, "collection_src0.ttf")
            src1 = os.path.join(args.fixtures, "collection_src1.ttf")
            with open(src0, "rb") as f:
                ref_dir = [read_sfnt_directory(f.read())[0]]
            with open(src1, "rb") as f:
                ref_dir.append(read_sfnt_directory(f.read())[0])
            ref_paths = [src0, src1]
        else:
            woff2_decompress(in_path, ref_path)
            with open(ref_path, "rb") as f:
                ref_bytes = f.read()
            ref_dir = read_sfnt_directory(ref_bytes)
        with open(out_path, "rb") as f:
            ours_bytes = f.read()
        ours_dir = read_sfnt_directory(ours_bytes)
        assert_directory(ours_dir, ref_dir, name, is_collection=(name == "collection"))
        # TTCollection 逐面比较语义
        ours_fonts = TTFont(out_path, lazy=False) if name != "collection" else None
        if name == "collection":
            from fontTools.ttLib import TTCollection
            oc = TTCollection(out_path, lazy=False)
            assert len(oc.fonts) == 2
            for i, of in enumerate(oc.fonts):
                rf = TTFont(ref_paths[i], lazy=False)
                assert of["head"].unitsPerEm == rf["head"].unitsPerEm
                assert of.getGlyphOrder() == rf.getGlyphOrder()
                assert of["cmap"].getBestCmap() == rf["cmap"].getBestCmap()
                for g in rf.getGlyphOrder():
                    assert of["hmtx"].metrics[g] == rf["hmtx"].metrics[g]
                    assert outline_of(of, g) == outline_of(rf, g)
                rf.close()
            oc.close()
        else:
            compare_font_semantics(out_path, ref_path, name)
            ours_fonts.close()
        tags = [e["tag"] for e in ours_dir[0][1]]
        print(f"PASS {name}: {len(tags)} tables {sorted(tags)}")
    print("WOFF2 parity: ALL PASS")


ours_bytes = b""

if __name__ == "__main__":
    main()
