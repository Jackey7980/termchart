#!/usr/bin/env python3
"""gen_catalogs.py —— 从施工进度表抽取组件清单，生成机读 catalog（S11–S14 地基）

清单是"组件必须登记才存在"（6.21）的唯一真源：不手写第二份名单，不靠人工同步。
每行 `- 名单：...` 紧跟在某个 Sxx.y 条目下；解析出的名字按节写入 JSON。
--check 用于 CI：清单与施工表不一致即红。
"""
from __future__ import annotations

import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PLAN = ROOT / "docs" / "design" / "planning" / "termchart_施工进度表(1).md"
OUT = ROOT / "devtools" / "catalog"

ITEM = re.compile(r"^- [☐☑] \*\*(S\d+\.\d+)\*\*")
NAMES = re.compile(r"^\s+- 名单：(.+)$")


def collect() -> dict[str, dict]:
    entries: dict[str, dict] = {}
    current: str | None = None
    for line in PLAN.read_text(encoding="utf-8").splitlines():
        item = ITEM.match(line)
        if item:
            current = item.group(1)
            continue
        names = NAMES.match(line)
        if names and current:
            words = [w.strip() for w in names.group(1).split()]
            words = [w for w in words if w and w != "/" and not w.startswith("+")]
            # 施工表个别名单有笔误重复（如 S12.3）；机读真源按首次出现去重保序。
            words = list(dict.fromkeys(words))
            entries[current] = {
                "source": "docs/design/planning/termchart_施工进度表(1).md",
                "count": len(words),
                "names": words,
            }
            current = None
    return entries


def main(argv: list[str]) -> int:
    check = "--check" in argv
    entries = collect()
    if not entries:
        print("施工表未解析出任何名单，生成器中止", file=sys.stderr)
        return 1
    if check:
        problems = []
        for section, data in entries.items():
            path = OUT / f"{section}.json"
            if not path.is_file():
                problems.append(f"缺清单：{path.relative_to(ROOT)}")
                continue
            if json.loads(path.read_text(encoding="utf-8")) != data:
                problems.append(f"清单过期：{path.relative_to(ROOT)}")
        for path in sorted(OUT.glob("S*.json")):
            if path.stem not in entries:
                problems.append(f"多余清单：{path.relative_to(ROOT)}")
        if problems:
            for line in problems:
                print(line, file=sys.stderr)
            return 1
        print(f"组件清单一致：{len(entries)} 节 / {sum(d['count'] for d in entries.values())} 个组件")
        return 0

    OUT.mkdir(parents=True, exist_ok=True)
    for section, data in entries.items():
        (OUT / f"{section}.json").write_text(
            json.dumps(data, ensure_ascii=False, indent=1) + "\n", encoding="utf-8")
    print(f"已生成 {len(entries)} 节清单到 {OUT.relative_to(ROOT)}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
