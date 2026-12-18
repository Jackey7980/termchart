#!/usr/bin/env python3
"""check_release.py —— 发布门禁自查（S16.4）

规格 §7：静态链接验证 + -Werror 全绿 + 全量回归。本脚本做**发布前置自查**，
不代替构建：核对静态链接配置、警告即错误开关、分发头一致性、CI 关键门禁
是否齐全。真正的编译/回归由 CI 的 build + acceptance + ctest job 执行。

用法：python tools/check_release.py
"""
from __future__ import annotations

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


def read(rel: str) -> str:
    path = ROOT / rel
    return path.read_text(encoding="utf-8", errors="replace") if path.is_file() else ""


def main() -> int:
    problems: list[str] = []
    cmake = read("CMakeLists.txt")
    warnings = read("cmake/CompilerWarnings.cmake")
    ci = read(".github/workflows/ci.yml")
    generated = read("scripts/check_generated.sh")

    if "TERMCHART_BUILD_SHARED" not in cmake:
        problems.append("缺 TERMCHART_BUILD_SHARED 静态/共享开关")
    if "TERMCHART_STATIC" not in cmake:
        problems.append("静态链接未定义 TERMCHART_STATIC")
    if "ARG_WERROR" not in warnings or "-Werror" not in warnings:
        problems.append("警告配置未启用 -Werror")
    if "termchart_set_warnings(termchart)" not in cmake:
        problems.append("库目标未接 -Werror 警告配置")

    for script in ("gen_single_header.py", "gen_components.py", "gen_contract_cards.py",
                   "gen_capability_matrix.py"):
        if script not in generated:
            problems.append(f"生成物校验缺 {script}")
    for step in ("check_disciplines.py", "check_design_points.py",
                 "check_acceptance.py", "check_concept_alignment.py"):
        if step not in ci:
            problems.append(f"CI 缺门禁 {step}")
    if "ctest --test-dir" not in ci:
        problems.append("CI 缺 ctest 全量回归")

    if not (ROOT / "single_include" / "termchart.hpp").is_file():
        problems.append("缺单头分发产物")
    if not (ROOT / "docs" / "reference" / "capability_bits.md").is_file():
        problems.append("缺端 × 能力位矩阵")

    if problems:
        print("发布门禁自查失败：", file=sys.stderr)
        for line in problems:
            print(f"  {line}", file=sys.stderr)
        return 1
    print("发布门禁自查通过：静态链接 / -Werror / 全量回归 / 分发产物齐全")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
