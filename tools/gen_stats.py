#!/usr/bin/env python3
"""Generate the "At a glance" stats table in README.md and README_zh.md.

Usage:
    python tools/gen_stats.py          # update both READMEs
    python tools/gen_stats.py --check  # fail if either README is stale
"""
from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
START = "<!-- stats:start -->"
END = "<!-- stats:end -->"
CHECK_RE = re.compile(r"\b(?:CHECK|EXPECT|REQUIRE|assert)[A-Z0-9_]*\s*\(")
BLOCK_RE = re.compile(re.escape(START) + r".*?" + re.escape(END), re.S)


def _count(base: str, suffixes: tuple[str, ...]) -> int:
    root = ROOT / base
    if not root.exists():
        return 0
    return sum(1 for p in root.rglob("*") if p.is_file() and p.suffix in suffixes)


def collect() -> dict[str, int]:
    include_dir = ROOT / "include" / "termchart"
    modules = (
        sum(1 for p in include_dir.iterdir() if p.is_dir() and p.name != "detail")
        if include_dir.exists()
        else 0
    )
    headers = _count("include/termchart", (".hpp",))
    lib_files = _count("include/termchart", (".hpp", ".h", ".cpp")) + _count(
        "src", (".hpp", ".h", ".cpp")
    )
    examples = _count("examples", (".cpp",))
    tests = _count("tests", (".cpp",))
    checks = 0
    tests_dir = ROOT / "tests"
    if tests_dir.exists():
        for p in tests_dir.rglob("*.cpp"):
            text = p.read_text(encoding="utf-8", errors="ignore")
            checks += len(CHECK_RE.findall(text))
    return {
        "modules": modules,
        "headers": headers,
        "lib_files": lib_files,
        "examples": examples,
        "tests": tests,
        "checks": checks,
    }


def table(stats: dict[str, int], lang: str) -> str:
    if lang == "zh":
        head = "| 指标 | 数值 |"
        rows = [
            f"| 源码模块 | {stats['modules']} |",
            f"| 公开头文件 | {stats['headers']:,} |",
            f"| 库源码文件（`include/` + `src/`） | {stats['lib_files']:,} |",
            f"| 示例程序 | {stats['examples']:,} |",
            f"| 测试源文件 | {stats['tests']:,} |",
            f"| 测试检查 / 断言调用点 | {stats['checks']:,} |",
        ]
    else:
        head = "| Metric | Value |"
        rows = [
            f"| Source modules | {stats['modules']} |",
            f"| Public headers | {stats['headers']:,} |",
            f"| Library source files (`include/` + `src/`) | {stats['lib_files']:,} |",
            f"| Example programs | {stats['examples']:,} |",
            f"| Test sources | {stats['tests']:,} |",
            f"| Test check / assertion call sites | {stats['checks']:,} |",
        ]
    return "\n".join([head, "| --- | ---: |", *rows])


def render(path: Path, lang: str, stats: dict[str, int]) -> str:
    text = path.read_text(encoding="utf-8")
    if len(BLOCK_RE.findall(text)) != 1:
        raise SystemExit(
            f"{path.name}: expected exactly one {START} ... {END} block"
        )
    replacement = f"{START}\n{table(stats, lang)}\n{END}"
    return BLOCK_RE.sub(lambda _m: replacement, text)


def main() -> int:
    parser = argparse.ArgumentParser(description="Generate README stats tables")
    parser.add_argument("--check", action="store_true", help="fail if stale")
    args = parser.parse_args()

    stats = collect()
    targets = [(ROOT / "README.md", "en"), (ROOT / "README_zh.md", "zh")]
    stale: list[str] = []
    for path, lang in targets:
        if not path.exists():
            continue
        new_text = render(path, lang, stats)
        old_text = path.read_text(encoding="utf-8")
        if new_text == old_text:
            continue
        if args.check:
            stale.append(path.name)
        else:
            path.write_text(new_text, encoding="utf-8", newline="\n")
            print(f"updated {path.name}")
    if args.check:
        if stale:
            print(
                "README stats table is stale in: "
                + ", ".join(stale)
                + ". Run `python tools/gen_stats.py` and commit the result.",
                file=sys.stderr,
            )
            return 1
        print("README stats table is up to date.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
