#!/usr/bin/env python3
"""check_doc_coverage.py 自测：夹具覆盖率 M/N、脚本输出、耦合锁与棘轮。"""
from __future__ import annotations

import importlib.util
import json
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
TOOLS = ROOT / "tools"
sys.path.insert(0, str(TOOLS))

spec = importlib.util.spec_from_file_location("check_doc_coverage", TOOLS / "check_doc_coverage.py")
cdc = importlib.util.module_from_spec(spec)
spec.loader.exec_module(cdc)

# 4 个公开声明，2 个已文档（宽松口径），其中 1 个是 Doxygen 严格注释。
FIXTURE = """\
// 夹具：4 个声明，2 个有注释
#ifndef TC_FIXTURE_HPP
#define TC_FIXTURE_HPP

/// \\brief 有文档的结构体
struct DocStruct { int x; };

// 行注释也算宽松口径的已文档
int doc_fn_a(int x);

int undocumented_fn_b();

struct UndocumentedStruct {};
#endif
"""


def test_fixture_coverage_is_m_over_n():
    with tempfile.TemporaryDirectory() as d:
        p = Path(d) / "fixture.hpp"
        p.write_text(FIXTURE, encoding="utf-8")
        st = cdc.analyze(p)
    assert st == {"total": 4, "documented": 2, "strict": 1}, st
    files = {"termchart/api/fixture.hpp": st}
    report = cdc.render_report(files)
    assert "声明 **4** 个" in report and "已文档 **2**（50.0%）" in report, report
    assert "| api | 1 | 4 | 2 | 50.0% | 1 |" in report, report


def test_script_runs_and_reports_output():
    import os
    env = dict(os.environ, PYTHONIOENCODING="utf-8")
    proc = subprocess.run(
        [sys.executable, str(TOOLS / "check_doc_coverage.py")],
        cwd=ROOT, capture_output=True, text=True, encoding="utf-8", errors="replace",
        env=env,
    )
    assert proc.returncode == 0, proc.stdout + proc.stderr
    assert "文档覆盖率：" in proc.stdout, proc.stdout
    assert "严格口径" in proc.stdout, proc.stdout


def test_doxyfile_coupling_lock():
    original = cdc.DOXYFILE
    with tempfile.TemporaryDirectory() as d:
        conf = Path(d) / "Doxyfile"
        try:
            cdc.DOXYFILE = conf
            conf.write_text("WARN_AS_ERROR = YES\nWARN_IF_UNDOCUMENTED = NO\n", encoding="utf-8")
            assert cdc.check_doxyfile_coupling() == []
            conf.write_text("WARN_AS_ERROR = YES\nWARN_IF_UNDOCUMENTED = YES\n", encoding="utf-8")
            problems = cdc.check_doxyfile_coupling()
            assert problems and "Doxygen 配置互斥" in problems[0], problems
        finally:
            cdc.DOXYFILE = original


def test_baseline_ratchet():
    original = cdc.BASELINE
    with tempfile.TemporaryDirectory() as d:
        base = Path(d) / "baseline.json"
        try:
            cdc.BASELINE = base
            base.write_text(json.dumps({
                "files": {
                    "termchart/api/fixture.hpp": {
                        "total": 3, "documented": 3, "undocumented": 0, "strict": 0,
                    }
                }
            }), encoding="utf-8")
            probs = cdc.check_against_baseline(
                {"termchart/api/fixture.hpp": {"total": 4, "documented": 2, "strict": 0}}
            )
            assert any("文档回退" in p for p in probs), probs
            base.write_text(json.dumps({"files": {}}), encoding="utf-8")
            probs = cdc.check_against_baseline(
                {"termchart/api/new.hpp": {"total": 1, "documented": 0, "strict": 0}}
            )
            assert any("新增头文件未达标" in p for p in probs), probs
        finally:
            cdc.BASELINE = original


def main() -> int:
    tests = [v for k, v in sorted(globals().items()) if k.startswith("test_")]
    for t in tests:
        t()
        print(f"ok  {t.__name__}")
    print(f"all {len(tests)} check_doc_coverage tests passed")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
