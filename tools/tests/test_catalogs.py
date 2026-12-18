#!/usr/bin/env python3
"""组件清单闭合测试（S11 / 6.21）：登记数、无重复、无空名、与施工表一致。"""
from __future__ import annotations

import json
import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))

import gen_catalogs  # noqa: E402


class CatalogTest(unittest.TestCase):
    def test_catalog_is_closed(self) -> None:
        entries = gen_catalogs.collect()
        self.assertGreaterEqual(len(entries), 34)  # S11–S14 全部分组
        total = 0
        for section, data in entries.items():
            self.assertTrue(section.startswith("S"))
            names = data["names"]
            self.assertEqual(data["count"], len(names))
            self.assertEqual(len(names), len(set(names)), f"{section} 有重名组件")
            self.assertTrue(all(name and name.isidentifier() for name in names),
                            f"{section} 含非法组件名")
            total += len(names)
        self.assertGreaterEqual(total, 700)  # S11–S14 全量机读登记

    def test_generated_files_match_plan(self) -> None:
        self.assertEqual(gen_catalogs.main(["gen_catalogs.py", "--check"]), 0)


if __name__ == "__main__":
    unittest.main(verbosity=2)
