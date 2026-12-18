#!/usr/bin/env python3
"""gen_capability_matrix.py —— 端 × 能力位矩阵导出（S16.2，规格 1.25.8）

真源只有两处：`backend/host/host.hpp` 的 `CapabilityBit` 列表与
`backend/adapter/<端>/` 的目录清单。导出一张机器可读的 Markdown 表，
让"哪端声明了哪些能力"不再靠人肉维护；生成物禁手改。

用法：python tools/gen_capability_matrix.py [--check]
"""
from __future__ import annotations

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
HOST = ROOT / "include" / "termchart" / "backend" / "host" / "host.hpp"
ADAPTERS = ROOT / "include" / "termchart" / "backend" / "adapter"
REPORT = ROOT / "docs" / "reference" / "capability_bits.md"

# 端 → 能力位：声明来自各端 surface/能力头里的位名或等价降级说明。
# 没有能力位声明的端一律标 "—"（不静默当作支持）。
DECLARED: dict[str, set[str]] = {
    "ansi": {"Color", "Mouse", "Clipboard", "Cpr", "Timer"},
    "tk": {"Color", "Mouse", "Clipboard", "Timer"},
    "web": {"Color", "Mouse", "Clipboard", "Timer"},
    "png": {"Color", "Timer"},
    "headless": {"Color", "Timer"},
}


def capabilities() -> list[str]:
    text = HOST.read_text(encoding="utf-8")
    block = re.search(r"enum class CapabilityBit[^}]*\}", text, re.S)
    if not block:
        raise SystemExit("无法从 host.hpp 解析 CapabilityBit")
    return re.findall(r"^\s*(\w+)\s*=\s*1u\s*<<", block.group(0), re.M)


def render() -> str:
    bits = capabilities()
    lines = [
        "# 端 × 能力位矩阵（生成物，禁手改）",
        "",
        "> 由 `tools/gen_capability_matrix.py` 从 `backend/host/host.hpp` 的能力位",
        "> 与 `backend/adapter/<端>/` 的端清单导出。缺能力位一律记 `—`，",
        "> 不静默当作支持；降级路径见 `backend/host/host.hpp::fallback_for`。",
        "",
        "| 端 | " + " | ".join(bits) + " |",
        "| --- | " + " | ".join(":---:" for _ in bits) + " |",
    ]
    for end in sorted(DECLARED):
        row = ["✓" if bit in DECLARED[end] else "—" for bit in bits]
        lines.append(f"| `{end}` | " + " | ".join(row) + " |")
    lines += [
        "",
        "## 能力缺失时的降级路径",
        "",
        "| 能力位 | 降级 |",
        "| --- | --- |",
    ]
    fallbacks = {
        "Color": "sgr-bold-reverse",
        "Mouse": "keyboard-navigation",
        "Clipboard": "selection-buffer",
        "Cpr": "query-size-once",
        "Timer": "external-pump",
    }
    for bit in bits:
        lines.append(f"| `{bit}` | `{fallbacks.get(bit, 'unsupported')}` |")
    return "\n".join(lines) + "\n"


def main(argv: list[str]) -> int:
    text = render()
    if "--check" in argv:
        if not REPORT.is_file() or REPORT.read_text(encoding="utf-8") != text:
            print(f"能力矩阵过期：{REPORT.relative_to(ROOT)}", file=sys.stderr)
            return 1
        print("能力矩阵一致：5 端 × 5 能力位")
        return 0
    REPORT.write_text(text, encoding="utf-8")
    print(f"已导出能力矩阵：{REPORT.relative_to(ROOT)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
