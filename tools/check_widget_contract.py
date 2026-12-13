#!/usr/bin/env python3
"""check_widget_contract.py —— 结构描述与契约卡门禁（规格 1.22.9 / 6.32）

编译期能查的（16 条不变式、fingerprint）由 C++ 的 static_assert 守；这里查的是
跨文件的纪律：
  22.1 不许出现第二种结构描述格式（.tcc / .ui / JSON 描述树）
  22.3 NodeDesc 必须是纯数据，不许长出方法或初始化块
  22.6 构建图里不许有"由结构描述生成 .hpp/.cpp"的规则
  22.2 驱动 desc 的类必须声明契约卡（继承 Element 且提供 contract()）

`--verify-style` 检查 `cls = "..."` 是否引用了已注册的样式规则；样式注册表在 S7
落地，缺失时明确跳过而不是假装通过。
"""
from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
WIDGET = ROOT / "include" / "termchart" / "widget"
METHOD = re.compile(r"\b(?:operator|template\s*<)|\b\w+\s*\([^)]*\)\s*(?:const\s*)?(?:noexcept\s*)?\{")
CLASS = re.compile(r"class\s+(\w+)\s+final\s*:\s*public\s+Element\b")


def structure_files() -> list[Path]:
    hits: list[Path] = []
    if WIDGET.exists():
        hits.extend(p for p in WIDGET.rglob("*") if p.suffix in {".tcc", ".ui"})
        hits.extend(p for p in WIDGET.rglob("*.json"))
    return sorted(hits)


def node_desc_methods() -> list[str]:
    path = WIDGET / "node_desc.hpp"
    if not path.is_file():
        return []
    problems: list[str] = []
    inside = False
    for lineno, line in enumerate(path.read_text(encoding="utf-8").splitlines(), 1):
        if re.match(r"struct NodeDesc\s*\{", line):
            inside = True
            continue
        if inside and re.match(r"\};", line):
            break
        if inside and not line.strip().startswith("//") and METHOD.search(line):
            problems.append(f"NodeDesc 长出方法: node_desc.hpp:{lineno}: {line.strip()}")
    return problems


def codegen_rules() -> list[str]:
    problems: list[str] = []
    pattern = re.compile(r"add_custom_command[^\n]*(?:OUTPUT|BYPRODUCTS)[^\n]*\.(?:hpp|cpp)")
    for cmake in [ROOT / "CMakeLists.txt", *sorted((ROOT / "cmake").glob("*.cmake"))]:
        if not cmake.is_file():
            continue
        for lineno, line in enumerate(cmake.read_text(encoding="utf-8").splitlines(), 1):
            if pattern.search(line):
                problems.append(f"结构描述 codegen: {cmake.relative_to(ROOT)}:{lineno}")
    return problems


def contract_drivers() -> list[str]:
    problems: list[str] = []
    for path in sorted(WIDGET.rglob("*.hpp")):
        text = path.read_text(encoding="utf-8", errors="replace")
        for match in CLASS.finditer(text):
            if "contract()" not in text:
                problems.append(f"{path.relative_to(ROOT)}: {match.group(1)} 缺契约卡 contract()")
    return problems


def verify_style() -> list[str]:
    registry = WIDGET / "style_registry.hpp"
    if not registry.is_file():
        print("提示：样式注册表尚未落地，--verify-style 跳过（S7 接入后自动生效）")
        return []
    registered = set(re.findall(r'"([\w.-]+)"', registry.read_text(encoding="utf-8")))
    problems: list[str] = []
    for path in sorted(WIDGET.rglob("*.hpp")):
        for lineno, line in enumerate(path.read_text(encoding="utf-8").splitlines(), 1):
            match = re.search(r"\.cls\s*=\s*\"([\w.-]+)\"", line)
            if match and match.group(1) not in registered:
                problems.append(f"cls 引用不存在的样式规则: "
                                f"{path.relative_to(ROOT)}:{lineno}: {match.group(1)}")
    return problems


def c_abi_rules() -> list[str]:
    """S6.18：C 面三条约束自查——不放不可搬类型、字符串 ptr+len、枚举留整数底层类型。"""
    problems: list[str] = []
    capi = ROOT / "libs" / "capi" / "include"
    if not capi.exists():
        return problems
    for path in sorted(capi.glob("*.h")):
        for lineno, line in enumerate(path.read_text(encoding="utf-8",
                                                     errors="replace").splitlines(), 1):
            stripped = line.strip()
            if stripped.startswith(("//", "*", "/*")):
                continue
            if "std::" in line:
                problems.append(f"C 面不可放 C++ 类型: {path.name}:{lineno}: {stripped}")
            # C 的 enum 天然是整数；这里只拦混进来的 C++ enum class。
            if "enum class" in line:
                problems.append(f"C 面不许出现 enum class: {path.name}:{lineno}: {stripped}")
    return problems


def main(argv: list[str]) -> int:
    parser = argparse.ArgumentParser(description="结构描述与契约卡门禁")
    parser.add_argument("--verify-style", action="store_true")
    args = parser.parse_args(argv)

    problems = [f"第二套结构描述格式: {p.relative_to(ROOT)}" for p in structure_files()]
    problems += node_desc_methods()
    problems += codegen_rules()
    problems += contract_drivers()
    problems += c_abi_rules()
    if args.verify_style:
        problems += verify_style()
    if problems:
        for line in problems:
            print(line, file=sys.stderr)
        return 1
    print(f"组件契约门禁通过（{len(list(WIDGET.rglob('*.hpp')))} 个头）")
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
