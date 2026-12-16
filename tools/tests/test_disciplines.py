#!/usr/bin/env python3
"""§6 纪律门禁的离线回归：21 条编号闭合，规则表不丢项。"""
from __future__ import annotations

import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))

import check_disciplines as disciplines  # noqa: E402


class DisciplineTest(unittest.TestCase):
    def test_twenty_one_rules_closed(self) -> None:
        numbers = disciplines.rule_numbers()
        self.assertEqual(len(numbers), 21)
        self.assertEqual(numbers[0], 21)
        self.assertEqual(numbers[-1], 41)
        covered = set(numbers) - set(disciplines.DELEGATED) - set(disciplines.TEXT_RULES)
        # 其余条目由构建期/人工评审覆盖（如 golden 重录、跨端 diff=0 对拍），
        # 门禁不假装能替代它们；这里只保证编号集合闭合且有明确归属。
        self.assertLessEqual(len(covered), 7)

    def test_existing_gates_still_pass(self) -> None:
        self.assertEqual(disciplines.main(["check_disciplines.py"]), 0)


if __name__ == "__main__":
    unittest.main(verbosity=2)
