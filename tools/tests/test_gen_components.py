#!/usr/bin/env python3
"""组件目录验证器的离线回归：处置清单闭合、验证器通过。"""
from __future__ import annotations

import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))

import gen_components  # noqa: E402
import component_catalog as cc  # noqa: E402


class ComponentValidatorTest(unittest.TestCase):
    def test_validator_passes(self) -> None:
        self.assertEqual(gen_components.main(["gen_components.py", "--check"]), 0)

    def test_plan_counts(self) -> None:
        p = gen_components.plan()
        self.assertEqual(sum(len(v) for v in p["delete"].values()), 61)
        self.assertEqual(sum(len(v) for v in p["move"].values()), 138)
        self.assertGreaterEqual(sum(len(v) for v in p["demote"].values()), 226)
        self.assertEqual(len(p["rename"]), 11)

    def test_remaining_components_are_real(self) -> None:
        comps = cc.remaining()
        self.assertGreater(len(comps), 300)
        for section, rel, concept, tier, role in comps:
            path = cc.INCLUDE / f"{rel}.hpp"
            self.assertTrue(path.is_file(), f"{rel}.hpp 缺失")
            text = path.read_text(encoding="utf-8")
            self.assertTrue("TERMCHART_WIDGET_COMPONENT" in text or "手工填实" in text or "行为层" in text, f"{rel}.hpp 未填实")


if __name__ == "__main__":
    unittest.main(verbosity=2)
