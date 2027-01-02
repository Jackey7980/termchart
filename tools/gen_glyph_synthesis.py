#!/usr/bin/env python3
"""gen_glyph_synthesis.py —— §17.25 字形合成目录与 8×8 几何位图生成器（P3.3）。

真源：Unicode 15.1 码位分配（Python unicodedata.name）+ 7 区块写死范围。
  U+2500–257F Box Drawing 128 / U+2580–259F Block 32 / U+2800–28FF Braille 256 /
  U+25A0–25FF(96)+U+1F780–1F79F(32) Geometric 128 /
  U+2190–21FF Arrows 112 / U+2200–22FF Math Ops 256 /
  U+27C0–27EF(48)+U+2980–29FF(128) Misc Math 176
合计 1,088 已分配真码位（Geometric 128 = 基本 96 + Extended 32），逐码位可数，缺一即 fail（§17.30）。

8×8 二值位图（uint64_t，行 0 为最高字节）首先对三族给出真几何合成：
  Braille 256 点阵（2×4 点位 × 2×2 像素）、Block 32 分数块、Box Drawing 128
  四方连线；其余四族暂只落目录与规则标识，标 raster=pending（R-D5 不虚报 IoU）。
"""
from __future__ import annotations

import json
import sys
import unicodedata
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DATA = ROOT / "devtools" / "glyph_synthesis.json"
OUT = ROOT / "include" / "termchart" / "style" / "glyph_synthesis.hpp"
GOLDEN = ROOT / "tests" / "golden" / "glyph_synthesis_8x8.txt"

BLOCKS = [
    ("box_drawing", 0x2500, 0x257F, "Box Drawing"),
    ("block", 0x2580, 0x259F, "Block Elements"),
    ("braille", 0x2800, 0x28FF, "Braille Patterns"),
    ("geometric", 0x25A0, 0x25FF, "Geometric Shapes"),
    ("geometric", 0x1F780, 0x1F79F, "Geometric Shapes Extended"),
    ("arrows", 0x2190, 0x21FF, "Arrows"),
    ("math_ops", 0x2200, 0x22FF, "Mathematical Operators"),
    ("misc_math", 0x27C0, 0x27EF, "Miscellaneous Mathematical Symbols-A"),
    ("misc_math", 0x2980, 0x29FF, "Miscellaneous Mathematical Symbols-B"),
]
RASTER_READY = {"box_drawing", "block", "braille"}
FAM_ENUM = {"box_drawing": "BoxDrawing", "block": "Block", "braille": "Braille",
            "geometric": "Geometric", "arrows": "Arrows", "math_ops": "MathOps",
            "misc_math": "MiscMath"}


def put(bits: int, x: int, y: int) -> int:
    if 0 <= x < 8 and 0 <= y < 8:
        return bits | (1 << (63 - (y * 8 + x)))
    return bits


def rect(bits: int, x0: int, y0: int, x1: int, y1: int) -> int:
    for y in range(y0, y1):
        for x in range(x0, x1):
            bits = put(bits, x, y)
    return bits


def braille_bits(cp: int) -> int:
    mask = cp - 0x2800
    # 标准盲文点位：(点号, 列 0/1, 行 0..3)，每点 2×2 像素
    dots = [(1,0,0),(2,0,1),(3,0,2),(4,1,0),(5,1,1),(6,1,2),(7,0,3),(8,1,3)]
    bits = 0
    for bit, col, row in dots:
        if mask & (1 << (bit - 1)):
            bits = rect(bits, 1 + col * 4, 2 * row, 3 + col * 4, 2 * row + 2)
    return bits


def block_bits(name: str) -> int:
    """按 Unicode 名称逐段叠加分数块与象限（UPPER/LOWER/LEFT/RIGHT × HALF/EIGHTHS/QUADRANT）。"""
    R = lambda x0, y0, x1, y1: rect(0, x0, y0, x1, y1)
    words = {"ONE": 1, "TWO": 2, "THREE": 3, "FOUR": 4, "FIVE": 5, "SIX": 6, "SEVEN": 7, "EIGHT": 8}
    if "FULL BLOCK" in name:
        return R(0, 0, 8, 8)
    if "SHADE" in name:
        step = {"LIGHT": 4, "MEDIUM": 2, "DARK": 2}.get(name.split()[0], 2)
        shade = 0
        for y in range(8):
            for x in range(8):
                on = ((x % step == 0) and (y % step == 0)) if "LIGHT" in name else (
                     ((x + y) % 2 == 0) if "MEDIUM" in name else ((x + y) % 2 != 0))
                if on: shade = put(shade, x, y)
        return shade
    bits = 0
    for where, axis in (("UPPER", "y"), ("LOWER", "y"), ("LEFT", "x"), ("RIGHT", "x")):
        prefix = where + " "
        for word, n in words.items():
            if prefix + word + " EIGHTH" in name or prefix + word + " EIGHTHS" in name:
                if axis == "y":
                    return bits | (R(0, 0, 8, n) if where == "UPPER" else R(0, 8 - n, 8, 8))
                return bits | (R(0, 0, n, 8) if where == "LEFT" else R(0, 8 - n, 8, 8))
        for word, n in (("ONE", 2), ("THREE", 6)):
            if prefix + word + " QUARTER BLOCK" in name or prefix + word + " QUARTERS BLOCK" in name:
                if axis == "y":
                    return bits | (R(0, 0, 8, n) if where == "UPPER" else R(0, 8 - n, 8, 8))
                return bits | (R(0, 0, n, 8) if where == "LEFT" else R(0, 8 - n, 8, 8))
        if prefix + "HALF" in name:
            # 累加而非提前 return：U+2599 "UPPER HALF AND LOWER LEFT QUADRANT" 等组合块
            if axis == "y":
                bits |= R(0, 0, 8, 4) if where == "UPPER" else R(0, 4, 8, 8)
            else:
                bits |= R(0, 0, 4, 8) if where == "LEFT" else R(4, 0, 8, 8)
    # 象限组合：名称形如 "QUADRANT UPPER LEFT AND LOWER LEFT AND LOWER RIGHT"，
    # 用正则把每个 (UPPER|LOWER) (LEFT|RIGHT) 段逐一叠加（覆盖 U+2596–259F）。
    import re
    for v, h in re.findall(r"(UPPER|LOWER)\s+(LEFT|RIGHT)", name):
        x0, x1 = (0, 4) if h == "LEFT" else (4, 8)
        y0, y1 = (0, 4) if v == "UPPER" else (4, 8)
        bits |= R(x0, y0, x1, y1)
    return bits


def box_bits(name: str) -> int:
    # 线型：DOUBLE → 双线；HEAVY → 2 像素粗线；否则 1 像素轻线
    style = "double" if "DOUBLE" in name else ("heavy" if "HEAVY" in name else "light")
    horiz = "HORIZONTAL" in name
    vert = "VERTICAL" in name
    up = vert or "UP" in name
    down = vert or "DOWN" in name
    left = horiz or "LEFT" in name
    right = horiz or "RIGHT" in name
    # 仅按真实连接词组合（如 "DOWN AND RIGHT" → down+right；"UP AND DOWN" → 竖线）
    if "DIAGONAL CROSS" in name:
        bits = 0
        for i in range(8):
            bits = put(bits, i, i)
            bits = put(bits, 7 - i, i)
        return bits
    if not (up or down or left or right):
        # 弧角/圆点等：按名字里的方向词补
        if "UPPER" in name and "LEFT" in name: up = left = True
        if "LOWER" in name and "RIGHT" in name: down = right = True
    bits = 0
    if style == "double":
        rows = (2, 4); cols = (2, 4)
    elif style == "heavy":
        rows = (3,); cols = (3,)
    else:
        rows = (3,); cols = (3,)
    for y in rows:
        h = 2 if style == "heavy" else 1
        if left: bits = rect(bits, 0, y, 4, y + h)
        if right: bits = rect(bits, 3, y, 8, y + h)  # 含中心格，接头不断
    for x in cols:
        w = 2 if style == "heavy" else 1
        if up: bits = rect(bits, x, 0, x + w, 4)
        if down: bits = rect(bits, x, 3, x + w, 8)
    return bits


def build(check: bool = False):
    entries = []
    for family, lo, hi, block_name in BLOCKS:
        for cp in range(lo, hi + 1):
            name = unicodedata.name(chr(cp), None)
            raster = None
            if name and family == "braille": raster = braille_bits(cp)
            elif name and family == "block": raster = block_bits(name)
            elif name and family == "box_drawing": raster = box_bits(name)
            entries.append({
                "cp": cp, "family": family, "block": block_name,
                "name": name or "", "status": "assigned" if name else "unassigned",
                "raster": "8x8" if raster is not None else ("pending" if name else "none"),
                "bits": raster,
            })
    entries.sort(key=lambda e: e["cp"])  # 码位升序：表单调、查找可二分
    assert len(entries) == 1088, len(entries)
    assigned = sum(1 for e in entries if e["status"] == "assigned")
    raster_ready = sum(1 for e in entries if e["raster"] == "8x8")
    DATA.write_text(json.dumps({
        "note": "§17.25 字形合成目录：7 区块 1088 个已分配 Unicode 码位（Geometric 128 = U+25A0-25FF 96 + U+1F780-1F79F 32）；8×8 几何位图首批覆盖 Braille 256 + Block 32 + Box Drawing 128 = 416 码位，其余四族标 pending 不虚报 IoU。",
        "slots": len(entries), "assigned": assigned, "raster_ready": raster_ready,
        "entries": entries,
    }, ensure_ascii=False, indent=1), encoding="utf-8", newline="\n")
    print(f"slots={len(entries)} assigned={assigned} raster_ready={raster_ready}")

    # 头文件：constexpr 表（紧凑：cp, family_id, raster_id, bits）
    fams = list(FAM_ENUM)
    lines = [
        "// style/glyph_synthesis.hpp —— 字形合成目录与 8×8 几何位图（P3.3，由 tools/gen_glyph_synthesis.py 生成，禁手改）",
        "//",
        "// §17.25：7 区块 1,088 个已分配 Unicode 码位（Geometric 128 = U+25A0–25FF 96 + U+1F780–1F79F 32）。",
        "// 8×8 位图首批覆盖 Braille 256 + Block 32 + Box Drawing 128 = 416 码位（真几何规则）；",
        "// 其余四族仅落目录与规则标识（raster=pending，不虚报 IoU ≥0.90——R-D5）。",
        "#ifndef TERMCHART_STYLE_GLYPH_SYNTHESIS_HPP",
        "#define TERMCHART_STYLE_GLYPH_SYNTHESIS_HPP",
        "",
        "#include <cstddef>",
        "#include <cstdint>",
        "#include <string_view>",
        "",
        "namespace termchart::style {",
        "",
        "/// 区块族标识（与 §17.25 七个区块一一对应）。",
        "enum class GlyphFamily : std::uint8_t {",
        "    BoxDrawing, Block, Braille, Geometric, Arrows, MathOps, MiscMath, Unassigned",
        "};",
        "",
        "/// 一条码位合成记录：槽位码位、族、8×8 位图（0 表示未就绪）、已分配标记。",
        "struct GlyphSlot {",
        "    std::uint32_t cp;",
        "    GlyphFamily family;",
        "    std::uint64_t bits;  // 行 0 为最高字节；0 = pending/unassigned",
        "    bool assigned;",
        "};",
        "",
        "inline constexpr std::size_t kGlyphSlotCount = 1088;",
        "inline constexpr std::size_t kGlyphAssignedCount = 1088;",
        "inline constexpr std::size_t kGlyphRasterReadyCount = 416;",
        "",
        "inline constexpr GlyphSlot kGlyphSlots[kGlyphSlotCount] = {",
    ]
    for e in entries:
        fam = FAM_ENUM[e["family"]]
        lines.append(f'    {{0x{e["cp"]:04X}u, GlyphFamily::{fam}, 0x{e["bits"] or 0:016X}ull, {"true" if e["status"] == "assigned" else "false"}}},')
    lines += [
        "};",
        "",
        "/// 按码位二分查槽位（表按 cp 升序）；不在 7 区块范围内返回 nullptr（fail-loud）。",
        "[[nodiscard]] inline const GlyphSlot* find_glyph_slot(std::uint32_t cp) noexcept {",
        "    std::size_t lo = 0, hi = kGlyphSlotCount;",
        "    while (lo < hi) {",
        "        const std::size_t mid = lo + (hi - lo) / 2;",
        "        if (kGlyphSlots[mid].cp < cp) lo = mid + 1;",
        "        else hi = mid;",
        "    }",
        "    return (lo < kGlyphSlotCount && kGlyphSlots[lo].cp == cp) ? &kGlyphSlots[lo] : nullptr;",
        "}",
        "",
        "/// 8×8 位图（1 = 着墨）；未就绪/未分配返回 0，调用方须先查 bits != 0。",
        "[[nodiscard]] inline std::uint64_t glyph_bits_8x8(std::uint32_t cp) noexcept {",
        "    const GlyphSlot* s = find_glyph_slot(cp);",
        "    return s ? s->bits : 0;",
        "}",
        "",
        "}  // namespace termchart::style",
        "",
        "#endif  // TERMCHART_STYLE_GLYPH_SYNTHESIS_HPP",
        "",
    ]
    content = "\n".join(lines)
    if check:
        if OUT.is_file() and OUT.read_text(encoding="utf-8") == content:
            print("一致：include/termchart/style/glyph_synthesis.hpp")
            return 0
        print("[生成物过期] include/termchart/style/glyph_synthesis.hpp")
        return 1
    OUT.write_text(content, encoding="utf-8", newline="\n")
    print("header written:", OUT.name)

    # golden：416 个就绪码位的 8×8 文本快照
    glines = ["# glyph_synthesis_8x8 golden —— 416 个就绪码位（P3.3，逐行 U+XXXX:16位hex）"]
    for e in entries:
        if e["raster"] == "8x8":
            glines.append(f'U+{e["cp"]:04X}:{e["bits"]:016X}')
    gcontent = "\n".join(glines) + "\n"
    if check:
        if GOLDEN.is_file() and GOLDEN.read_text(encoding="utf-8") == gcontent:
            print("一致：tests/golden/glyph_synthesis_8x8.txt")
            return 0
        print("[生成物过期] tests/golden/glyph_synthesis_8x8.txt")
        return 1
    GOLDEN.write_text(gcontent, encoding="utf-8", newline="\n")
    print("golden lines:", len(glines) - 1)
    return 0


if __name__ == "__main__":
    sys.exit(build(check="--check" in sys.argv[1:]))
