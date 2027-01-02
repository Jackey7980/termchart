"""test_gen_components.py —— P0 出口机检自测（v0.5k 重写）。

壳清单验证器随 447 个壳退役；现在验证的是"注册面 = 0"机检本身可用，
以及保留面文件真实存在（R-D5：机检不许空转）。
"""
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))

import gen_components  # noqa: E402


def test_p0_exit_check_passes():
    assert gen_components.main() == 0


def test_kept_files_exist():
    assert gen_components.kept_present() == []


def test_patterns_cover_the_three_registration_surfaces():
    assert any("kit" in p for p in gen_components.PATTERNS)
    assert any("TERMCHART_WIDGET_COMPONENT(" in p for p in gen_components.PATTERNS)
    assert any("ComponentIdentity" in p for p in gen_components.PATTERNS)
