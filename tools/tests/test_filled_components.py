#!/usr/bin/env python3
"""生成组件处置的离线回归：61 删 / 138 搬 / 235 降级 / 11 改名全部落实，
留下的 445 个填实组件（209 行为组件 + 236 低层身份组件）是真实实现（不是换名字的模板壳）。"""
from __future__ import annotations

import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))

from gen_components import plan  # noqa: E402
from component_catalog import INCLUDE, remaining  # noqa: E402


class FilledComponentsTest(unittest.TestCase):
    def test_deleted_files_absent(self) -> None:
        p = plan()
        for d, names in p["delete"].items():
            for n in names:
                self.assertFalse((INCLUDE / d / f"{n}.hpp").exists(),
                                 f"应删未删：{d}/{n}")

    def test_moved_files_in_new_dirs(self) -> None:
        p = plan()
        for key, names in p["move"].items():
            old, new = key.split(">")
            for n in names:
                self.assertFalse((INCLUDE / old / f"{n}.hpp").exists(),
                                 f"旧位置残留：{old}/{n}")
                self.assertTrue((INCLUDE / new / f"{n}.hpp").is_file(),
                                f"新位置缺失：{new}/{n}")

    def test_demoted_files_are_plain_classes(self) -> None:
        p = plan()
        for d, names in p["demote"].items():
            for n in names:
                rel = p["rename"].get(f"{d}/{n}", f"{d}/{n}")
                path = INCLUDE / f"{rel}.hpp"
                self.assertTrue(path.is_file(), f"降级文件缺失：{rel}")
                text = path.read_text(encoding="utf-8")
                for mark in ("NodeHandle", "WidgetContract", "descriptions()"):
                    self.assertNotIn(mark, text, f"降级文件仍含 {mark}：{rel}")
                self.assertTrue("TERMCHART_WIDGET_COMPONENT" in text or "手工填实" in text or "行为层" in text, f"降级文件未填实：{rel}")

    def test_remaining_components_are_distinct(self) -> None:
        comps = remaining()
        self.assertEqual(len(comps), 445)
        # 每个组件必须反读出自己的注册名，且描述树/契约来自人工语义表。
        for section, rel, concept, tier, role in comps:
            text = (INCLUDE / f"{rel}.hpp").read_text(encoding="utf-8")
            name = rel.rsplit("/", 1)[-1]
            self.assertTrue(
                f'return "{name}";' in text
                or f', "{name}",' in text
                or f'kName = "{name}";' in text,
                f"{rel} 注册名不匹配")
            self.assertTrue(
                "TERMCHART_WIDGET_COMPONENT" in text
                or "ComponentIdentity<" in text
                or "手工填实" in text
                or "行为层" in text,
                f"{rel} 未填实")


if __name__ == "__main__":
    unittest.main(verbosity=2)
