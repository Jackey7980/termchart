#!/usr/bin/env python3
"""golden_relock / concept_diff 的离线回归。

锁的是规格 1.6.4 的八条退出码与安全性质——这些性质靠"跑一次真的 relock"是测不出来的：
  * 前置校验失败 / 重录失败时**一个字节都不写**；
  * 内容未变的 golden 不重写正文（diff 为零），只推进 meta 版本；
  * 原子写：全部成功才 rename，中途不留半份 golden、不留 .tmp；
  * 幂等：同一对版本第二次跑是"已经做过"而不是静默成功；
  * CI 只读模式能抓出指纹漂移与缺失的 breaks 迁移说明。

全程在 tempdir 里跑，不碰仓库的 docs/ 与 tests/golden/。
"""
from __future__ import annotations

import json
import os
import pathlib
import subprocess
import sys
import tempfile
import textwrap
import unittest

_HERE = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(_HERE.parent))

import golden_relock as gr  # noqa: E402
import concept_diff as cd  # noqa: E402

CONCEPTS_V1 = """\
[C-02]
name = "dirty"
version = 1
semantics = "内容已修改"
values = ["clean", "content"]
breaks = false
since = "v3.3"
"""

CONCEPTS_V2 = CONCEPTS_V1.replace("version = 1", "version = 2").replace(
    'values = ["clean", "content"]', 'values = ["clean", "content", "meta"]')

RERUN = """\
import os
import pathlib
import sys

out, golden = pathlib.Path(sys.argv[1]), pathlib.Path(sys.argv[2])
if os.environ.get("FAKE_RERUN_FAIL"):
    sys.exit(7)
rel = str(golden).replace(chr(92), "/").split("tests/golden/", 1)[-1]
source = pathlib.Path(os.environ["FAKE_SOURCE_DIR"]) / rel
if not source.is_file():
    sys.exit(9)
target = out / rel
target.parent.mkdir(parents=True, exist_ok=True)
target.write_bytes(source.read_bytes())
"""


class RelockTest(unittest.TestCase):
    def setUp(self) -> None:
        self.tmp = tempfile.TemporaryDirectory(prefix="termchart-relock-test-")
        self.root = pathlib.Path(self.tmp.name)
        (self.root / "docs").mkdir()
        (self.root / "tests" / "golden").mkdir(parents=True)
        (self.root / "src").mkdir()
        self.rerun = self.root / "rerun.py"
        self.rerun.write_text(RERUN, encoding="utf-8")
        self.source = self.root / "source"
        (self.source / "g").mkdir(parents=True)
        self.old_gr_repo, self.old_gr_concepts, self.old_gr_root = (
            gr.REPO, gr.CONCEPTS_FILE, gr.DEFAULT_ROOT)
        gr.REPO = self.root
        gr.CONCEPTS_FILE = self.root / "docs" / "concepts.toml"
        gr.DEFAULT_ROOT = self.root / "tests" / "golden"

    def tearDown(self) -> None:
        gr.REPO, gr.CONCEPTS_FILE, gr.DEFAULT_ROOT = (
            self.old_gr_repo, self.old_gr_concepts, self.old_gr_root)
        self.tmp.cleanup()

    def concepts(self, text: str) -> None:
        gr.CONCEPTS_FILE.write_text(text, encoding="utf-8")

    def golden(self, name: str, content: str, version: int = 1,
               concept: str = "C-02") -> pathlib.Path:
        path = self.root / "tests" / "golden" / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(content, encoding="utf-8")
        meta = path.with_name(path.name + ".meta.json")
        meta.write_text(json.dumps({
            "concepts": {concept: version},
            "case": {"fixture": name, "input": "fake.cpp", "size": [8, 2],
                     "capabilities": {"color": "truecolor"}},
        }, ensure_ascii=False, indent=2), encoding="utf-8")
        return path

    def source_for(self, name: str, content: str) -> None:
        path = self.source / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(content, encoding="utf-8")

    def run_relock(self, *extra: str, env: dict | None = None) -> int:
        environ = dict(os.environ, FAKE_SOURCE_DIR=str(self.source))
        environ.update(env or {})
        saved = dict(os.environ)
        os.environ.clear()
        os.environ.update(environ)
        try:
            return gr.main(["--concept", "C-02", "--from", "1", "--to", "2",
                            "--root", str(self.root / "tests" / "golden"),
                            "--rerun", json.dumps([sys.executable, str(self.rerun)]), *extra])
        finally:
            os.environ.clear()
            os.environ.update(saved)

    def meta(self, path: pathlib.Path) -> dict:
        return json.loads(path.with_name(path.name + ".meta.json").read_text(encoding="utf-8"))

    def test_args_from_ge_to(self) -> None:
        self.concepts(CONCEPTS_V2)
        self.assertEqual(gr.main(["--concept", "C-02", "--from", "2", "--to", "2"]), gr.BAD_ARGS)
        self.assertEqual(gr.main(["--from", "1", "--to", "2"]), gr.BAD_ARGS)
        self.assertEqual(gr.main(["--concept", "C-02", "--from", "1", "--to", "2", "--jobs", "0"]),
                         gr.BAD_ARGS)

    def test_version_mismatch_in_concepts(self) -> None:
        self.concepts(CONCEPTS_V1)  # 当前还是 v1，却请求升到 v2
        self.assertEqual(gr.main(["--concept", "C-02", "--from", "1", "--to", "2"]), gr.BAD_VERSION)
        self.assertEqual(gr.main(["--concept", "C-99", "--from", "1", "--to", "2"]), gr.BAD_VERSION)

    def test_breaks_without_migration_writes_nothing(self) -> None:
        self.concepts(CONCEPTS_V2.replace("breaks = false", "breaks = true"))
        path = self.golden("g/a.txt", "old\n")
        before = path.read_bytes()
        self.assertEqual(self.run_relock(), gr.NO_MIGRATION)
        self.assertEqual(path.read_bytes(), before)
        self.assertEqual(self.meta(path)["concepts"]["C-02"], 1)

    def test_empty_target_and_already_done(self) -> None:
        self.concepts(CONCEPTS_V2)
        self.golden("g/a.txt", "old\n", version=2)
        self.assertEqual(self.run_relock(), gr.EMPTY_TARGET)  # 无报告 = 真的没有

    def test_inconsistent_fingerprint(self) -> None:
        self.concepts(CONCEPTS_V2)
        self.golden("g/a.txt", "old\n", version=3)
        self.assertEqual(self.run_relock(), gr.BAD_FINGERPRINT)

    def test_rerun_failure_writes_nothing(self) -> None:
        self.concepts(CONCEPTS_V2)
        path = self.golden("g/a.txt", "old\n")
        self.source_for("g/a.txt", "new\n")
        self.assertEqual(self.run_relock(env={"FAKE_RERUN_FAIL": "1"}), gr.RERUN_FAILED)
        self.assertEqual(path.read_text(encoding="utf-8"), "old\n")
        self.assertEqual(self.meta(path)["concepts"]["C-02"], 1)
        self.assertFalse(list(self.root.rglob("*.tmp")))

    def test_missing_rerun_artifact_writes_nothing(self) -> None:
        self.concepts(CONCEPTS_V2)
        path = self.golden("g/a.txt", "old\n")
        self.assertEqual(self.run_relock(), gr.RERUN_FAILED)  # source 里没有 g/a.txt
        self.assertEqual(path.read_text(encoding="utf-8"), "old\n")

    def test_changed_and_unchanged_atomic_and_idempotent(self) -> None:
        self.concepts(CONCEPTS_V2)
        changed = self.golden("g/a.txt", "old\n")
        same = self.golden("g/b.txt", "keep\n")
        self.source_for("g/a.txt", "new\n")
        self.source_for("g/b.txt", "keep\n")

        self.assertEqual(self.run_relock(), gr.OK)
        self.assertEqual(changed.read_text(encoding="utf-8"), "new\n")
        self.assertEqual(same.read_text(encoding="utf-8"), "keep\n")
        self.assertEqual(self.meta(changed)["concepts"]["C-02"], 2)
        self.assertEqual(self.meta(same)["concepts"]["C-02"], 2)
        self.assertFalse(list(self.root.rglob("*.tmp")))  # 原子写：无半份残留
        report = self.root / "tests" / "golden" / "_relock" / "C-02_v1_to_2.md"
        self.assertTrue(report.is_file())
        report_text = report.read_text(encoding="utf-8")
        self.assertIn("changed=1", report_text)
        self.assertIn("unchanged=1", report_text)
        self.assertIn("-old", report_text)
        self.assertIn("+new", report_text)

        # 幂等：第二次目标集为空，且报告存在 → "已经做过"。
        self.assertEqual(self.run_relock(), gr.EMPTY_TARGET)

    def test_dry_run_writes_nothing(self) -> None:
        self.concepts(CONCEPTS_V2)
        path = self.golden("g/a.txt", "old\n")
        self.source_for("g/a.txt", "new\n")
        self.assertEqual(self.run_relock("--dry-run"), gr.OK)
        self.assertEqual(path.read_text(encoding="utf-8"), "old\n")
        self.assertEqual(self.meta(path)["concepts"]["C-02"], 1)
        self.assertFalse(list((self.root / "tests" / "golden" / "_relock").glob("*")))

    def test_tolerance_keeps_platform_noise_unchanged(self) -> None:
        self.concepts(CONCEPTS_V2)
        path = self.golden("g/a.txt", "line1\nline2\n")
        meta_path = path.with_name(path.name + ".meta.json")
        meta = self.meta(path)
        meta["case"]["tolerance_lines"] = 2
        meta_path.write_text(json.dumps(meta, ensure_ascii=False, indent=2), encoding="utf-8")
        self.source_for("g/a.txt", "line9\nline2\n")  # 1 行差异，在容差内

        self.assertEqual(self.run_relock(), gr.OK)
        self.assertEqual(path.read_text(encoding="utf-8"), "line1\nline2\n")  # 正文不动
        self.assertEqual(self.meta(path)["concepts"]["C-02"], 2)

    def test_write_io_failure_reports_partial(self) -> None:
        self.concepts(CONCEPTS_V2)
        path = self.golden("g/a.txt", "old\n")
        self.source_for("g/a.txt", "new\n")
        # 让 .tmp 路径成为目录 → write_bytes 抛 OSError，且未触碰正式文件。
        (self.root / "tests" / "golden" / "g" / "a.txt.tmp").mkdir()
        self.assertEqual(self.run_relock(), gr.IO_FAILED)
        self.assertEqual(path.read_text(encoding="utf-8"), "old\n")

    def test_check_detects_drift_and_missing_migration(self) -> None:
        self.concepts(CONCEPTS_V2)
        self.golden("g/a.txt", "old\n", version=1)  # 漂移
        self.assertEqual(gr.main(["--check", "--root", str(self.root / "tests" / "golden")]),
                         gr.BAD_VERSION)

        self.concepts(CONCEPTS_V2.replace("breaks = false", "breaks = true"))
        self.golden("g/a.txt", "old\n", version=2)
        self.assertEqual(gr.main(["--check", "--root", str(self.root / "tests" / "golden")]),
                         gr.BAD_VERSION)  # breaks=true 缺 docs/migrations/C-02_v2.md
        migration = self.root / "docs" / "migrations" / "C-02_v2.md"
        migration.parent.mkdir(parents=True, exist_ok=True)
        migration.write_text("说明：dirty 语义扩展到元数据\n", encoding="utf-8")
        self.assertEqual(gr.main(["--check", "--root", str(self.root / "tests" / "golden")]), gr.OK)
        # 补了迁移说明后写操作也该放行。
        self.source_for("g/a.txt", "old\n")
        self.assertEqual(self.run_relock(), gr.EMPTY_TARGET)  # 已是 v2 → 目标集空


class ConceptDiffTest(unittest.TestCase):
    def test_read_old_decodes_utf8_on_chinese_windows(self) -> None:
        # 中文 Windows 下 subprocess 默认走 GBK；git show 出的中文 concepts.toml
        # 用 GBK 解码会抛 UnicodeDecodeError，工具会崩在只读路径上。
        repo = pathlib.Path(__file__).resolve().parents[2]
        old_root = cd.ROOT
        cd.ROOT = repo
        try:
            text = cd.read_old(False)
            self.assertIn("[C-02]", text)
            self.assertIn("dirty", text)
        finally:
            cd.ROOT = old_root

    def test_scan_finds_markers_and_golden(self) -> None:
        with tempfile.TemporaryDirectory(prefix="termchart-concept-diff-") as name:
            root = pathlib.Path(name)
            header = root / "include" / "termchart" / "widget" / "w.hpp"
            header.parent.mkdir(parents=True)
            header.write_text("// @concept C-02 C-11\nstruct W {};\n", encoding="utf-8")
            meta = root / "tests" / "golden" / "a.txt.meta.json"
            meta.parent.mkdir(parents=True)
            golden = meta.with_name("a.txt")
            golden.write_text("x", encoding="utf-8")
            meta.write_text(json.dumps({"concepts": {"C-02": 1}}), encoding="utf-8")

            old_cd, new_cd = cd.ROOT, cd.CONCEPTS
            cd.ROOT, cd.CONCEPTS = root, root / "docs" / "concepts.toml"
            try:
                (root / "docs").mkdir()
                cd.CONCEPTS.write_text(textwrap.dedent(CONCEPTS_V1), encoding="utf-8")
                code, goldens = cd.scan_code(), cd.scan_golden()
                self.assertIn("include/termchart/widget/w.hpp", code)
                self.assertIn("C-02", code["include/termchart/widget/w.hpp"])
                self.assertIn("tests/golden/a.txt", goldens)
            finally:
                cd.ROOT, cd.CONCEPTS = old_cd, new_cd


if __name__ == "__main__":
    unittest.main(verbosity=2)
