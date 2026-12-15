#!/usr/bin/env python3
"""check_unit_literal.py —— 单位字面量门禁（规格 6.30 / 单源真相 13）

规则（`widget_app层_工业级扩充(3)(1).md` 6.30 v3.15）：布局 / 控件 / 图表层里
**不允许把裸数字当几何**。要用长度就写 `12_cell` / `48_px` / `1.5_em`
（或 `core::Length`），并且不许用"先算个数再塞裸数字"的方式模拟 content 尺寸。

为什么不能一次性全绿：本仓库的 `Widget::set_bounds(Rect)` / `Chart` 早期
API 用的是 double 矩形，历史裸数字成千上万条。所以门禁做成**棘轮**：
  * 基线 `tools/unit_literal_baseline.txt` 记录"每个文件当前有多少处"；
  * 只有**新增**才失败（数量变多 → 退出码 1）；
  * 数量变少 → 通过并提示可以刷新基线（鼓励顺手清理）。

检测面刻意收窄到"明显是几何"的三处，避免把 `for (int i = 0; i < 3; ++i)`
之类的循环变量也当几何（那种噪声会让人直接关掉门禁）：
  1. `set_bounds(<数字>` / `set_bounds_sub(<数字>` —— 位置/尺寸的入口；
  2. `SubRect{<数字>` / `Rect{<数字` —— 直接构造几何；
  3. `set_margin(<数字>` / `set_padding(<数字>` —— 间距。

用法：
    python tools/check_unit_literal.py            # 校验（CI 用）
    python tools/check_unit_literal.py --update   # 刷新基线（只许在清理后跑）
    python tools/check_unit_literal.py --list      # 打印每处命中，便于逐个迁移
"""

from __future__ import annotations

import argparse
import re
from pathlib import Path

REPO = Path(__file__).resolve().parent.parent
BASELINE = REPO / "tools" / "unit_literal_baseline.txt"

# 扫这些模块：都是"必须知道格"的层（layout 11 及以上）。
SCAN_ROOTS = [
    "include/termchart/layout",
    "include/termchart/chart",
    "include/termchart/widget",
    "include/termchart/app",
    "include/termchart/api",
    "src/layout",
    "src/chart",
    "src/widget",
    "src/app",
    "src/api",
]

PATTERNS = [
    ("set_bounds", re.compile(r"\bset_bounds(?:_sub)?\(\s*[-+]?\d")),
    ("geometry_brace", re.compile(r"\b(?:SubRect|Rect)\{\s*[-+]?\d")),
    ("set_spacing", re.compile(r"\bset_(?:margin|padding)\(\s*[-+]?\d")),
]


def iter_sources(selected: list[str] | None = None) -> list[Path]:
    if selected is not None:
        roots = [(REPO / root).resolve() for root in SCAN_ROOTS]
        picked: set[Path] = set()
        for raw in selected:
            path = Path(raw)
            if not path.is_absolute():
                path = REPO / path
            path = path.resolve()
            if path.suffix not in {".hpp", ".cpp"} or not path.is_file():
                continue
            if any(root == path or root in path.parents for root in roots):
                picked.add(path)
        return sorted(picked)
    files: list[Path] = []
    for root in SCAN_ROOTS:
        base = REPO / root
        if not base.exists():
            continue
        for path in sorted(base.rglob("*")):
            if path.suffix in {".hpp", ".cpp"} and path.is_file():
                files.append(path)
    return files


def scan_file(path: Path) -> list[tuple[int, str, str]]:
    hits: list[tuple[int, str, str]] = []
    try:
        text = path.read_text(encoding="utf-8")
    except UnicodeDecodeError:
        return hits
    for lineno, line in enumerate(text.splitlines(), start=1):
        stripped = line.lstrip()
        if stripped.startswith("//") or stripped.startswith("*"):
            continue
        for name, pattern in PATTERNS:
            if pattern.search(line):
                hits.append((lineno, name, line.strip()))
    return hits


def collect(selected: list[str] | None = None) -> dict[str, list[tuple[int, str, str]]]:
    result: dict[str, list[tuple[int, str, str]]] = {}
    for path in iter_sources(selected):
        hits = scan_file(path)
        if hits:
            result[path.relative_to(REPO).as_posix()] = hits
    return result


def read_baseline() -> dict[str, int]:
    if not BASELINE.exists():
        return {}
    counts: dict[str, int] = {}
    for raw in BASELINE.read_text(encoding="utf-8").splitlines():
        line = raw.strip()
        if not line or line.startswith("#"):
            continue
        parts = line.rsplit(maxsplit=1)
        if len(parts) != 2:
            continue
        name, count = parts
        try:
            counts[name] = int(count)
        except ValueError:
            continue
    return counts


def write_baseline(counts: dict[str, int]) -> None:
    lines = [
        "# check_unit_literal 基线：每个文件当前残留的裸数字几何处数。",
        "# 只许变小；清理完一处就重跑 --update 把它降下来。",
    ]
    for name in sorted(counts):
        if counts[name] > 0:
            lines.append(f"{name} {counts[name]}")
    BASELINE.write_text("\n".join(lines) + "\n", encoding="utf-8")


def main() -> int:
    parser = argparse.ArgumentParser(description="单位字面量棘轮门禁")
    parser.add_argument("--update", action="store_true", help="重写基线（清理后使用）")
    parser.add_argument("--list", action="store_true", help="列出每处命中")
    parser.add_argument("--files", nargs="*", default=None,
                        help="只校验这些文件（相对仓库根；为空则全量）")
    args = parser.parse_args()
    if args.update and args.files is not None:
        parser.error("--update 不能与 --files 同时使用（基线是全量快照）")

    found = collect(args.files)
    current = {name: len(hits) for name, hits in found.items()}
    baseline = read_baseline()

    if args.list:
        for name in sorted(found):
            print(f"{name}:")
            for lineno, kind, text in found[name]:
                print(f"  {lineno:5d} [{kind}] {text}")
        return 0

    if args.update:
        write_baseline(current)
        print(f"基线已更新：{len(current)} 个文件")
        return 0

    problems: list[str] = []
    for name in sorted(current):
        allowed = baseline.get(name, 0)
        if current[name] > allowed:
            problems.append(f"{name}: {allowed} -> {current[name]}（新增 {current[name] - allowed} 处）")

    if problems:
        print("单位字面量门禁：发现新增裸数字几何")
        for line in problems:
            print(f"  {line}")
        print("\n迁移方式：用 core::Length 与字面量后缀（1_cell / 48_px / 1.5_em），")
        print("跨族换算走 layout::Metrics；确实要保留的请先说明理由再更新基线。")
        return 1

    if args.files is not None:
        scanned = {path.relative_to(REPO).as_posix() for path in iter_sources(args.files)}
        candidates = [name for name in scanned if name in baseline]
    else:
        candidates = list(baseline)
    stale = [name for name in candidates if baseline[name] > current.get(name, 0)]
    if stale:
        print("提示：以下文件已清理，可跑 --update 下调基线：")
        for name in sorted(stale):
            print(f"  {name}: {baseline[name]} -> {current.get(name, 0)}")
    print(f"单位字面量门禁通过（{len(current)} 个文件、{sum(current.values())} 处待迁移）")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
