"""脚手架：从空目录生成一个**当场能编译**的 termchart 项目。

刻意的取舍：
  * 模板只做"能跑起来"的最小集合，不预置测试框架 —— 塞进去的 doctest 用户
    八成用不上，还会让 `cmake --build` 多编译一个目标、拖慢第一次体验。
  * CMake 集成片段复用 `injector` 的同一份代码，不在这里再抄一遍 FetchContent
    —— 两份文本早晚会不同步（备份/幂等/dry-run 的行为也会分叉）。
  * 项目名会清洗成合法 CMake target 名；拒绝 `termchart`（会和依赖库的 target 撞名）。
"""

from __future__ import annotations

import datetime
import os
import re
from dataclasses import dataclass, field
from pathlib import Path
from typing import Dict, List, Optional

from ..log import Log
from ..project import backup_file, write_atomic
from . import downloader, injector

TEMPLATES = Path(__file__).resolve().parents[1] / "templates"
PLACEHOLDER = re.compile(r"@@[A-Z_]+@@")

VALID_DEPS = ("fetchcontent", "subdir", "header")


@dataclass
class ScaffoldResult:
    root: Path
    deps: str
    build: str
    created: List[Path] = field(default_factory=list)
    skipped: List[Path] = field(default_factory=list)
    notes: List[str] = field(default_factory=list)
    force: bool = False

    def next_steps(self) -> List[str]:
        cd = f"cd {self.root}"
        return [cd, "cmake -S . -B build -G Ninja", "cmake --build build", "./build/" + self.root.name]


def clean_name(raw: str) -> str:
    name = re.sub(r"[^0-9A-Za-z_]+", "_", raw).strip("_")
    if not name:
        name = "app"
    if name[0].isdigit():
        name = "app_" + name
    return name


def render(template: str, variables: Dict[str, str]) -> str:
    path = TEMPLATES / template
    if not path.is_file():
        raise FileNotFoundError(f"模板缺失：{path}")
    text = path.read_text(encoding="utf-8")
    for key, value in variables.items():
        text = text.replace(f"@@{key}@@", value)
    leftover = PLACEHOLDER.findall(text)
    if leftover:
        raise ValueError(f"模板 {template} 有未替换占位符：{sorted(set(leftover))}")
    return text


def _source_includes() -> str:
    """源码接入的 include 列表：只列真正用到的分模块头。

    刻意不写伞形 `termchart/termchart.hpp` —— 它是"开箱即用最小集"，
    不含 canvas / chart，新手会以为伞形头包打天下。
    """
    return "\n".join(
        [
            '#include "termchart/api/print.hpp"',
            '#include "termchart/api/quick.hpp"',
            '#include "termchart/canvas/canvas.hpp"',
            '#include "termchart/chart/cartesian/line_chart.hpp"',
            '#include "termchart/core/point.hpp"',
            '#include "termchart/render/renderer.hpp"',
        ]
    )


def _subdir_block(source_dir: Path) -> str:
    return f"""\
# termchart 源码目录：生成时写死为本地路径，换机器用 -DTERMCHART_DIR=<新路径> 覆盖。
set(TERMCHART_DIR "{source_dir.as_posix()}" CACHE PATH "termchart 源码根目录")
set(TERMCHART_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(TERMCHART_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(TERMCHART_BUILD_BENCH OFF CACHE BOOL "" FORCE)
if(NOT EXISTS "${{TERMCHART_DIR}}/CMakeLists.txt")
    message(FATAL_ERROR "TERMCHART_DIR 不是 termchart 源码目录：${{TERMCHART_DIR}}\\n"
                        "用 -DTERMCHART_DIR=<path> 指定，或改用 --deps fetchcontent")
endif()
add_subdirectory("${{TERMCHART_DIR}}" "${{CMAKE_BINARY_DIR}}/_termchart" EXCLUDE_FROM_ALL)"""


def _write(path: Path, content: str, result: ScaffoldResult, *, dry_run: bool, log: Log,
           executable: bool = False) -> None:
    if path.exists():
        if not result.force or path.suffix == ".gitkeep":
            result.skipped.append(path)
            if not dry_run:
                log.warn(f"已存在，跳过（不覆盖，加 --force 可覆盖并备份）：{path}")
            return
        if not dry_run:
            backup_file(path, log)
    if dry_run:
        log.step(f"[dry-run] 创建 {path}")
        result.created.append(path)
        return
    write_atomic(path, content.encode("utf-8"))
    if executable:
        try:
            os.chmod(path, 0o755)
        except OSError:
            pass
    log.ok(f"创建 {path}")
    result.created.append(path)


def scaffold(
    root: Path,
    *,
    name: Optional[str] = None,
    build: str = "cmake",
    deps: str = "fetchcontent",
    termchart_dir: Optional[Path] = None,
    ref: str = injector.DEFAULT_REF,
    from_header: Optional[Path] = None,
    dry_run: bool = False,
    force: bool = False,
    log: Log,
) -> ScaffoldResult:
    root = Path(root)
    project = clean_name(name or root.name)
    if project == "termchart":
        project = "termchart_app"
        log.warn("项目名不能叫 termchart（会和依赖库的 CMake target 撞名），已改为 termchart_app")

    if build != "cmake":
        # xmake 没有任何 termchart 包（未发布到 xrepo），单头又必须链静态库 ——
        # 生成出来的 xmake.lua 一定链不上。宁可当场拒绝，也不给一份跑不通的配置。
        raise ValueError(
            "init 只支持 cmake（xmake 无 xrepo 包、单头还需链接静态库，生成了也跑不通）；"
            "已有 xmake 工程可以用 `add --mode xmake` 只注入 include 目录"
        )
    if deps not in VALID_DEPS:
        raise ValueError(f"未知依赖方式 {deps}，可选：{', '.join(VALID_DEPS)}")

    result = ScaffoldResult(root=root, deps=deps, build=build, force=force)

    if not dry_run:
        for sub in ("src", "include", "tests", "assets"):
            (root / sub).mkdir(parents=True, exist_ok=True)

    variables: Dict[str, str] = {
        "NAME": project,
        "GENERATED_AT": datetime.date.today().isoformat(),
    }

    # ── 依赖集成片段 ────────────────────────────────────────────────────────
    if deps == "header":
        target_dir = root / injector.HEADER_DIR
        header = downloader.ensure_single_header(
            target_dir, log=log, from_path=from_header, ref=ref, dry_run=dry_run
        )
        if header is None:
            raise RuntimeError("拿不到 single_include/termchart.hpp；用 --header <路径> 指定本地单头")
        rel = injector.HEADER_DIR.as_posix()
        variables["TERMCHART"] = _single_header_block(rel, ref)
        variables["LINK_TARGET"] = "termchart_single_header"
        variables["INCLUDES"] = '#include "termchart.hpp"'
        deps_desc = (
            f"单头（`{rel}/termchart.hpp`）+ FetchContent 构建静态库："
            "单头只有声明与内联实现，非内联部分仍在库里，所以两者要配对使用。"
        )
    elif deps == "subdir":
        source_dir = Path(termchart_dir) if termchart_dir else downloader.repo_root()
        if source_dir is None or not (source_dir / "CMakeLists.txt").is_file():
            raise RuntimeError("--deps subdir 需要 termchart 源码目录：用 --termchart-dir <路径> 指定")
        # 同上：不用 resolve()，否则中文 junction 路径会进 CMakeLists → Ninja 写不出 obj
        source_abs = source_dir.absolute()
        variables["TERMCHART"] = _subdir_block(source_abs)
        variables["LINK_TARGET"] = "termchart::termchart"
        variables["INCLUDES"] = _source_includes()
        deps_desc = f"源码子目录（`add_subdirectory` → `{source_abs}`），改库源码后能立刻生效。"
    else:
        variables["TERMCHART"] = injector.cmake_fetchcontent_block(ref)
        variables["LINK_TARGET"] = "termchart::termchart"
        variables["INCLUDES"] = _source_includes()
        deps_desc = f"FetchContent（首次 configure 拉 `{injector.REPO_URL}`，ref=`{ref}`）。"

    # ── 文件 ────────────────────────────────────────────────────────────────
    _write(root / "src" / "main.cpp",
           render("main.cpp.in", variables), result, dry_run=dry_run, log=log)

    _write(root / "CMakeLists.txt",
           render("CMakeLists.txt.in", variables), result, dry_run=dry_run, log=log)
    _write(root / "build.bat",
           render("build.bat.in", variables), result, dry_run=dry_run, log=log)
    _write(root / "build.sh",
           render("build.sh.in", variables), result, dry_run=dry_run, log=log, executable=True)

    readme_vars = dict(variables)
    readme_vars["DEPS_DESC"] = deps_desc
    readme_vars["BUILD_HINT"] = "cmake -S . -B build -G Ninja\ncmake --build build"
    readme_vars["RUN_HINT"] = f"./build/{project}"
    readme_vars["SCRIPT_HINT"] = "`build.sh`（Linux/macOS）或 `build.bat`（Windows）"
    readme_vars["EXTRA_DIRS"] = (
        "| `third_party/` | 单头依赖（仅 header 方式） |" if deps == "header" else ""
    )
    _write(root / "README.md", render("README.md.in", readme_vars), result, dry_run=dry_run, log=log)
    _write(root / ".gitignore", render("gitignore.in", {}), result, dry_run=dry_run, log=log)

    for keep in ("include", "tests", "assets"):
        _write(root / keep / ".gitkeep", "", result, dry_run=dry_run, log=log)

    return result


def _single_header_block(rel_dir: str, ref: str) -> str:
    """单头 + FetchContent 静态库。

    单头产物只有声明与内联实现（`single_include/termchart.hpp` 头注释写明「再链接
    termchart 静态库」），所以必须配一个库才有意义。FetchContent 让生成的工程在任何
    机器上都能一次 configure 起来，而不是依赖本机某个 build 目录里的 .a。

    `BEFORE` 很关键：FetchContent 会把库的 `include/` 挂上，那里也有一个极简伞形
    `termchart.hpp`，不抢先解析就会 include 到错误的那份（examples/42 同款处理）。
    """

    return f"""\
{injector.cmake_fetchcontent_block(ref)}

# 单头目标：把 third_party/termchart 排在库的 include/ 之前，
# 让 `#include "termchart.hpp"` 命中单头产物而不是极简伞形头。
add_library(termchart_single_header INTERFACE)
target_include_directories(termchart_single_header BEFORE INTERFACE
    "${{CMAKE_CURRENT_SOURCE_DIR}}/{rel_dir}")
target_link_libraries(termchart_single_header INTERFACE termchart::termchart)

# 在你的 add_executable / add_library 之后链接：
#   target_link_libraries(<your_target> PRIVATE termchart_single_header)"""
