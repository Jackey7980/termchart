#!/usr/bin/env python3
"""gen_api_docs.py 回归测试：层号表解析不再被注释里的括号截断。"""
from __future__ import annotations

import importlib.util
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TOOLS = ROOT / "tools"
sys.path.insert(0, str(TOOLS))

spec = importlib.util.spec_from_file_location("gen_api_docs", TOOLS / "gen_api_docs.py")
gen_api_docs = importlib.util.module_from_spec(spec)
spec.loader.exec_module(gen_api_docs)


def test_module_layers_not_truncated_by_comment_parentheses():
    layers = gen_api_docs.module_layers()
    assert layers["core"] == 0, layers
    assert layers["io"] == 2, layers
    assert layers["ingest"] == 3, layers
    for name in ("color", "scene", "chart", "gui", "api", "autoviz"):
        assert name in layers, f"层号表被截断：缺少 {name}"
    assert layers["gui"] == 22, layers
    assert layers["api"] == 21, layers


def test_module_layers_strips_comment_parens_in_synthetic_cmake():
    original = gen_api_docs.MODULES_CMAKE
    with tempfile.TemporaryDirectory() as d:
        p = Path(d) / "Modules.cmake"
        p.write_text(
            'set(TERMCHART_MODULE_LAYERS\n'
            '    "core=0"\n'
            '    "io=2"    # L02：只依赖 core/util；注意 io(L2) 注释里有右括号\n'
            '    "ingest=3" # L03：见 ingest(3)\n'
            ')\n',
            encoding="utf-8",
        )
        try:
            gen_api_docs.MODULES_CMAKE = p
            layers = gen_api_docs.module_layers()
        finally:
            gen_api_docs.MODULES_CMAKE = original
    assert layers == {"core": 0, "io": 2, "ingest": 3}, layers


def test_fixture_header_with_paren_comment_parses():
    fixture = ROOT / "tests" / "fixtures" / "layer_parse_io_l2.hpp"
    assert fixture.is_file(), fixture
    doc, decls = gen_api_docs.parse_header(fixture)
    assert any("io(L2)" in line for line in doc), doc
    assert any("layer_parse_fixture" in d for d in decls), decls


def test_gen_api_docs_check_passes():
    proc = subprocess.run(
        [sys.executable, str(TOOLS / "gen_api_docs.py"), "--check"],
        cwd=ROOT, capture_output=True, text=True, encoding="utf-8", errors="replace",
    )
    assert proc.returncode == 0, proc.stdout + proc.stderr


def main() -> int:
    tests = [v for k, v in sorted(globals().items()) if k.startswith("test_")]
    for t in tests:
        t()
        print(f"ok  {t.__name__}")
    print(f"all {len(tests)} gen_api_docs tests passed")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
