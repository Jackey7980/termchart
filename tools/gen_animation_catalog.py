#!/usr/bin/env python3
"""gen_animation_catalog.py —— §7.1 动画目录真源生成器（P3.4）。

从设计正本 §7.1 的 12 张基础表逐条抽取 312 个基础项（A40+B20+C30+D30+E30+
F20+G30+H40+I20+J20+K20+L12），按各组展开口径生成 1,028 条 catalog 记录
（方向/幅度/投影/节奏/相位/场景/强度等维度，B14 口径：能力数计 312，T1 账计 1,028）。
输出：devtools/animation_catalog.json（真源）+ include/termchart/animation/catalog.hpp
（constexpr 312 基础项 + 展开器）+ tests/golden/animation_catalog.txt（1,028 记录清单）。
"""
from __future__ import annotations

import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DESIGN = ROOT / "termchart-style-motion-linkage-design-v0.5 (1).md"
DATA = ROOT / "devtools" / "animation_catalog.json"
OUT = ROOT / "include" / "termchart" / "animation" / "catalog.hpp"
GOLDEN = ROOT / "tests" / "golden" / "animation_catalog.txt"

GROUPS = {
    "A": ("Enter", 4, ["up", "down", "left", "right"]),
    "B": ("Exit", 4, ["up", "down", "left", "right"]),
    "C": ("Update", 2, ["data", "view"]),
    "D": ("Transition", 2, ["forward", "backward"]),
    "E": ("Emphasis", 4, ["subtle", "normal", "strong", "extreme"]),
    "F": ("Camera", 2, ["perspective", "orthographic"]),
    "G": ("Ambient", 2, ["foreground", "background"]),
    "H": ("ChartSpecific", 5, ["enter", "update", "highlight", "exit", "focus"]),
    "I": ("Narrative", 4, ["fast", "medium", "slow", "manual"]),
    "J": ("Interaction", 3, ["hover", "press", "release"]),
    "K": ("State", 3, ["loading", "empty", "error"]),
    "L": ("Celebration", 4, ["subtle", "normal", "strong", "extreme"]),
}
OPS = {"clip", "scale", "translate", "alpha", "morph", "texture", "path", "light"}


def parse_design() -> list[dict]:
    lines = DESIGN.read_text(encoding="utf-8").splitlines()
    start = next(i for i, l in enumerate(lines) if l.startswith("#### A 出现（Enter"))
    end = next(i for i, l in enumerate(lines) if i > start and re.match(r"^###? (7\.2|8\.|7\.3)", l))
    section = lines[start:end]
    items = []
    current = None
    for l in section:
        mh = re.match(r"^#### ([A-L]) ", l)
        if mh:
            current = mh.group(1)
            continue
        mr = re.match(r"^\|\s*([A-L]\d{2})\s*\|(.+)\|$", l)
        if not mr or mr.group(1)[0] != current:
            continue
        code, rest = mr.group(1), mr.group(2)
        cells = [c.strip().strip("`") for c in rest.split("|")]
        if current == "H":
            name, desc, op = cells[0], cells[1], "chart-specific"
        else:
            name, desc, op = cells[0], cells[1], cells[2]
        items.append({"code": code, "group": current, "name": name, "desc": desc, "op": op})
    return items


def build(check: bool = False) -> int:
    base = parse_design()
    assert len(base) == 312, len(base)
    from collections import Counter
    counts = Counter(it["group"] for it in base)

    for it in base:
        g = it["group"]
        expected = {"A":40,"B":20,"C":30,"D":30,"E":30,"F":20,"G":30,"H":40,"I":20,"J":20,"K":20,"L":12}[g]
        assert counts[g] == expected, (g, counts[g], expected)
        if g != "H":
            assert ({o.strip() for o in it["op"].split("+")} <= OPS) or it["op"] == "（纯时钟）", it
    records = []
    for it in base:
        for variant in GROUPS[it["group"]][2]:
            records.append({"id": f'{it["code"]}-{variant}', "base": it["code"], "group": it["group"],
                            "name": it["name"], "variant": variant, "op": it["op"]})
    assert len(records) == 1028, len(records)
    payload = {
        "note": "§7.1 动画目录：312 基础项（文档真源逐条抽取）× 维度展开 = 1,028 catalog 记录；能力数计 312（B14）。",
        "base_count": len(base), "record_count": len(records),
        "groups": {g: {"base": sum(1 for it in base if it["group"] == g),
                       "records": sum(1 for r in records if r["group"] == g),
                       "variants": GROUPS[g][2]} for g in GROUPS},
        "base": base, "records": records,
    }
    data_text = json.dumps(payload, ensure_ascii=False, indent=1) + "\n"
    golden_text = "\n".join(r["id"] + " " + r["name"] + " " + r["variant"] for r in records) + "\n"
    lines = [
        "// animation/catalog.hpp —— §7.1 动画目录（312 基础项 / 1,028 catalog 记录，由 tools/gen_animation_catalog.py 生成，禁手改）",
        "//",
        "// 真源：设计正本 §7.1 的 12 张基础表逐条抽取（A40+B20+C30+D30+E30+F20+G30+H40+I20+J20+K20+L12=312）。",
        "// 能力数计 312（B14：同一函数换参数不算项）；T1 账计 1,028 = 312 基础项 × 维度展开。",
        "// 完整 1,028 记录清单见 devtools/animation_catalog.json 与 tests/golden/animation_catalog.txt。",
        "#ifndef TERMCHART_ANIMATION_CATALOG_HPP",
        "#define TERMCHART_ANIMATION_CATALOG_HPP",
        "",
        "#include <cstddef>",
        "#include <cstdint>",
        "#include <string_view>",
        "",
        "namespace termchart::animation {",
        "",
        "/// 12 组编号（A..L）。",
        "/// P3.4 catalog 真源（§7.1），语义见文件头与本条注释。",
        "enum class VerbGroup : std::uint8_t { A, B, C, D, E, F, G, H, I, J, K, L };",
        "",
        "/// 一条基础动画动词（不掺维度参数；维度由 catalog 记录展开）。",
        "/// P3.4 catalog 真源（§7.1），语义见文件头与本条注释。",
        "struct VerbBase {",
        "    std::string_view code;   // 如 A01",
        "    VerbGroup group;",
        "    std::string_view name;   // 如 grow",
        "    std::string_view op;     // 8 算子之一或 chart-specific",
        "};",
        "",
        "inline constexpr std::size_t kVerbBaseCount = 312;",
        "inline constexpr std::size_t kVerbRecordCount = 1028;",
        "",
        "inline constexpr VerbBase kVerbBases[kVerbBaseCount] = {",
    ]
    gcode = {g: i for i, g in enumerate(GROUPS)}
    for it in base:
        lines.append(f'    {{"{it["code"]}", VerbGroup::{it["group"]}, "{it["name"]}", "{it["op"]}"}},')
    lines += [
        "};",
        "",
        "/// 按编号查基础动词（如 A01）；未命中返回 nullptr（fail-loud）。",
        "[[nodiscard]] inline const VerbBase* find_verb_base(std::string_view code) noexcept {",
        "    for (const VerbBase& v : kVerbBases) {",
        "        if (v.code == code) return &v;",
        "    }",
        "    return nullptr;",
        "}",
        "",
        "/// 某组的维度展开数（A/B=4, C/D/F/G=2, E/I/L=4, H=5, J/K=3）。",
        "/// 某组的维度展开数（A/B/E/I/L=4, C/D/F/G=2, H=5, J/K=3）。",
        "[[nodiscard]] constexpr std::size_t group_variants(VerbGroup g) noexcept {",
        "    switch (g) {",
        "        case VerbGroup::A: case VerbGroup::B: case VerbGroup::E:",
        "        case VerbGroup::I: case VerbGroup::L: return 4;",
        "        case VerbGroup::C: case VerbGroup::D: case VerbGroup::F:",
        "        case VerbGroup::G: return 2;",
        "        case VerbGroup::H: return 5;",
        "        case VerbGroup::J: case VerbGroup::K: return 3;",
        "    }",
        "    return 0;",
        "}",
        "",
        "/// 逐条枚举 1,028 条记录（fn(code-variant, VerbBase)）；总数应为 kVerbRecordCount。",
        "template <class Fn>",
        "/// P3.4 catalog 真源（§7.1），语义见文件头与本条注释。",
        "void for_each_verb_record(Fn&& fn) {",
        "    static constexpr std::string_view kVariants[] = {",
        '        "up", "down", "left", "right", "data", "view", "forward", "backward",',
        '        "subtle", "normal", "strong", "extreme", "perspective", "orthographic",',
        '        "foreground", "background", "enter", "update", "highlight", "exit", "focus",',
        '        "fast", "medium", "slow", "manual", "hover", "press", "release",',
        '        "loading", "empty", "error",',
        "    };",
        "    static constexpr std::uint8_t kGroupVariants[12] = {4,4,2,2,4,2,2,5,4,3,3,4};",
        "    std::size_t idx = 0;",
        "    for (const VerbBase& v : kVerbBases) {",
        "        const std::size_t n = kGroupVariants[static_cast<std::size_t>(v.group)];",
        "    static constexpr std::uint8_t kOffset[12] = {0,0,4,6,8,12,14,16,21,25,28,8};",
        "        const std::size_t off = kOffset[static_cast<std::size_t>(v.group)];",
        "        for (std::size_t k = 0; k < n; ++k) {",
        "            fn(idx++, v.code, v, kVariants[off + k]);  /// 逐条回调 catalog 记录",
        "        }",
        "    }",
        "}",
        "",
        "}  // namespace termchart::animation",
        "",
        "#endif  // TERMCHART_ANIMATION_CATALOG_HPP",
        "",
    ]
    header_text = "\n".join(lines)
    if check:
        ok = (DATA.is_file() and DATA.read_text(encoding="utf-8") == data_text and
              OUT.is_file() and OUT.read_text(encoding="utf-8") == header_text and
              GOLDEN.is_file() and GOLDEN.read_text(encoding="utf-8") == golden_text)
        print("一致：animation_catalog.json / catalog.hpp / animation_catalog.txt" if ok else "[生成物过期] animation catalog")
        return 0 if ok else 1
    DATA.write_text(data_text, encoding="utf-8", newline="\n")
    OUT.write_text(header_text, encoding="utf-8", newline="\n")
    GOLDEN.write_text(golden_text, encoding="utf-8", newline="\n")
    print("generated: base=312 records=1028")
    return 0


if __name__ == "__main__":
    sys.exit(build(check="--check" in sys.argv[1:]))
