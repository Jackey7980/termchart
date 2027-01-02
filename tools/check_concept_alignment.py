#!/usr/bin/env python3
"""check_concept_alignment.py —— concepts.toml 与实现标记对齐（S16.1）

规格 1.6.4：concepts.toml 是跨组件概念的唯一真源，手写头上的 `// @concept`
标记与 golden 指纹都必须引用同一组版本。生成壳不参与（它们继承分组默认
标记，不另立概念）。本脚本只做只读对齐校验，不写任何文件。

用法：python tools/check_concept_alignment.py
"""
from __future__ import annotations

import json
import re
import tomllib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
TOML = ROOT / "docs" / "concepts.toml"
META = ROOT / "tests" / "golden" / "_relock"
INCLUDE = ROOT / "include"


def concept_ids() -> set[str]:
    data = tomllib.loads(TOML.read_text(encoding="utf-8"))
    return {key for key in data if re.fullmatch(r"C-\d+", key)}


def code_concepts() -> set[str]:
    found: set[str] = set()
    for path in INCLUDE.rglob("*.hpp"):
        text = path.read_text(encoding="utf-8", errors="replace")
        if "由 tools/gen_components.py 生成" in text[:400] and False:  # P0：壳生成器退役，该判定不再适用
            continue
        for line in text.splitlines():
            match = re.match(r"\s*//\s*@concept\s+(.+)$", line)
            if match:
                found.update(re.findall(r"C-\d+", match.group(1)))  # P1：@concept 行后接中文语义句，只取 C-NN 编号
    return found


def golden_concepts() -> set[str]:
    found: set[str] = set()
    if not META.is_dir():
        return found
    for path in META.rglob("*.json"):
        try:
            data = json.loads(path.read_text(encoding="utf-8"))
        except (ValueError, OSError):
            continue
        text = json.dumps(data, ensure_ascii=False)
        found.update(re.findall(r"C-\d+", text))
    return found


def main() -> int:
    if not TOML.is_file():
        print(f"缺少概念真源：{TOML.relative_to(ROOT)}", file="stderr")
        return 1
    declared = concept_ids()
    codes = code_concepts()
    goldens = golden_concepts()
    problems: list[str] = []
    for concept in sorted(declared - codes):
        problems.append(f"{concept} 在 concepts.toml 登记但无手写头 @concept 标记")
    for concept in sorted(codes - declared):
        problems.append(f"{concept} 代码标记未在 concepts.toml 登记")
    for concept in sorted(goldens - declared):
        problems.append(f"{concept} golden 指纹引用了未登记概念")
    if problems:
        for line in problems:
            print(line)
        return 1
    print(f"概念对齐通过：{len(declared)} 个概念，代码标记与 golden 指纹一致")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
