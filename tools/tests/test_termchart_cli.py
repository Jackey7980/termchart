#!/usr/bin/env python3

"""termchart-cli（doctor / init / add / vendor）的离线回归测试。

锁住的是「改别人工程不翻车」这条红线，而不是文案：

  1. 标记块注入必须**幂等**：同一份 CMakeLists.txt 注入两次，第二次是
     `unchanged` 而不是追加第二份；
  2. 注入点必须在 `project()` 之后：插在文件末尾会让用户的
     `add_executable` 出现在 termchart 目标之前（FetchContent 的 target 还不存在）；
  3. dry-run 一个字节都不许落地；
  4. 覆盖已有文件必须先留 `.bak`；
  5. 单头模式必须**显式要求静态库**——`single_include/termchart.hpp` 只有声明与
     内联实现，缺库时 CMake 要当场报错，而不是留到链接期；
  6. 生成物里不许残留 `@@PLACEHOLDER@@`。

运行：
    python tools/tests/test_termchart_cli.py            # 非零退出即失败
    TERMCHART_CLI_E2E=1 python tools/tests/test_termchart_cli.py   # 追加真编译

E2E 部分会真的 `cmake -S/-B` 并编译 termchart 静态库（几分钟），所以默认关闭；
CI 的 guardrails 作业只跑离线部分。
"""

from __future__ import annotations

import io
import os
import pathlib
import sys
import tempfile

_HERE = pathlib.Path(__file__).resolve().parent
sys.path.insert(0, str(_HERE.parent))          # 让 `import termchart_cli` 生效

from termchart_cli import cli                      # noqa: E402
from termchart_cli.log import Log                  # noqa: E402
from termchart_cli.modules import downloader, injector, probe, scaffolder  # noqa: E402
from termchart_cli.project import (                # noqa: E402
    TextFile,
    find_cmake_insert_offset,
    marker_block,
    replace_marker_block,
)

CMAKE_MIN = """cmake_minimum_required(VERSION 3.25)
project(demo CXX)

add_executable(demo src/main.cpp)
"""


# ─────────────────────────────────────────────────────────────────────────────
# 夹具
# ─────────────────────────────────────────────────────────────────────────────

def _log(tmp: pathlib.Path) -> Log:
    return Log(tmp / ".termchart" / "test.log", color=False, quiet=True, stream=io.StringIO())


def _project(tmp: pathlib.Path, name: str = "proj", *, cmake: str = CMAKE_MIN) -> pathlib.Path:
    root = tmp / name
    (root / "src").mkdir(parents=True)
    (root / "CMakeLists.txt").write_text(cmake, encoding="utf-8", newline="")
    (root / "src" / "main.cpp").write_text("int main() { return 0; }\n", encoding="utf-8")
    return root


# ─────────────────────────────────────────────────────────────────────────────
# 标记块 / 注入点（纯函数）
# ─────────────────────────────────────────────────────────────────────────────

def test_marker_block_is_idempotent():
    text = "project(x CXX)\n"
    body = "add_library(a INTERFACE)"
    once, action = replace_marker_block(text, "t", body)
    assert action == "absent", action
    inserted = text + marker_block("t", body)
    twice, action2 = replace_marker_block(inserted, "t", body)
    assert action2 == "unchanged", action2
    assert twice == inserted


def test_marker_block_replaces_instead_of_appending():
    original = "project(x CXX)\n\n" + marker_block("t", "old body") + "tail()\n"
    out, action = replace_marker_block(original, "t", "new body")
    assert action == "replaced", action
    assert out.count(">>> t >>>") == 1
    assert "new body" in out and "old body" not in out
    assert out.endswith("tail()\n")


def test_insert_offset_skips_parentheses_inside_comments():
    text = (
        "cmake_minimum_required(VERSION 3.25)\n"
        "# 注释里有括号 ) 和 ( 不能影响配平\n"
        "project(demo VERSION 1.0 LANGUAGES CXX)\n"
        "add_executable(demo src/main.cpp)\n"
    )
    offset = find_cmake_insert_offset(text)
    assert offset is not None
    head = text[:offset]
    assert head.rstrip().endswith(")"), head
    assert "add_executable" not in head, head


def test_textfile_preserves_crlf_and_bom():
    with tempfile.TemporaryDirectory() as td:
        path = pathlib.Path(td) / "CMakeLists.txt"
        path.write_bytes(b"\xef\xbb\xbfproject(x CXX)\r\n")
        tf = TextFile.read(path)
        assert tf.bom and tf.newline == "\r\n"
        tf.write(tf.text + "add_executable(x a.cpp)\n")
        raw = path.read_bytes()
        assert raw.startswith(b"\xef\xbb\xbf")
        assert b"\r\n" in raw and b"\n\n" not in raw


# ─────────────────────────────────────────────────────────────────────────────
# init
# ─────────────────────────────────────────────────────────────────────────────

def test_init_all_dep_modes_render_clean():
    with tempfile.TemporaryDirectory() as td:
        tmp = pathlib.Path(td)
        for deps in scaffolder.VALID_DEPS:
            root = tmp / f"init-{deps}"
            with _log(tmp) as log:
                result = scaffolder.scaffold(root, deps=deps, dry_run=False, force=False, log=log)
            for name in ("CMakeLists.txt", "src/main.cpp", "README.md", "build.sh"):
                assert (root / name).is_file(), f"{deps}: 缺 {name}"
            for path in root.rglob("*"):
                if path.suffix in (".txt", ".md", ".cpp", ".sh", ".bat", ".hpp") or path.name == "build.sh":
                    body = path.read_text(encoding="utf-8", errors="replace")
                    assert "@@" not in body, f"{deps}: {path.name} 残留占位符"
            assert result.created


def test_init_header_mode_includes_single_header_only():
    with tempfile.TemporaryDirectory() as td:
        tmp = pathlib.Path(td)
        root = tmp / "hdr"
        with _log(tmp) as log:
            scaffolder.scaffold(root, deps="header", log=log)
        main_cpp = (root / "src" / "main.cpp").read_text(encoding="utf-8")
        assert '#include "termchart.hpp"' in main_cpp
        assert "termchart/api/" not in main_cpp, "单头模式不该 include 分模块头（那些文件没被拷过去）"


def test_init_header_mode_fetches_library_so_it_compiles():
    with tempfile.TemporaryDirectory() as td:
        tmp = pathlib.Path(td)
        root = tmp / "hdr"
        with _log(tmp) as log:
            scaffolder.scaffold(root, deps="header", log=log)
        cmake = (root / "CMakeLists.txt").read_text(encoding="utf-8")
        # 单头只有声明：必须配一个真库，否则生成的工程一定链不上
        assert "FetchContent_Declare(termchart" in cmake
        assert "termchart_single_header" in cmake
        assert "BEFORE" in cmake, "单头必须抢在库的 include/ 之前被解析"
        assert "target_link_libraries(termchart_single_header INTERFACE termchart::termchart)" in cmake


def test_init_refuses_xmake():
    with tempfile.TemporaryDirectory() as td:
        tmp = pathlib.Path(td)
        with _log(tmp) as log:
            try:
                scaffolder.scaffold(tmp / "x", build="xmake", log=log)
            except ValueError as exc:
                assert "cmake" in str(exc)
            else:
                raise AssertionError("xmake 无 xrepo 包，必须拒绝而不是生成跑不通的配置")


def test_init_force_backs_up_existing_files():
    with tempfile.TemporaryDirectory() as td:
        tmp = pathlib.Path(td)
        root = tmp / "proj"
        with _log(tmp) as log:
            scaffolder.scaffold(root, log=log)
            (root / "CMakeLists.txt").write_text("changed\n", encoding="utf-8")
            scaffolder.scaffold(root, log=log, force=True)
        assert (root / "CMakeLists.txt.bak").is_file(), "覆盖前必须留 .bak"
        assert "changed" in (root / "CMakeLists.txt.bak").read_text(encoding="utf-8")


def test_init_dry_run_writes_nothing():
    with tempfile.TemporaryDirectory() as td:
        tmp = pathlib.Path(td)
        root = tmp / "dry"
        with _log(tmp) as log:
            result = scaffolder.scaffold(root, dry_run=True, log=log)
        assert result.created, "dry-run 也要报告将要创建什么"
        assert not root.exists() or not any(root.iterdir()), "dry-run 不许可落盘"


# ─────────────────────────────────────────────────────────────────────────────
# add
# ─────────────────────────────────────────────────────────────────────────────

def test_add_fetchcontent_is_idempotent():
    with tempfile.TemporaryDirectory() as td:
        tmp = pathlib.Path(td)
        root = _project(tmp)
        with _log(tmp) as log:
            info = probe.probe_dir(root)
            plan = injector.build_plan(root, info, mode="fetchcontent", log=log)
            assert not plan.empty()
            injector.apply_plan(plan, log)
            first = (root / "CMakeLists.txt").read_text(encoding="utf-8")

            plan2 = injector.build_plan(root, info, mode="fetchcontent", log=log)
            assert plan2.empty(), "第二次运行不应该再产生改动"
        second = (root / "CMakeLists.txt").read_text(encoding="utf-8")
        assert first == second
        assert first.count(">>> termchart-cli >>>") == 1


def test_add_dry_run_does_not_touch_file():
    with tempfile.TemporaryDirectory() as td:
        tmp = pathlib.Path(td)
        root = _project(tmp)
        before = (root / "CMakeLists.txt").read_bytes()
        with _log(tmp) as log:
            info = probe.probe_dir(root)
            plan = injector.build_plan(root, info, mode="fetchcontent", log=log, dry_run=True)
            injector.apply_plan(plan, log, dry_run=True)
        assert (root / "CMakeLists.txt").read_bytes() == before


def test_add_header_mode_demands_library():
    with tempfile.TemporaryDirectory() as td:
        tmp = pathlib.Path(td)
        root = _project(tmp)
        with _log(tmp) as log:
            info = probe.probe_dir(root)
            plan = injector.build_plan(root, info, mode="header", log=log)
            injector.apply_plan(plan, log)
        cmake = (root / "CMakeLists.txt").read_text(encoding="utf-8")
        assert "TERMCHART_LIB_DIR" in cmake
        assert (root / "third_party" / "termchart" / "termchart.hpp").is_file()


def test_add_xmake_injects_include_dir():
    with tempfile.TemporaryDirectory() as td:
        tmp = pathlib.Path(td)
        root = _project(tmp, cmake="")
        (root / "CMakeLists.txt").unlink()
        (root / "xmake.lua").write_text('target("demo")\n    set_kind("binary")\n', encoding="utf-8")
        with _log(tmp) as log:
            info = probe.probe_dir(root)
            plan = injector.build_plan(root, info, mode="auto", log=log)
            injector.apply_plan(plan, log)
        lua = (root / "xmake.lua").read_text(encoding="utf-8")
        assert "add_includedirs" in lua
        assert "-- >>> termchart-cli >>>" in lua


def test_add_vcpkg_writes_overlay_port():
    with tempfile.TemporaryDirectory() as td:
        tmp = pathlib.Path(td)
        root = _project(tmp)
        (root / "vcpkg.json").write_text('{"name": "demo", "version": "0.1.0"}\n', encoding="utf-8")
        with _log(tmp) as log:
            info = probe.probe_dir(root)
            plan = injector.build_plan(root, info, mode="vcpkg", log=log)
            assert not plan.empty(), "有 vcpkg.json 时应该真的写 overlay port"
            injector.apply_plan(plan, log)
        manifest = (root / "vcpkg.json").read_text(encoding="utf-8")
        assert '"termchart"' in manifest and "overlay-ports" in manifest
        portfile = (root / "vcpkg-ports" / "termchart" / "portfile.cmake").read_text(encoding="utf-8")
        assert "vcpkg_from_git" in portfile
        assert "${SOURCE_PATH}" in portfile, "portfile 里的 CMake 变量不能被占位符替换吃掉"
        assert (root / "vcpkg-ports" / "termchart" / "vcpkg.json").is_file()


def test_add_vcpkg_without_manifest_degrades_loudly():
    with tempfile.TemporaryDirectory() as td:
        tmp = pathlib.Path(td)
        root = _project(tmp)
        with _log(tmp) as log:
            info = probe.probe_dir(root)
            plan = injector.build_plan(root, info, mode="vcpkg", log=log)
        assert plan.degraded, "没有 vcpkg.json 时不能假装成功"
        assert any("vcpkg.json" in note for note in plan.notes)


def test_add_conan_writes_recipe_and_requires():
    with tempfile.TemporaryDirectory() as td:
        tmp = pathlib.Path(td)
        root = _project(tmp)
        (root / "conanfile.txt").write_text("[requires]\n\n[generators]\nCMakeDeps\n", encoding="utf-8")
        with _log(tmp) as log:
            info = probe.probe_dir(root)
            plan = injector.build_plan(root, info, mode="conan", log=log)
            injector.apply_plan(plan, log)
        recipe = (root / "conan" / "recipes" / "termchart" / "conanfile.py").read_text(encoding="utf-8")
        assert "conan_data" in recipe
        assert '{{"shared"' not in recipe, "conanfile.py 不许残留被 format 转义的双花括号"
        assert '"shared": [True, False]' in recipe
        requires = (root / "conanfile.txt").read_text(encoding="utf-8")
        assert "termchart/1.0.0" in requires.split("[generators]")[0], requires


# ─────────────────────────────────────────────────────────────────────────────
# vendor
# ─────────────────────────────────────────────────────────────────────────────

def test_vendor_copies_local_single_header_and_repeats_cleanly():
    with tempfile.TemporaryDirectory() as td:
        tmp = pathlib.Path(td)
        dest = tmp / "third_party" / "termchart"
        with _log(tmp) as log:
            header = downloader.ensure_single_header(dest, log=log)
            assert header is not None and header.is_file()
            size = header.stat().st_size
            again = downloader.ensure_single_header(dest, log=log)
            assert again is not None and again.stat().st_size == size
        assert not (dest / "termchart.hpp.bak").exists(), "内容相同不该产生备份"


# ─────────────────────────────────────────────────────────────────────────────
# doctor / cli 出口
# ─────────────────────────────────────────────────────────────────────────────

def test_doctor_reports_json_and_exit_code():
    with tempfile.TemporaryDirectory() as td:
        tmp = pathlib.Path(td)
        with _log(tmp) as log:
            report = probe.run_doctor(tmp, log=log, compile_check=False)
        payload = probe.report_json(report)
        assert '"status"' in payload
        assert probe.doctor_exit_code(report) in (0, 1)
        assert report.findings, "至少要报告编译器/CMake 的存在性"


def test_cli_dispatch_handles_new_subcommands():
    for sub in cli.SUBCOMMANDS:
        assert sub in cli._HANDLERS, sub
    parser = cli.build_parser()
    args = parser.parse_args(["init", "x", "--deps", "header", "--yes"])
    assert args.deps == "header" and args.yes
    args = parser.parse_args(["add", "--mode", "vcpkg", "--dry-run"])
    assert args.mode == "vcpkg" and args.dry_run


# ─────────────────────────────────────────────────────────────────────────────
# E2E（默认关闭）：真的 configure + build 一次脚手架产物
# ─────────────────────────────────────────────────────────────────────────────

def _run(cmd: list[str], cwd: pathlib.Path) -> tuple[int, str]:
    import subprocess

    proc = subprocess.run(cmd, cwd=str(cwd), capture_output=True, text=True)
    return proc.returncode, (proc.stdout + proc.stderr)


def test_e2e_header_scaffold_compiles():
    if os.environ.get("TERMCHART_CLI_E2E") != "1":
        print("  skip: 设置 TERMCHART_CLI_E2E=1 才跑真编译")
        return
    repo = downloader.repo_root()
    assert repo is not None, "E2E 要求在 termchart 仓库里运行"

    with tempfile.TemporaryDirectory() as td:
        tmp = pathlib.Path(td)
        root = tmp / "e2e-header"
        with _log(tmp) as log:
            scaffolder.scaffold(root, deps="header", log=log)
            header = downloader.ensure_single_header(
                root / injector.HEADER_DIR, log=log, from_path=repo / "single_include" / "termchart.hpp"
            )
            assert header is not None
        code, out = _run(
            ["cmake", "-S", ".", "-B", "build", "-G", "Ninja",
             f"-DFETCHCONTENT_SOURCE_DIR_TERMCHART={repo.as_posix()}"],
            root,
        )
        assert code == 0, f"configure 失败：\n{out[-2000:]}"
        code, out = _run(["cmake", "--build", "build"], root)
        assert code == 0, f"build 失败：\n{out[-2000:]}"


# ─────────────────────────────────────────────────────────────────────────────

def main() -> int:
    tests = [
        test_marker_block_is_idempotent,
        test_marker_block_replaces_instead_of_appending,
        test_insert_offset_skips_parentheses_inside_comments,
        test_textfile_preserves_crlf_and_bom,
        test_init_all_dep_modes_render_clean,
        test_init_header_mode_includes_single_header_only,
        test_init_header_mode_fetches_library_so_it_compiles,
        test_init_refuses_xmake,
        test_init_force_backs_up_existing_files,
        test_init_dry_run_writes_nothing,
        test_add_fetchcontent_is_idempotent,
        test_add_dry_run_does_not_touch_file,
        test_add_header_mode_demands_library,
        test_add_xmake_injects_include_dir,
        test_add_vcpkg_writes_overlay_port,
        test_add_vcpkg_without_manifest_degrades_loudly,
        test_add_conan_writes_recipe_and_requires,
        test_vendor_copies_local_single_header_and_repeats_cleanly,
        test_doctor_reports_json_and_exit_code,
        test_cli_dispatch_handles_new_subcommands,
        test_e2e_header_scaffold_compiles,
    ]
    failures = 0
    for test in tests:
        try:
            test()
            print(f"  ok: {test.__name__}")
        except AssertionError as exc:
            failures += 1
            print(f"  FAIL: {test.__name__}: {exc}")
        except Exception as exc:  # noqa: BLE001 —— 工具链错误也要报成用例失败
            failures += 1
            print(f"  ERROR: {test.__name__}: {type(exc).__name__}: {exc}")
    if failures:
        print(f"termchart_cli: {failures} 失败")
        return 1
    print("termchart_cli: 全部通过")
    return 0


if __name__ == "__main__":
    sys.exit(main())
