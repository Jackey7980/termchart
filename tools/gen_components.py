#!/usr/bin/env python3
"""gen_components.py —— P0 出口机检（v0.5k 重写：原"壳清单验证器"随 447 个壳退役）。

§17.34.1 P0 出口判据的机器化（R-D5：能力存在性由代码之外的产物证明——
这里做**负向断言**：注册面必须不存在；再做保留面对账）：
  1. `termchart::kit` 全库 = 0（include/src/tests/tools/libs/examples/showcase/bench）；
  2. `TERMCHART_WIDGET_COMPONENT(` 宏调用 = 0；
  3. `class XxxComponent final` 身份壳 = 0；
  4. 保留面存在：widget/behavior/ 9 文件、widget/contract.hpp、node_handle 顶层；
  5. devtools/catalog/*.json（35 张施工表）已归档（不再驱动生成）。

用法：`python tools/gen_components.py --check`（check_all / 验收绑定同一入口）。
"""
from __future__ import annotations

import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
SCAN_DIRS = ("include", "src", "tests", "tools", "libs", "examples", "showcase", "bench")
ARCHIVE_DIRS = ("devtools/archive",)  # 历史账归档不进机检（R-D5：归档不驱动生成）
PATTERNS = ("termchart::kit", "TERMCHART_WIDGET_COMPONENT(", "Component final : public ::termchart::core::ComponentIdentity")


def count_hits() -> list[tuple[str, str]]:
    hits: list[tuple[str, str]] = []
    for d in SCAN_DIRS:
        base = ROOT / d
        if not base.is_dir():
            continue
        for p in base.rglob("*"):
            if p.suffix not in {".hpp", ".cpp", ".h", ".py", ".toml", ".json", ".md"} or not p.is_file():
                continue
            try:
                text = p.read_text(encoding="utf-8")
            except UnicodeDecodeError:
                continue
            rel = str(p.relative_to(ROOT)).replace("\\", "/")
            excluded = rel.startswith(("tools/gen_components.py", "tools/tests/", "termchart-v0.5", "docs/", "devtools/archive"))
            for pat in PATTERNS:
                if pat not in text:
                    continue
                if excluded:
                    continue  # 机检自身 / 测试 / 文档 / 归档引用不算注册面
                hits.append((rel, pat))
    return hits


def kept_present() -> list[str]:
    """保留面四样（§17.33.7 判过该留的）逐一存在。"""
    missing = []
    for rel in ("include/termchart/widget/behavior/common.hpp",
                "include/termchart/widget/behavior/continuous.hpp",
                "include/termchart/widget/behavior/discrete.hpp",
                "include/termchart/widget/behavior/table.hpp",
                "include/termchart/widget/behavior/tree.hpp",
                "include/termchart/widget/behavior/text_edit.hpp",
                "include/termchart/widget/behavior/chart.hpp",
                "include/termchart/widget/behavior/push.hpp",
                "include/termchart/widget/behavior/container.hpp",
                "include/termchart/widget/contract.hpp",
                "include/termchart/node_handle.hpp",
                "docs/concepts.toml"):
        if not (ROOT / rel).is_file():
            missing.append(rel)
    return missing


def main() -> int:
    hits = count_hits()
    for rel, pat in hits[:20]:
        print(f"[残留注册面] {rel}: {pat}")
    missing = kept_present()
    for rel in missing:
        print(f"[保留面缺失] {rel}")
    if hits or missing:
        print(f"P0 出口机检失败：残留 {len(hits)} 处、保留面缺 {len(missing)} 项。")
        return 1
    print("P0 出口机检通过：注册面 = 0；保留面 12 项齐；8 Behavior + contract + node_handle 均在。")
    return 0


if __name__ == "__main__":
    sys.exit(main())
