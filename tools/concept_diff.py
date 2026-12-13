#!/usr/bin/env python3
"""concept_diff.py —— 只读概念变更草稿（规格 1.6.5）

读 `docs/concepts.toml` 相对 HEAD 的 diff，输出可直接贴进 release note /
迁移说明的草稿：`C-02 v1→v2：values 增加 "meta"；breaks=false`。

影响面两路合并：
  1. golden —— 旁挂 meta 的 concepts 映射里依赖该概念的快照；
  2. 代码 —— 头/源/测试里 `// @concept C-02 C-11` 标记所在文件。

只输出，一个字节都不写。需要写的是 golden_relock（开发者本机）和人的迁移说明。

用法：python tools/concept_diff.py [--staged] [--concept C-02]
"""
from __future__ import annotations

import argparse
import json
import re
import subprocess
import sys
import tomllib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CONCEPTS = ROOT / "docs" / "concepts.toml"
MARK = re.compile(r"@concept\s+((?:C-\d+\s*)+)")


def load_toml(text: str) -> dict:
    return tomllib.loads(text)


def read_old(staged: bool) -> str:
    ref = ":docs/concepts.toml" if staged else "HEAD:docs/concepts.toml"
    # git 输出是 UTF-8；中文 Windows 下 text=True 会走 GBK 解码并抛 UnicodeDecodeError。
    result = subprocess.run(["git", "show", ref], cwd=str(ROOT), capture_output=True,
                            encoding="utf-8", errors="replace")
    if result.returncode != 0:
        return ""  # 首次加入清单时没有旧版，全部算新增
    return result.stdout


def scan_code() -> dict[str, list[str]]:
    hits: dict[str, list[str]] = {}
    for base in ("include", "src", "tests", "showcase", "examples"):
        root = ROOT / base
        if not root.exists():
            continue
        for path in root.rglob("*"):
            if path.suffix not in {".hpp", ".cpp", ".h", ".c", ".inc"} or not path.is_file():
                continue
            try:
                text = path.read_text(encoding="utf-8")
            except (OSError, UnicodeDecodeError):
                continue
            found: list[str] = []
            for line in text.splitlines():
                match = MARK.search(line)
                if match:
                    found.extend(match.group(1).split())
            if found:
                hits[path.relative_to(ROOT).as_posix()] = sorted(set(found))
    return hits


def scan_golden() -> dict[str, list[str]]:
    hits: dict[str, list[str]] = {}
    for meta in (ROOT / "tests" / "golden").rglob("*.meta.json"):
        try:
            data = json.loads(meta.read_text(encoding="utf-8"))
        except (OSError, json.JSONDecodeError):
            continue
        golden = meta.with_name(meta.name[:-len(".meta.json")])
        hits[golden.relative_to(ROOT).as_posix()] = list(data.get("concepts", {}))
    return hits


def describe(old: dict, new: dict) -> list[str]:
    changes = []
    for field in ("version", "semantics", "values", "breaks", "since", "name"):
        before, after = old.get(field), new.get(field)
        if before == after:
            continue
        if field == "values":
            added = [v for v in (after or []) if v not in (before or [])]
            removed = [v for v in (before or []) if v not in (after or [])]
            parts = []
            if added:
                parts.append("values 增加 " + "、".join(f'"{v}"' for v in added))
            if removed:
                parts.append("values 移除 " + "、".join(f'"{v}"' for v in removed))
            if parts:
                changes.append("；".join(parts))
        else:
            changes.append(f"{field}: {before!r} → {after!r}")
    return changes


def main(argv: list[str]) -> int:
    parser = argparse.ArgumentParser(description="概念变更只读草稿")
    parser.add_argument("--staged", action="store_true", help="比较暂存区而非工作树")
    parser.add_argument("--concept", help="只看某个概念")
    args = parser.parse_args(argv)

    old = load_toml(read_old(args.staged))
    new = load_toml(CONCEPTS.read_text(encoding="utf-8"))
    changed = []
    for cid in sorted(set(old) | set(new)):
        if args.concept and cid != args.concept:
            continue
        if cid not in old:
            changed.append((cid, {"version": "—"}, new[cid], ["新增概念"]))
            continue
        if cid not in new:
            changed.append((cid, old[cid], {"version": "—"}, ["删除概念"]))
            continue
        notes = describe(old[cid], new[cid])
        if notes:
            changed.append((cid, old[cid], new[cid], notes))

    if not changed:
        print("概念无变更")
        return 0

    code = scan_code()
    goldens = scan_golden()
    for cid, old_spec, new_spec, notes in changed:
        version = (f"v{old_spec.get('version')}→v{new_spec.get('version')}"
                   if "新增概念" not in notes and "删除概念" not in notes else "")
        print(f"{cid} {version}：" + "；".join(notes) +
              f"；breaks={str(new_spec.get('breaks', False)).lower()}")

        affected_code = sorted(p for p, concepts in code.items() if cid in concepts)
        affected_golden = sorted(p for p, concepts in goldens.items() if cid in concepts)
        print(f"  影响面：代码 {len(affected_code)} 处 / golden {len(affected_golden)} 份")
        for line in affected_code[:10]:
            print(f"    代码 {line}")
        if len(affected_code) > 10:
            print(f"    代码 …另有 {len(affected_code) - 10} 处")
        for line in affected_golden[:10]:
            print(f"    golden {line}")
        if len(affected_golden) > 10:
            print(f"    golden …另有 {len(affected_golden) - 10} 份")
        if new_spec.get("breaks") and int(new_spec.get("version", 1) or 1) > 1:
            print(f"  需人工迁移说明：docs/migrations/{cid}_v{new_spec['version']}.md")
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
