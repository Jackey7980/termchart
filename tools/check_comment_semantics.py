#!/usr/bin/env python3
"""check_comment_semantics.py —— P1 注释改中文真实语义的三条机检（§17.34.3）。

规则 2 形容词表清零 / 规则 3 @concept 编号不许裸行 / 规则 4 每头前 6 行中文 ≥2。
三条全过 = P1 出口。用法：python tools/check_comment_semantics.py [--files ...]。
"""
from __future__ import annotations

import argparse
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
ADJECTIVES = ("手工填实", "均由", "驱动", "真实算法", "完整实现", "高性能", "健壮", "优雅")
THREE_KEYS = ("调用：", "拒绝：", "出错：")
BARE_CONCEPT = re.compile(r"@concept C-\d+[ \t]*$", re.M)
CJK = re.compile(r"[\u4e00-\u9fff]")


def hpp_files() -> list[str]:
    out = subprocess.run(["git", "ls-files", "include/termchart/**/*.hpp"],
                         cwd=str(ROOT), capture_output=True, text=True).stdout
    return [f for f in out.splitlines() if f.strip()]


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--files", nargs="*", default=None)
    args = ap.parse_args()
    files = args.files or hpp_files()
    bad_adj: list[str] = []
    bad_concept: list[str] = []
    bad_head: list[str] = []
    bad_three: list[str] = []
    marked = 0  # 带『本文件落地：』标记的 P1 改写头（三问必答适用范围）
    for rel in files:
        p = ROOT / rel
        if not p.is_file():
            continue
        text = p.read_text(encoding="utf-8", errors="replace")
        # 规则 2：形容词表只扫注释行（代码串里出现不算）
        for i, line in enumerate(text.splitlines(), 1):
            s = line.strip()
            if s.startswith("//") or s.startswith("*") or s.startswith("/*"):
                for word in ADJECTIVES:
                    if word in s and not (word == "驱动" and "均由" not in s):
                        bad_adj.append(f"{rel}:{i}: {word}")
            if BARE_CONCEPT.search(line):
                bad_concept.append(f"{rel}:{i}")
        head = text.splitlines()[:6]
        if sum(1 for l in head if CJK.search(l)) < 2:
            bad_head.append(rel)
        # 规则 1（P1 修正）：P1 改写的头必须三问必答——调用/拒绝/出错各一行。
        # 适用范围：头注释含『本文件落地：』标记的文件（其余既有头不强制）。
        if text.splitlines() and "本文件落地：" in text.splitlines()[0]:
            marked += 1
            block = "\n".join(text.splitlines()[:12])
            for key in THREE_KEYS:
                if key not in block:
                    bad_three.append(f"{rel}: 缺『{key}』")
    for title, items in (("形容词表残留", bad_adj[:8]), ("@concept 编号裸行", bad_concept[:8]),
                         ("头 6 行中文 <2", bad_head[:8]), ("三问必答缺项", bad_three[:8])):
        if items:
            print(f"[{title}] {len(items)} 处，例：")
            for it in items:
                print("  ", it)
    if bad_adj or bad_concept or bad_head or bad_three:
        print(f"P1 注释语义机检失败：形容词 {len(bad_adj)} / 裸编号 {len(bad_concept)} / 中文头缺 {len(bad_head)} / 三问缺 {len(bad_three)}")
        return 1
    print(f"P1 注释语义机检通过（{len(files)} 头：形容词 0 / 裸编号 0 / 中文头覆盖 100% / 三问 {marked} 头全齐）")
    return 0


if __name__ == "__main__":
    sys.exit(main())
