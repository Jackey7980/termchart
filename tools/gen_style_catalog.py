#!/usr/bin/env python3
"""gen_style_catalog.py —— §5 样式预设目录真源生成器（P3.5）。

从设计正本 §5 的 20 个家族表（A–T）逐条抽取 1,221 条样式预设：
  A81 B60 C80 D90 E120 F90 G80 H80 I60 J60 K50 L50 M50 N40 O40 P40 Q30 R30 S50 T40
输出 devtools/style_catalog.json（全字段真源）+ style/style_catalog.hpp
（constexpr 紧凑表）+ tests/golden/style_catalog.txt（1,221 行逐字节 golden）。
"""
from __future__ import annotations

import collections
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DESIGN = ROOT / "termchart-style-motion-linkage-design-v0.5 (1).md"
DATA = ROOT / "devtools/style_catalog.json"
OUT = ROOT / "include" / "termchart" / "style" / "style_catalog.hpp"
GOLDEN = ROOT / "tests" / "golden" / "style_catalog.txt"

FAMILY_NAMES = {
    "A": "Handdrawn", "B": "Engineering", "C": "Print", "D": "Tools",
    "E": "Terminal", "F": "UI", "G": "Movements", "H": "Eastern",
    "I": "Web", "J": "Media", "K": "DataNews", "L": "GamePixel",
    "M": "Science", "N": "Finance", "O": "IndustrialHUD", "P": "Audio",
    "Q": "Street", "R": "Architecture", "S": "Anime", "T": "Astronomy",
}
EXPECTED = {"A":81,"B":60,"C":80,"D":90,"E":120,"F":90,"G":80,"H":80,
            "I":60,"J":60,"K":50,"L":50,"M":50,"N":40,"O":40,"P":40,
            "Q":30,"R":30,"S":50,"T":40}


def parse_design() -> list[dict]:
    lines = DESIGN.read_text(encoding="utf-8").splitlines()
    start = next(i for i, l in enumerate(lines) if l.startswith("### 5.1"))
    end = next(i for i, l in enumerate(lines) if i > start and l.startswith("### 6."))
    items = []
    current = None
    for l in lines[start:end]:
        mf = re.match(r"^### 5\.\d+ 家族 ([A-T])", l)
        if mf:
            current = mf.group(1)
            continue
        mr = re.match(r"^\|\s*([A-T]\d{2,3})\s*\|(.+)\|$", l)
        if not mr or mr.group(1)[0] != current:
            continue
        cells = [c.strip().strip("`") for c in mr.group(2).split("|")]
        assert len(cells) >= 4, (mr.group(1), cells)
        if len(cells) == 4:  # 部分家族表 5 列（无降序列）
            name, desc, params, fallback, status = cells[0], cells[1], cells[2], "", cells[3]
        else:
            name, desc, params, fallback, status = cells[0], cells[1], cells[2], cells[3], cells[4]
        items.append({"code": mr.group(1), "family": current, "name": name,
                      "desc": desc, "params": params, "fallback": fallback, "status": status})
    return items


def build(check: bool = False) -> int:
    base = parse_design()
    counts = collections.Counter(it["family"] for it in base)
    assert len(base) == 1221, len(base)
    assert dict(counts) == EXPECTED, counts
    assert len({it["code"] for it in base}) == 1221
    payload = {
        "note": "§5 样式预设目录：20 家族 1,221 条（文档真源逐条抽取），按 10 家族每文件 2 族分装。",
        "count": len(base), "families": dict(sorted(counts.items())), "styles": base,
    }
    data_text = json.dumps(payload, ensure_ascii=False, indent=1) + "\n"
    golden_text = "\n".join(f'{it["code"]} {it["name"]} {it["params"]}' for it in base) + "\n"
    lines = [
        "// style/style_catalog.hpp —— §5 样式预设目录（20 家族 1,221 条，由 tools/gen_style_catalog.py 生成，禁手改）",
        "//",
        "// 真源：设计正本 §5 的 A–T 20 张家族表逐条抽取；全字段（说明/降级/状态）见 devtools/style_catalog.json，",
        "// 参数逐条 golden 见 tests/golden/style_catalog.txt。§5 目标表与本目录逐条一致。",
        "#ifndef TERMCHART_STYLE_STYLE_CATALOG_HPP",
        "#define TERMCHART_STYLE_STYLE_CATALOG_HPP",
        "",
        "#include <cstddef>",
        "#include <cstdint>",
        "#include <string_view>",
        "",
        "namespace termchart::style {",
        "",
        "/// 20 个样式家族（A..T，每文件装 2 族）。",
        "enum class StyleFamily : std::uint8_t {",
    ]
    for i, fam in enumerate(FAMILY_NAMES):
        lines.append(f"    {FAMILY_NAMES[fam]} = {i},")
    lines += [
        "};",
        "",
        "/// 一条样式预设：编号、家族、样式名、参数串（ASCII 键值）。",
        "struct StylePreset {",
        "    std::string_view code;",
        "    StyleFamily family;",
        "    std::string_view name;",
        "    std::string_view params;",
        "};",
        "",
        "inline constexpr std::size_t kStylePresetCount = 1221;",
        "",
        "/// 按编号升序排列的 1,221 条样式预设。",
        "inline constexpr StylePreset kStylePresets[kStylePresetCount] = {",
    ]
    for it in base:
        params = it["params"].replace('"', '\\"')
        lines.append(f'    {{"{it["code"]}", StyleFamily::{FAMILY_NAMES[it["family"]]}, "{it["name"]}", "{params}"}},')
    lines += [
        "};",
        "",
        "/// 按编号查样式预设（如 A01）；未命中返回 nullptr（fail-loud）。",
        "[[nodiscard]] inline const StylePreset* find_style_preset(std::string_view code) noexcept {",
        "    for (const StylePreset& s : kStylePresets) {",
        "        if (s.code == code) return &s;",
        "    }",
        "    return nullptr;",
        "}",
        "",
        "}  // namespace termchart::style",
        "",
        "#endif  // TERMCHART_STYLE_STYLE_CATALOG_HPP",
        "",
    ]
    header_text = "\n".join(lines)
    if check:
        ok = (DATA.is_file() and DATA.read_text(encoding="utf-8") == data_text and
              OUT.is_file() and OUT.read_text(encoding="utf-8") == header_text and
              GOLDEN.is_file() and GOLDEN.read_text(encoding="utf-8") == golden_text)
        print("一致：style_catalog.json / style_catalog.hpp / style_catalog.txt" if ok else "[生成物过期] style catalog")
        return 0 if ok else 1
    DATA.write_text(data_text, encoding="utf-8", newline="\n")
    OUT.write_text(header_text, encoding="utf-8", newline="\n")
    GOLDEN.write_text(golden_text, encoding="utf-8", newline="\n")
    print("generated: styles=1221 families=20")
    return 0


if __name__ == "__main__":
    sys.exit(build(check="--check" in sys.argv[1:]))
