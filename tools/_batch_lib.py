#!/usr/bin/env python3
"""人工填实的落盘辅助：把每个文件的人工设计内容写成头。

这不是"生成器"——每个文件的内容由调用方逐个人工编写后传入，
这里只负责加文件头/保护宏/命名空间骨架并落盘。
"""
from __future__ import annotations

import json
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]


class Batch:
    def __init__(self) -> None:
        self.files: dict[str, str] = {}

    def emit(self, rel: str, concept: str, title: str, desc: str,
             body: str, ns: str, includes: str = "", guard: str = "") -> None:
        guard = guard or ("TERMCHART_" + rel.upper().replace("/", "_").replace(".", "_"))
        inc = includes or "#include <cstddef>\n#include <cstdint>\n#include <string>\n#include <string_view>\n#include <vector>\n#include <utility>\n"
        self.files[rel] = (
            f"// @concept {concept}\n"
            f"// {rel.rsplit('/', 1)[-1]}.hpp —— {title}\n"
            f"// 手工填实：{desc}\n"
            f"#ifndef {guard}\n#define {guard}\n\n"
            f"{inc}\n"
            f"namespace {ns} {{\n\n"
            f"{body.strip()}\n\n"
            f"}}  // namespace {ns}\n\n"
            f"#endif  // {guard}\n"
        )

    def flush(self, label: str) -> None:
        (ROOT / "tools" / "_batch.json").write_text(
            json.dumps(self.files, ensure_ascii=False), encoding="utf-8")
        print(f"{label}: {len(self.files)} 个文件")
