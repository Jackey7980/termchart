#!/usr/bin/env python3
"""组件生成物回归：清单覆盖、数量闭合、产物一致。"""
from __future__ import annotations

import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))

import gen_components  # noqa: E402


class ComponentGenerationTest(unittest.TestCase):
    def test_all_registered_components_have_headers(self) -> None:
        files = gen_components.outputs()
        self.assertGreaterEqual(len(files), 700)  # S11–S14 全量组件壳
        for path in files:
            self.assertTrue(path.is_file(), f"缺组件头：{path}")
        self.assertEqual(gen_components.main(["gen_components.py", "--check"]), 0)


if __name__ == "__main__":
    unittest.main(verbosity=2)
