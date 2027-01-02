#!/usr/bin/env python3
"""gen_color_names.py —— 命名色轴生成器（P3.1，§17.26 首批）。

devtools/color_names.json（数据真源：CSS4 148 全量 + xterm256 240 索引色）
→ include/termchart/style/color_names.hpp（constexpr 表 + find_color）。
数据是规格文本（CSS Color 4 §6.1 与 xterm 索引公式），不抄实现；
X11 rgb.txt 753 条挂账，拿到数据源后补录进 json 再重跑本生成器。
"""
from __future__ import annotations

import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DATA = ROOT / "devtools" / "color_names.json"
OUT = ROOT / "include" / "termchart" / "style" / "color_names.hpp"


def render(data: dict) -> str:
    colors = data["colors"]
    lines = [
        "// style/color_names.hpp —— 命名色常量表（P3.1，由 tools/gen_color_names.py 生成，禁手改）",
        "//",
        "// §17.26 口径：族名前缀强制（css4_* 直用规范名、xterm256_* 带索引）。",
        f"// 首批 {len(colors)} 条真数据：CSS Color 4 §6.1 全部命名色 + xterm 256 色表索引 16..255；",
        "// X11 rgb.txt 753 条挂账（待数据源补录后重跑生成器）。",
        "// 每条带 origin 出处；同名不同值必须登记 conflicts（当前 0 条）。",
        "#ifndef TERMCHART_STYLE_COLOR_NAMES_HPP",
        "#define TERMCHART_STYLE_COLOR_NAMES_HPP",
        "",
        "#include <cstddef>",
        "#include <cstdint>",
        "#include <string_view>",
        "",
        "#include \"termchart/export.hpp\"",
        "",
        "namespace termchart::style {",
        "",
        "// 一条命名色：小写规范名 + 8-bit RGB（core::Rgb 3 字节纯净口径，不存 alpha）。",
        "struct ColorName {",
        "    std::string_view name;",
        "    std::uint8_t r, g, b;",
        "    std::string_view family;  // \"css4\" / \"xterm256\"",
        "};",
        "",
        f"inline constexpr std::size_t kColorNameCount = {len(colors)};",
        "",
        "// 按（族内升序）排列的常量表；find_color 走线性扫描（388 条 ≤ 数千，无需哈希）。",
        "inline constexpr ColorName kColorNames[] = {",
    ]
    for e in colors:
        lines.append('    {"' + e["name"] + '", ' + str(e["r"]) + ', ' + str(e["g"]) + ', ' + str(e["b"]) + ', "' + e["family"] + '"},')
    lines += [
        "};",
        "",
        "// 按名查色；未命中返回 nullptr（不静默给默认色——fail-loud 口径）。",
        "[[nodiscard]] TERMCHART_API const ColorName* find_color(std::string_view name) noexcept;",
        "",
        "}  // namespace termchart::style",
        "",
        "#endif  // TERMCHART_STYLE_COLOR_NAMES_HPP",
        "",
    ]
    return "\n".join(lines)


def main() -> int:
    data = json.loads(DATA.read_text(encoding="utf-8"))
    out = render(data)
    if OUT.is_file() and OUT.read_text(encoding="utf-8") == out:
        print("无变化：include/termchart/style/color_names.hpp")
        return 0
    OUT.parent.mkdir(parents=True, exist_ok=True)
    OUT.write_text(out, encoding="utf-8", newline="\n")
    print(f"已生成：include/termchart/style/color_names.hpp（{len(data['colors'])} 条）")
    return 0


if __name__ == "__main__":
    sys.exit(main())
