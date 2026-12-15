#!/usr/bin/env python3
"""check_no_raw_pointer_member.py —— 组件内禁止裸指针成员（规格 6.41 / 1.19.9）

跨帧保存 `Widget*` / `RouteNode*` 必悬空。组件内部只许 `NodeHandle`；
裸指针只在**一次调用栈内**作为参数/局部变量出现（句柄的 arena 保证那时地址稳定）。

本门禁只查 widget 模块的头文件成员声明，不查函数参数与局部变量（那不是所有权）。
确属兼容 API 的（例如既有 Container::children() 的 span 视图）必须在同一行或上一行
写 `// @allow-raw-pointer: <理由>`——显式豁免比沉默放过更值钱，理由会进 review。
"""
from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
# 只查头文件的类成员：.cpp 里的 path / auto* w 是单次调用栈内的局部变量，
# arena 的地址稳定性本来就覆盖它们，不是所有权问题。
TARGETS = [ROOT / "include" / "termchart" / "widget"]
POINTER = re.compile(r"\b(?:Widget|RouteNode|Container)\s*\*")
ALLOW = "@allow-raw-pointer"

# 类成员典型形态：vector<Widget*> children_; / Widget* parent_ = nullptr;
MEMBER = re.compile(r"^\s{2,}(?!.*\().*(?:;|=)\s*(?://.*)?$")


def scan(path: Path) -> list[tuple[int, str]]:
    hits: list[tuple[int, str]] = []
    lines = path.read_text(encoding="utf-8", errors="replace").splitlines()
    for i, line in enumerate(lines):
        if not POINTER.search(line) or not MEMBER.match(line):
            continue
        if ALLOW in line or (i > 0 and ALLOW in lines[i - 1]):
            continue
        hits.append((i + 1, line.strip()))
    return hits


def select_paths(files: list[str] | None) -> list[Path]:
    if files is None:
        paths: list[Path] = []
        for base in TARGETS:
            if not base.exists():
                continue
            paths.extend(p for p in sorted(base.rglob("*"))
                         if p.suffix in {".hpp", ".cpp"})
        return paths
    roots = [base.resolve() for base in TARGETS]
    picked: set[Path] = set()
    for raw in files:
        path = Path(raw)
        if not path.is_absolute():
            path = ROOT / path
        path = path.resolve()
        if path.suffix not in {".hpp", ".cpp"} or not path.is_file():
            continue
        if any(root == path or root in path.parents for root in roots):
            picked.add(path)
    return sorted(picked)


def main() -> int:
    parser = argparse.ArgumentParser(description="组件内裸指针成员门禁")
    parser.add_argument("--files", nargs="*", default=None,
                        help="只校验这些文件（相对仓库根；为空则全量）")
    args = parser.parse_args()

    problems: list[str] = []
    scanned = 0
    for path in select_paths(args.files):
        scanned += 1
        for lineno, text in scan(path):
            problems.append(f"{path.relative_to(ROOT).as_posix()}:{lineno}: {text}")
    if problems:
        print("组件内裸指针成员（跨帧必悬空；只许 NodeHandle）：", file=sys.stderr)
        for line in problems:
            print(f"  {line}", file=sys.stderr)
        print(f"\n确需保留请在同行写 // @allow-raw-pointer: <理由>", file=sys.stderr)
        return 1
    print(f"组件裸指针成员门禁通过：{scanned} 个文件")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
