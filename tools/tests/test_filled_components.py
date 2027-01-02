"""test_filled_components.py —— 保留面填实状态（v0.5k 重写）。

§17.34.4："填满"的判据是每条语义有对应用例。本测试对保留面 12 个文件做
最低限度对账：文件存在、非壳（有业务方法标记）、并且 P2 的对应用例文件
在 tests/ 里可找到。
"""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]

KEPT = [
    "include/termchart/widget/behavior/common.hpp",
    "include/termchart/widget/behavior/continuous.hpp",
    "include/termchart/widget/behavior/discrete.hpp",
    "include/termchart/widget/behavior/table.hpp",
    "include/termchart/widget/behavior/tree.hpp",
    "include/termchart/widget/behavior/text_edit.hpp",
    "include/termchart/widget/behavior/chart.hpp",
    "include/termchart/widget/behavior/push.hpp",
    "include/termchart/widget/behavior/container.hpp",
    "include/termchart/widget/contract.hpp",
    "include/termchart/node_handle.hpp",
    "include/termchart/widget/behavior.hpp",
]


def test_kept_files_have_real_bodies():
    for rel in KEPT:
        text = (ROOT / rel).read_text(encoding="utf-8")
        assert "手工填实" not in text, f"{rel} 仍是壳注释"
        assert ("void build(" in text or "class " in text or "struct " in text), rel


def test_behavior_semantics_have_tests():
    for marker in ("ContinuousBehavior", "TableBehavior", "TreeBehavior",
                   "TextEditBehavior", "ChartBehavior", "PushBehavior",
                   "ContainerBehavior", "DiscreteBehavior"):
        found = any(marker in p.read_text(encoding="utf-8")
                    for p in (ROOT / "tests" / "unit" / "widget").glob("test_*.cpp"))
        assert found, f"Behavior {marker} 缺对应用例"
