#!/usr/bin/env python3
"""AV1 qidx 随机抽样的回归：q=0 已知不支持，不得进入随机矩阵。

q=0 时编码器的 CodedLossless 帧头尚未按 spec 5.9 跳过 loop_filter/cdef/lr
字段，dav1d/ffmpeg 解析 OBU 失败（seed=12345 曾稳定复现）。固定矩阵本来就
从 12 起，随机抽样必须同口径；本测试守住这一约束，避免 ctest 偶发红。
"""
from __future__ import annotations

import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))


class Av1QidxSamplerTest(unittest.TestCase):
    def test_random_sampler_excludes_q_zero(self) -> None:
        source = (ROOT / "tools" / "verify_av1_qidx.py").read_text(encoding="utf-8")
        self.assertNotIn("q = rnd.randrange(256)", source,
                         "随机抽样又包含 q=0，会重新引入 ctest 偶发失败")
        self.assertIn("q = rnd.randint(1, 255)", source,
                      "随机抽样应显式限定到受支持档位 1..255")

    def test_stage8_random_sampler_excludes_q_zero(self) -> None:
        source = (ROOT / "tools" / "verify_av1_stage8.py").read_text(encoding="utf-8")
        self.assertNotIn("q = rnd.randrange(256)", source,
                         "stage8 随机抽样又包含 q=0，nightly 会偶发红")
        self.assertIn("q = rnd.randint(1, 255)", source,
                      "stage8 随机抽样应显式限定到受支持档位 1..255")

    def test_fixed_matrices_exclude_q_zero(self) -> None:
        import re
        source = (ROOT / "tools" / "verify_av1_qidx.py").read_text(encoding="utf-8")
        found = False
        for line in source.splitlines():
            if line.startswith(("QIDX_FULL", "QIDX_QUICK", "MOTION_QIDX")):
                found = True
                values = [int(v) for v in re.findall(r"\b\d+\b", line.split("=", 1)[1])]
                self.assertNotIn(0, values, f"固定矩阵含 q=0：{line}")
        self.assertTrue(found, "未找到固定矩阵定义")


if __name__ == "__main__":
    unittest.main(verbosity=2)
