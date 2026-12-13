#!/usr/bin/env python3
"""check_state_channel.py —— 状态归属与意图通道门禁（规格 1.20.7 / 1.21.9）

编译期能抓的（类型、注册表）不在这里；这里只查**编译器看不出**的四条纪律：
  20.1 组件的 on_event 里不许出现 `if (controlled)` / `authority ==` 分支
        （槽自己的实现里当然要按 authority 分派，所以 state_slot.hpp 不算组件）
  21.1 `struct Intent` 里不许出现 std::function / 裸指针（不可序列化）
        （只查 Intent 结构本体；Store 的订阅回调与 arena 的私有记录不在总线上）
  21.3 Intent 处理里不许直接写 External 槽的 value（绕过 propose）
  21.5 on_change 钩子不许散落在组件里（只能在 store 定义处声明）

规则是"新增即红"：当前实现已遵守，脚本对现状零命中。
"""
from __future__ import annotations

import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
WIDGET_ROOT = ROOT / "include" / "termchart" / "widget"
SRC_ROOT = ROOT / "src" / "widget"
INTENT_FILE = WIDGET_ROOT / "intent.hpp"
# 槽实现本身必须按 authority 分派；它不是组件，不受 20.1 约束。
SLOT_IMPL = "include/termchart/widget/state_slot.hpp"
HOOK_DECL = {"include/termchart/widget/store.hpp", SLOT_IMPL}

EVENT_BRANCH = re.compile(r"\bif\s*\(\s*(?:controlled|authority\s*==)", re.IGNORECASE)
DIRECT_WRITE = re.compile(r"\bon_intent\s*\([^)]*\)[^{]*\{[^}]*\.value\s*=")
HOOK_CALL = re.compile(r"\bon_change\s*\(")
NON_SERIALIZABLE = re.compile(r"\bstd::function\s*<|\b(?:Node|Widget|StateSlot)\s*\*\s*\w+\s*[;=]")


def main() -> int:
    problems: list[str] = []
    scanned = 0
    for base in (WIDGET_ROOT, SRC_ROOT):
        if not base.exists():
            continue
        for path in sorted(base.rglob("*")):
            if path.suffix not in {".hpp", ".cpp"} or not path.is_file():
                continue
            scanned += 1
            rel = path.relative_to(ROOT).as_posix()
            for lineno, line in enumerate(path.read_text(encoding="utf-8",
                                                         errors="replace").splitlines(), 1):
                stripped = line.strip()
                if stripped.startswith(("//", "*")):
                    continue
                if EVENT_BRANCH.search(line) and rel != SLOT_IMPL:
                    problems.append(f"20.1 组件不许知道 authority: {rel}:{lineno}: {stripped}")
                if DIRECT_WRITE.search(line):
                    problems.append(f"21.3 不许绕过 propose: {rel}:{lineno}: {stripped}")
                if HOOK_CALL.search(line) and rel not in HOOK_DECL:
                    problems.append(f"21.5 钩子只在 store 定义处: {rel}:{lineno}: {stripped}")

    # 21.1 只看 Intent 结构本体（它会被存盘/重放），不看订阅回调类型。
    if INTENT_FILE.is_file():
        lines = INTENT_FILE.read_text(encoding="utf-8", errors="replace").splitlines()
        in_struct = False
        for lineno, line in enumerate(lines, 1):
            if re.match(r"\s*struct Intent\s*\{", line):
                in_struct = True
                continue
            if in_struct and re.match(r"\s*\};", line):
                break
            if in_struct and not line.strip().startswith("//") and NON_SERIALIZABLE.search(line):
                problems.append(f"21.1 Intent 必须可序列化: intent.hpp:{lineno}: {line.strip()}")

    if problems:
        print("状态通道纪律违规：", file=sys.stderr)
        for line in problems:
            print(f"  {line}", file=sys.stderr)
        return 1
    print(f"状态通道门禁通过：{scanned} 个文件，零新增违规")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
