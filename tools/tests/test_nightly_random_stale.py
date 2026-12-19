#!/usr/bin/env python3
"""nightly 随机对拍的回归：中间产物必须清理，probe 参数顺序必须与固定矩阵一致。

seed=17368073061402838598 曾暴露两处假失败：
  * verify_hevc_tu_sizes 的 recon dump 残留被当成"本次重建"（90/96 假失败）；
  * verify_av1_minimal 的 subpel probe 参数顺序错位（DECODE_FAIL）。
本测试静态守这两条不变量，防止改回去。
"""
from __future__ import annotations

import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]


class NightlyRandomTest(unittest.TestCase):
    def test_hevc_recon_dumps_cleaned(self) -> None:
        source = (ROOT / "tools" / "verify_hevc_tu_sizes.py").read_text(encoding="utf-8")
        self.assertIn("unlink(missing_ok=True)", source,
                      "HEVC 随机用例未清理旧 recon dump，会复现 90/96 假失败")
        self.assertGreaterEqual(source.count("unlink(missing_ok=True)"), 3,
                                "三处 encode_decode 路径都要清理 recon dump")

    def test_av1_random_cases_clean_all_artifacts(self) -> None:
        source = (ROOT / "tools" / "verify_av1_minimal.py").read_text(encoding="utf-8")
        self.assertIn("for stale in (ivf, expected, yuv):", source,
                      "AV1 随机用例只清 yuv 会让 ivf/expected 残留")

    def test_av1_subpel_arg_order(self) -> None:
        source = (ROOT / "tools" / "verify_av1_minimal.py").read_text(encoding="utf-8")
        self.assertIn('str(mx), str(my), str(ivf),\n                     str(expected), "0", str(filt)',
                      source, "subpel probe 参数顺序与固定矩阵不一致")


if __name__ == "__main__":
    unittest.main(verbosity=2)
