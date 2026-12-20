#!/usr/bin/env python3
"""apply_component_plan.py —— 一次性执行处置清单的机械部分（删/搬/改名）

这是一次性迁移工具：按 devtools/component_plan.json（人工审查报告）对落盘文件
做删除、移动、改名。**不生成任何内容**，只对已存在的头做 git mv / unlink。
降级与填实由人工逐文件完成，不在本脚本范围内。
"""
from __future__ import annotations

import json
import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
INCLUDE = ROOT / "include" / "termchart"
PLAN = ROOT / "devtools" / "component_plan.json"


def git_mv(src: Path, dst: Path) -> None:
    dst.parent.mkdir(parents=True, exist_ok=True)
    subprocess.run(["git", "mv", str(src.relative_to(ROOT)), str(dst.relative_to(ROOT))],
                   cwd=ROOT, check=True)


def main() -> int:
    p = json.loads(PLAN.read_text(encoding="utf-8"))

    # 1. 删除
    deleted = 0
    for d, names in p["delete"].items():
        for n in names:
            path = INCLUDE / d / f"{n}.hpp"
            if path.is_file():
                subprocess.run(["git", "rm", "-q", str(path.relative_to(ROOT))],
                               cwd=ROOT, check=True)
                deleted += 1

    # 2. 搬移
    moved = 0
    for key, names in p["move"].items():
        old, new = key.split(">")
        for n in names:
            src = INCLUDE / old / f"{n}.hpp"
            dst = INCLUDE / new / f"{n}.hpp"
            if src.is_file():
                git_mv(src, dst)
                moved += 1

    # 3. 改名
    renamed = 0
    for old, new in p["rename"].items():
        src = INCLUDE / f"{old}.hpp"
        dst = INCLUDE / f"{new}.hpp"
        if src.is_file():
            git_mv(src, dst)
            renamed += 1

    print(f"删除 {deleted}，搬移 {moved}，改名 {renamed}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
