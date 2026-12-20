#!/usr/bin/env python3
"""check_acceptance.py —— §7 二十一组端到端验收（S15.5，逐条可跑）

每条验收绑定真实可执行的检查：Python 门禁脚本或 doctest 用例过滤。
不重写已有断言，只做"编号 → 可执行命令"的显式绑定，避免 21 条验收变成
挂名清单。CI 构建后 job 用 --binary 指向测试可执行体，无二进制的条目
（纯静态）不需要 --binary。

用法：
  python tools/check_acceptance.py --list
  python tools/check_acceptance.py --binary build/ninja/tests/termchart_tests.exe
  python tools/check_acceptance.py --only 9 --binary ...
"""
from __future__ import annotations

import argparse
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PY = sys.executable

# 编号 → (标题, 检查列表)。检查语法：
#   "py:tools/xxx.py --flag"  → Python 门禁脚本（相对仓库根）
#   "case:<doctest 过滤串>"   → 测试二进制 --test-case=<过滤串>
CASES: dict[int, tuple[str, tuple[str, ...]]] = {
    1: ("头级", (
        "py:tools/check_header_only.py",
        "py:tools/gen_single_header.py --check",
        "py:tools/gen_api_docs.py --check",
        "py:tools/gen_contract_cards.py --check")),
    2: ("组件级", (
        "case:S15.2*",
        "case:widget/components*",
        "py:tools/check_widget_contract.py --verify-style")),
    3: ("应用级", (
        "case:widget/runtime*",
        "case:app/App*",
        "case:golden: S0*")),
    4: ("多态级", (
        "case:widget/ext*",
        "py:tools/check_no_raw_pointer_member.py")),
    5: ("插件级", (
        "case:widget/ext*",
        "case:app/App*")),
    6: ("多端级", (
        "case:S13.10*",
        "case:S13.10*",
        "case:backend/snapshot*")),
    7: ("编译开销级", (
        "py:tools/check_disciplines.py",
        "py:tools/check_doc_coverage.py")),
    8: ("多前端级", (
        "case:S15.3*",
        "case:backend/snapshot*",
        "py:tools/gen_components.py --check")),
    9: ("单位级", (
        "case:core/unit*",
        "case:core/sub_rect*",
        "py:tools/check_unit_literal.py")),
    10: ("概念治理级", (
        "py:tools/golden_relock.py --check",
        "py:tools/gen_golden_meta.py --check",
        "py:tools/tests/test_golden_relock.py")),
    11: ("组件构成级", (
        "case:widget/components*",
        "case:S15.2*",
        "py:tools/check_widget_contract.py")),
    12: ("呈现级", (
        "case:widget/frame*",
        "case:integration: *")),
    13: ("新端接入", (
        "py:tools/check_disciplines.py",
        "py:tools/gen_components.py --check",
        "case:S15.3*")),
    14: ("能力组合", (
        "case:widget/ports*",
        "case:S13.10*")),
    15: ("样式级", (
        "case:widget/style*",
        "py:tools/check_widget_contract.py --verify-style")),
    16: ("规模级", (
        "case:widget/virtual*",
        "case:golden: S0*")),
    17: ("焦点级", (
        "case:widget/interaction*",
        "case:S15.2*")),
    18: ("Web 借条级", (
        "case:widget/style*",
        "case:widget/interaction*",
        "py:tools/check_disciplines.py")),
    19: ("浮层级", (
        "case:S15.2*",
        "py:tools/check_disciplines.py")),
    20: ("布局级", (
        "case:layout/core*",
        "case:core/sub_rect*",
        "py:tools/check_disciplines.py")),
    21: ("生命周期级", (
        "case:core/node_handle*",
        "case:widget/runtime*",
        "py:tools/check_no_raw_pointer_member.py")),
}


def rule_numbers() -> list[int]:
    return sorted(CASES)


def commands() -> dict[int, tuple[str, ...]]:
    return {number: tuple(check for check in checks)
            for number, (_, checks) in CASES.items()}


def _run(argv: list[str]) -> tuple[bool, str]:
    result = subprocess.run(argv, cwd=str(ROOT), capture_output=True,
                            encoding="utf-8", errors="replace")
    tail = (result.stderr or result.stdout).strip().splitlines()
    return result.returncode == 0, tail[-1] if tail else ""


def _run_case(argv: list[str]) -> tuple[bool, str]:
    """doctest 空过滤也会返回 0；必须确认真的有用例被选中，杜绝假绿。"""
    result = subprocess.run(argv, cwd=str(ROOT), capture_output=True,
                            encoding="utf-8", errors="replace")
    output = (result.stderr or result.stdout)
    tail = output.strip().splitlines()
    match = re.search(r"test cases:\s*(\d+)", output)
    count = int(match.group(1)) if match else 0
    if result.returncode != 0:
        return False, tail[-1] if tail else "doctest 失败"
    if count == 0:
        return False, "过滤串未选中任何用例"
    return True, tail[-1] if tail else ""


def run_case(number: int, binary: Path | None) -> list[str]:
    title, checks = CASES[number]
    problems: list[str] = []
    for check in checks:
        if check.startswith("py:"):
            parts = check[3:].split()
            executable = [PY, *parts]
            label = " ".join(parts)
        elif check.startswith("case:"):
            if binary is None or not binary.is_file():
                problems.append(f"7.{number} {title}: 缺测试二进制（--binary）")
                continue
            pattern = check[5:]
            executable = [str(binary), f"--test-case={pattern}"]
            label = f"doctest {pattern}"
        else:
            problems.append(f"7.{number} {title}: 未知检查 {check}")
            continue
        ok, detail = (_run_case(executable) if check.startswith("case:")
                      else _run(executable))
        if not ok:
            problems.append(f"7.{number} {title}: {label} → {detail or '失败'}")
    return problems


def main(argv: list[str]) -> int:
    parser = argparse.ArgumentParser(description="§7 二十一组验收逐条可跑")
    parser.add_argument("--binary", type=Path, default=None,
                        help="测试可执行体；doctest 条目必需")
    parser.add_argument("--only", type=int, default=None, help="只跑指定编号")
    parser.add_argument("--list", action="store_true", help="列出编号与绑定检查")
    args = parser.parse_args(argv)

    if args.list:
        for number in rule_numbers():
            title, checks = CASES[number]
            print(f"7.{number:02d} {title}: " + "; ".join(checks))
        return 0

    selected = [args.only] if args.only is not None else rule_numbers()
    if any(n not in CASES for n in selected):
        parser.error("--only 必须是 1..21")
    problems: list[str] = []
    for number in selected:
        problems += run_case(number, args.binary)
    if problems:
        print("§7 验收失败：", file=sys.stderr)
        for line in problems:
            print(f"  {line}", file=sys.stderr)
        return 1
    print(f"§7 二十一组验收通过（{len(selected)} 组）")
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
