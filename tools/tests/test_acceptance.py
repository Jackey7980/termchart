#!/usr/bin/env python3
"""§7 二十一组验收的离线回归：编号闭合、绑定非空、无二进制时明确拒绝。"""
from __future__ import annotations

import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))

import check_acceptance as acceptance  # noqa: E402
import check_design_points as design  # noqa: E402


class AcceptanceTest(unittest.TestCase):
    def test_twenty_one_cases_closed(self) -> None:
        numbers = acceptance.rule_numbers()
        self.assertEqual(numbers, list(range(1, 22)))

    def test_each_case_binds_real_checks(self) -> None:
        for number, (title, checks) in acceptance.CASES.items():
            self.assertTrue(title, f"7.{number} 缺标题")
            self.assertGreater(len(checks), 0, f"7.{number} 未绑定检查")
            for check in checks:
                self.assertTrue(check.startswith(("py:", "case:")),
                                f"7.{number} 未知检查 {check}")
                if check.startswith("py:"):
                    self.assertTrue((ROOT / check[3:].split()[0]).is_file(),
                                    f"7.{number} 脚本不存在 {check}")

    def test_design_points_groups_closed(self) -> None:
        self.assertEqual(len(design.GROUPS), 7)
        self.assertEqual(sum(len(v) for v in design.GROUPS.values()), 50)
        for group, checks in design.GROUPS.items():
            self.assertTrue(checks, group)

    def test_missing_binary_is_reported(self) -> None:
        problems = acceptance.run_case(1, None)
        self.assertEqual(problems, [])  # 7.1 全静态，不需要二进制
        problems = acceptance.run_case(2, None)
        self.assertTrue(any("--binary" in p for p in problems))


if __name__ == "__main__":
    unittest.main(verbosity=2)
