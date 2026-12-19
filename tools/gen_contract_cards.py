#!/usr/bin/env python3
"""gen_contract_cards.py —— 组件契约卡自动生成器（S15.1，规格 1.26）

真源只有一个：`devtools/catalog/*.json` 的登记名 + `gen_components.GROUPS` 的
tier/role/containment/concept 默认值 + 生成头里真实写出的 `registered_name()`。
本脚本不另立第二份名单，也不手写第二套契约：它把生成器的推导结果展开成
人可读、可机检的契约卡表，供跨端对拍与行为用例引用。

`--check` 用于 CI：产物与清单不一致即红。生成物禁手改。
"""
from __future__ import annotations

import json
import sys
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tools"))

from gen_components import CATALOG, GROUPS, INCLUDE, outputs  # noqa: E402

REPORT = ROOT / "docs" / "reference" / "contract_cards.md"


def render() -> str:
    files = outputs()  # 只登记"真正生成"的头；手写真源由生成器自身跳过
    by_path = {path.relative_to(INCLUDE).with_suffix("").as_posix(): path
               for path in files}
    lines = [
        "# 组件契约卡（生成物，禁手改）",
        "",
        "> 由 `tools/gen_contract_cards.py` 从 `devtools/catalog/*.json` 与",
        "> `tools/gen_components.py::GROUPS` 展开；名单、tier、role、containment、",
        "> concept 标记均来自唯一真源。新增组件只改清单后重跑生成器，不手改本表。",
        "> 跨端语义对拍只比本表的注册名/概念标记与布局矩形，不比字符或像素。",
        "",
        "## 汇总",
        "",
        "| 口径 | 数量 |",
        "| --- | ---: |",
        f"| 登记分组 | {len(GROUPS)} |",
        f"| 生成组件头 | {len(files)} |",
    ]
    tiers: Counter[str] = Counter()
    roles: Counter[str] = Counter()
    concepts: Counter[str] = Counter()
    cards: list[tuple[str, list[str]]] = []

    for section in sorted(GROUPS):
        catalog = CATALOG / f"{section}.json"
        if not catalog.is_file():
            continue
        names = json.loads(catalog.read_text(encoding="utf-8"))["names"]
        subdir, _, section_concepts, tier, role = GROUPS[section]
        rows: list[str] = []
        for name in names:
            rel = f"{subdir}/{name}"
            path = INCLUDE / subdir / f"{name}.hpp"
            if rel not in by_path or not path.is_file():
                continue
            text = path.read_text(encoding="utf-8")
            # 注册名必须从生成头反读，保证契约卡与编译产物同源。
            marker = f'return "{name}";'
            if marker not in text:
                raise SystemExit(f"契约卡与生成头不一致：{rel} 缺注册名 {name}")
            tiers[tier] += 1
            roles[role] += 1
            for concept in section_concepts.split():
                concepts[concept] += 1
            ns = "::".join(("kit", *subdir.split("/")))
            rows.append(
                f"| `{name}` | `{rel}.hpp` | `termchart::{ns}` | {tier} | "
                f"{role} | `{section_concepts}` | `{name}` |")
        if rows:
            cards.append((section, rows))

    lines += [
        f"| A 档（纯组合） | {tiers['A']} |",
        f"| B 档（定制测量） | {tiers['B']} |",
        f"| C 档（叶子/端口） | {tiers['C']} |",
        "",
        "### 概念标记分布",
        "",
        "| 概念 | 组件数 |",
        "| --- | ---: |",
    ]
    lines += [f"| `{key}` | {value} |" for key, value in sorted(concepts.items())]
    lines += ["", "### 角色分布", "", "| 角色 | 组件数 |", "| --- | ---: |"]
    lines += [f"| `{key}` | {value} |" for key, value in sorted(roles.items())]
    lines += [
        "",
        "## 填实层级（语义层，不是像素层）",
        "",
        "> 本表登记的组件在 IR 里已有身份：`NodeDesc` 带 type / key / flags / role，",
        "> 结构指纹非零，可参与语义树对拍、布局与组合；端口组件带能力位、降级路径与",
        "> `Unbound → Active → Degraded` 生命周期。它们**不产出字符或像素**——落笔",
        "> 由 `backend/adapter/*` 唯一负责，容器节点的 `Text` 孩子只是结构占位，",
        "> 不是真实图表内容。从「能站住」到「能住人」还差绘制实现那一层。",
    ]

    for section, rows in cards:
        subdir = GROUPS[section][0]
        lines += [
            "",
            f"## {section} · `{subdir}`（{len(rows)}）",
            "",
            "| 组件 | 头 | 命名空间 | tier | role | concepts | registered_name |",
            "| --- | --- | --- | :---: | --- | --- | --- |",
            *rows,
        ]
    return "\n".join(lines) + "\n"


def main(argv: list[str]) -> int:
    text = render()
    if "--check" in argv:
        if not REPORT.is_file() or REPORT.read_text(encoding="utf-8") != text:
            print(f"契约卡过期：{REPORT.relative_to(ROOT)}（重跑 gen_contract_cards.py）",
                  file=sys.stderr)
            return 1
        print(f"契约卡一致：{len(outputs())} 张")
        return 0
    REPORT.write_text(text, encoding="utf-8")
    print(f"已生成契约卡：{len(outputs())} 张 → {REPORT.relative_to(ROOT)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
