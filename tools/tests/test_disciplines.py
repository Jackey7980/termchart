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
        # S15.4 收口：21 条编号**全部**有可执行检查（委托脚本 / 文本规则 /
        # 结构性文件断言），不再有"编号存在但无检查"的挂名条目。
        self.assertEqual(set(numbers) - disciplines.covered_numbers(), set())

    def test_missing_rules_have_real_checks(self) -> None:
        # 原先挂空的六条现在必须有断言：多作用域文本规则或必需文件。
        for number in (28, 36, 37, 38, 39, 40):
            self.assertIn(number, disciplines.covered_numbers())
        self.assertTrue(any(n == 28 for n, _, _, _ in disciplines.MULTI_RULES))
        self.assertEqual(disciplines.run_required_files(), [])

    def test_existing_gates_still_pass(self) -> None:
        self.assertEqual(disciplines.main(["check_disciplines.py"]), 0)


if __name__ == "__main__":
    unittest.main(verbosity=2)
