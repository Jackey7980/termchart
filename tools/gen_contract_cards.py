#!/usr/bin/env python3
"""gen_contract_cards.py —— 组件契约卡生成器（S15.1）

真源：`devtools/component_plan.json`（位置审查处置）+
`component_catalog.py` 的 GROUPS/remaining()。只登记处置后真正留下的组件，
从落盘头反读 registered_name 与契约字段，保证契约卡与编译产物同源。
`--check` 用于 CI；生成物禁手改。
"""
from __future__ import annotations

import re
import sys
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))

from component_catalog import INCLUDE, remaining  # noqa: E402

REPORT = ROOT / "docs" / "reference" / "contract_cards.md"


def render() -> str:
    comps = remaining()
    paths = {rel: INCLUDE / f"{rel}.hpp" for _, rel, _, _, _ in comps}
    lines = [
        "# 组件契约卡（生成物，禁手改）",
        "",
        "> 由 `tools/gen_contract_cards.py` 从 `devtools/component_plan.json` 与",
        "> `component_catalog.py` 展开；只含位置审查后留下并手工填实的组件。",
        "> 名单依据 `termchart-741组件位置审查与物理todo.md`：删 61 / 搬 138 /",
        "> 降级 226 / 改名 11 / 留 305。概念与契约从落盘头反读，不另立第二份。",
        "",
        "## 汇总",
        "",
        "| 口径 | 数量 |",
        "| --- | ---: |",
        f"| 填实组件（真实现） | {len(comps)} |",
    ]
    tiers: Counter[str] = Counter()
    concepts: Counter[str] = Counter()
    rows_by_section: dict[str, list[str]] = {}
    for section, rel, concept, tier, role in comps:
        path = paths[rel]
        if not path.is_file():
            continue
        text = path.read_text(encoding="utf-8")
        name = rel.rsplit("/", 1)[-1]
        marker = f'return "{name}";'
        if marker not in text:
            continue
        tiers[tier] += 1
        for c in concept.split():
            concepts[c] += 1
        ns = "::".join(("kit", *rel.split("/")[:-1]))
        row = (f"| `{name}` | `{rel}.hpp` | `termchart::{ns}` | {tier} | "
               f"{role} | `{concept}` | `{name}` |")
        rows_by_section.setdefault(section, []).append(row)

    lines += [
        f"| A 档（组合） | {tiers['A']} |",
        f"| B 档（定制测量） | {tiers['B']} |",
        f"| C 档（叶子/端口） | {tiers['C']} |",
        "",
        "### 概念标记分布",
        "",
        "| 概念 | 组件数 |",
        "| --- | ---: |",
    ]
    lines += [f"| `{k}` | {v} |" for k, v in sorted(concepts.items())]
    lines += [
        "",
        "## 填实层级（语义层，不是像素层）",
        "",
        "> 组件持有统一壳、产出唯一语义的 Node IR（type/key/flags/role，结构指纹",
        "> 非零），可参与语义树对拍、布局与组合；端口组件带端语义。落笔由",
        "> `backend/adapter/*` 唯一负责，容器节点的 Text 孩子只是结构占位。",
    ]
    for section in sorted(rows_by_section):
        lines += [
            "",
            f"## {section}（{len(rows_by_section[section])}）",
            "",
            "| 组件 | 头 | 命名空间 | tier | role | concepts | registered_name |",
            "| --- | --- | --- | :---: | --- | --- | --- |",
            *rows_by_section[section],
        ]
    return "\n".join(lines) + "\n"


def main(argv: list[str]) -> int:
    text = render()
    if "--check" in argv:
        if not REPORT.is_file() or REPORT.read_text(encoding="utf-8") != text:
            print(f"契约卡过期：{REPORT.relative_to(ROOT)}", file=sys.stderr)
            return 1
        print("契约卡一致")
        return 0
    REPORT.write_text(text, encoding="utf-8")
    print(f"已生成契约卡：{len(remaining())} 张")
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
