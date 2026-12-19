#!/usr/bin/env python3
"""生成组件"非空壳"的离线回归（741 头）：每个头必须有真实语义，不是占位。

widget/app 头必须写出带 type/key/flags/role 的 NodeDesc；端口头必须写出
能力位、降级路径与生命周期三态。禁止出现空 `NodeDesc()` 或只有句柄的旧壳。
"""
from __future__ import annotations

import sys
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))

from gen_components import outputs  # noqa: E402


class FilledComponentsTest(unittest.TestCase):
    def test_all_generated_components_are_filled(self) -> None:
        files = outputs()
        self.assertGreaterEqual(len(files), 741)
        empty_desc: list[str] = []
        empty_face: list[str] = []
        for path in files:
            text = path.read_text(encoding="utf-8")
            rel = path.relative_to(ROOT).as_posix()
            if "由 tools/gen_components.py 生成" not in text[:400]:
                self.fail(f"生成头缺来源标记：{rel}")
            if "NodeDesc kDesc[1] = { ::termchart::widget::NodeDesc() }" in text:
                empty_desc.append(rel)
            if "只持 NodeHandle 并暴露注册名" in text:
                empty_face.append(rel)
            if "kDesc" in text:
                for field in ("d.type =", "d.key =", "d.flags =", "d.a11y.role ="):
                    self.assertIn(field, text, f"{rel} 描述树未填 {field}")
            if "capabilities()" in text:
                for field in ("enum class State", "fallback()", "activate()", "degrade()"):
                    self.assertIn(field, text, f"{rel} 端口壳未填 {field}")
        self.assertEqual(empty_desc, [], "仍存在空 NodeDesc 壳")
        self.assertEqual(empty_face, [], "仍存在只持句柄的端口壳")


if __name__ == "__main__":
    unittest.main(verbosity=2)
