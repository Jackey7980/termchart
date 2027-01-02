#!/usr/bin/env python3
"""gen_contract_cards.py —— 组件契约卡生成器（S15.1）

真源：`devtools/component_plan.json`（位置审查处置）+
`component_catalog.py` 的 GROUPS/remaining()。只登记处置后真正留下的组件，
从落盘头反读 registered_name 与契约字段，保证契约卡与编译产物同源。
`--check` 用于 CI；生成物禁手改。
"""
from __future__ import annotations

import sys
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))

from component_catalog import INCLUDE, read_identity, remaining  # noqa: E402

REPORT = ROOT / "docs" / "reference" / "contract_cards.md"

KIND_LABELS = {
    "widget": "行为组件（widget 宏）",
    "identity": "身份组件（双 CRTP 底座）",
    "manual": "手写组件（历史形态）",
}


def render() -> str:
    comps = remaining()
    lines = [
        "# 组件契约卡（生成物，禁手改）",
        "",
        "> 由 `tools/gen_contract_cards.py` 从 `devtools/component_plan.json` 与",
        "> `component_catalog.py` 展开；只含位置审查后留下并手工填实的组件。",
        "> 名单依据 `termchart-741组件位置审查与物理todo.md`：删 61 / 搬 138 /",
        "> 降级 235 / 改名 11 / 填实 445（行为组件 209 + 低层身份组件 236）。",
        "> 概念与契约从落盘头反读，不另立第二份。",
        "",
        "## 汇总",
        "",
        "| 口径 | 数量 |",
        "| --- | ---: |",
        f"| 填实组件（真实现） | {len(comps)} |",
    ]
    tiers: Counter[str] = Counter()
    concepts: Counter[str] = Counter()
    kinds: Counter[str] = Counter()
    rows_by_section: dict[str, list[str]] = {}
    missing: list[str] = []
    for section, rel, _concept, _tier, _role in comps:
        path = INCLUDE / f"{rel}.hpp"
        if not path.is_file():
            missing.append(rel)
            continue
        ident = read_identity(rel)
        if not ident["name"]:
            missing.append(rel)
            continue
        kinds[ident["kind"]] += 1
        tiers[ident["tier"] or "?"] += 1
        for c in ident["concept"].split():
            concepts[c] += 1
        ns = "::".join(("kit", *rel.split("/")[:-1]))
        row = (f"| `{rel.rsplit('/', 1)[-1]}` | `{rel}.hpp` | `termchart::{ns}` | "
               f"{ident['tier']} | {ident['role']} | `{ident['concept']}` | `{ident['name']}` |")
        rows_by_section.setdefault(section, []).append(row)
    if missing:
        raise ValueError(f"身份反读失败（{len(missing)} 个）：{missing[:8]}")
    if sum(kinds.values()) != len(comps):
        raise ValueError(f"形态分类合计 {sum(kinds.values())} != 填实组件 {len(comps)}")
    if kinds.get("unknown", 0):
        raise ValueError(f"存在无法识别形态的组件：{kinds['unknown']}")

    lines += [f"| {KIND_LABELS[k]} | {v} |" for k, v in sorted(kinds.items())]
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
            "| --- | --- | --- | :---: | :---: | --- | --- |",
            *rows_by_section[section],
        ]
    return "\n".join(lines) + "\n"


def main(argv: list[str]) -> int:
    try:
        text = render()
    except ValueError as exc:
        print(f"契约卡生成失败：{exc}", file=sys.stderr)
        return 1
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
