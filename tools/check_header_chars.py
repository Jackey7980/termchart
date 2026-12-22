#!/usr/bin/env python3
"""check_header_chars.py —— 公开头字符门禁（拒绝误入的非预期文字脚本）

防止误敲的韩文/日文假名/西里尔字母混进公开头（曾在 behavior.hpp 出现韩文 '은'）。
允许：ASCII、CJK 统一汉字与中文标点、终端图表文档惯用的制表/几何/数学/希腊符号。
字符串字面量允许任意 Unicode（文本/标签本来就要支持多语言），只约束注释与代码。

用法：python tools/check_header_chars.py
"""
from __future__ import annotations

import sys
import unicodedata
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
INCLUDE = ROOT / "include" / "termchart"

# 允许的非 ASCII 区块：CJK 汉字/标点、制表/几何/数学/希腊/箭头/杂项符号。
ALLOWED_BLOCKS = (
    (0x00A0, 0x00FF),    # Latin-1 补充（× ± · °）
    (0x4E00, 0x9FFF),    # CJK 统一汉字
    (0x3400, 0x4DBF),    # CJK 扩展 A
    (0x3000, 0x303F),    # CJK 符号与标点
    (0xFF00, 0xFFEF),    # 全角形式
    (0x2000, 0x206F),    # 通用标点（破折号/省略号/引号）
    (0x2100, 0x22FF),    # 字母式符号/数学运算符（π ≤ ≥ ∈ × ±）
    (0x2190, 0x21FF),    # 箭头（→ ←）
    (0x2300, 0x23FF),    # 杂项技术符号（⌘ ⌫）
    (0x2460, 0x24FF),    # 带圈数字
    (0x2500, 0x257F),    # 制表符号（─ ┌ ┼ ╱）
    (0x2580, 0x259F),    # 方块元素（█ ▄ ▀）
    (0x25A0, 0x25FF),    # 几何形状（● ○ ◆ ■）
    (0x2600, 0x27BF),    # 杂项符号与装饰（★ ☆ ✅ ⛔ 👍）
    (0x2B00, 0x2BFF),    # 杂项符号与箭头
    (0x1F000, 0x1FAFF),  # emoji 与区域指示符（👨 🇨）
    (0xFE00, 0xFE0F),    # 变体选择符（️）
    (0x0300, 0x036F),    # 组合附加符（̄̂）
    (0x1D00, 0x1DFF),    # 修饰符/下标字母（ᵀ ᵢ）
    (0x2070, 0x209F),    # 上下标数字（⁴ ⁵ ₀ ⁻）
    (0x20A0, 0x20CF),    # 货币符号（€）
    (0x0370, 0x03FF),    # 希腊字母（π α β）
)


# 明确拒绝的文字脚本（误入的韩文/日文假名/西里尔/阿拉伯等）。
FORBIDDEN_BLOCKS = (
    (0xAC00, 0xD7AF),    # 韩文音节（은、한…）
    (0x1100, 0x11FF),    # 韩文字母
    (0x3130, 0x318F),    # 韩文兼容字母
    (0x3040, 0x30FF),    # 日文平假名/片假名
    (0x0400, 0x04FF),    # 西里尔字母
    (0x0600, 0x06FF),    # 阿拉伯字母
)


def allowed(ch: str) -> bool:
    cp = ord(ch)
    if cp < 0x80:
        return True
    if any(lo <= cp <= hi for lo, hi in FORBIDDEN_BLOCKS):
        return False
    if any(lo <= cp <= hi for lo, hi in ALLOWED_BLOCKS):
        return True
    return False


def strip_strings(line: str) -> str:
    """把字符串字面量内容替换为等长空格，只留注释与代码供字符检查。"""
    out = list(line)
    i = 0
    n = len(line)
    while i < n:
        if line[i] in ('"', "'"):
            q = line[i]
            j = i + 1
            while j < n:
                if line[j] == "\\":
                    j += 2
                    continue
                if line[j] == q:
                    break
                j += 1
            for k in range(i, min(j + 1, n)):
                out[k] = " "
            i = j + 1
        else:
            i += 1
    return "".join(out)


def main() -> int:
    problems: list[str] = []
    for path in sorted(INCLUDE.rglob("*.hpp")):
        for lineno, raw in enumerate(path.read_text(encoding="utf-8", errors="replace").splitlines(), 1):
            code = strip_strings(raw)
            for ch in code:
                if not allowed(ch):
                    name = unicodedata.name(ch, f"U+{ord(ch):04X}")
                    problems.append(f"{path.relative_to(ROOT).as_posix()}:{lineno}: 非法字符 {ch!r} ({name})")
                    break
    if problems:
        print("公开头字符门禁失败：", file=sys.stderr)
        for line in problems[:40]:
            print("  " + line, file=sys.stderr)
        return 1
    print("公开头字符门禁通过：仅 ASCII + CJK 统一汉字 + 中文标点")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
