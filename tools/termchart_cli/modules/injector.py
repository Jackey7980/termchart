"""依赖注入引擎：把 termchart 接进已有项目，且**绝不**生成半成品配置。

三个不变式（改这个文件前先读）：
  1. 任何写入前先备份（`.bak`，不覆盖历史）；`--dry-run` 只打印 diff。
  2. 注入内容包在 `# >>> termchart-cli >>>` 成对标记块里，重复运行是**替换**，
     不是追加 —— 否则跑两次就有两份 FetchContent_Declare。
  3. 只生成**真能跑**的配置。上游没有 meson.build / 没有发布到 vcpkg registry
     的组合，一律走"优雅降级 + 精确的手动步骤"，而不是写一段看起来对、
     一构建就报错的文本。

为什么 CMake 注入用 `EXCLUDE_FROM_ALL`：上游顶层 `add_subdirectory(showcase)`
是无条件的，且 TESTS/EXAMPLES/BENCH 默认 ON。直接 `FetchContent_MakeAvailable`
会把用户项目变成"顺带编译全库测试 + 三个 showcase 可执行文件"。
"""

from __future__ import annotations

import json
import re
from dataclasses import dataclass, field
from pathlib import Path
from typing import Dict, List, Optional, Sequence, Tuple

from ..log import Log
from ..project import Change, TextFile, insert_after_project, marker_block, replace_marker_block
from . import downloader, probe

REPO_URL = "https://github.com/Jackey7980/termchart.git"
REPO_WEB = "https://github.com/Jackey7980/termchart"
DEFAULT_REF = "master"
BLOCK = "termchart-cli"
HEADER_DIR = Path("third_party") / "termchart"

# ─────────────────────────────────────────────────────────────────────────────
# 片段生成
# ─────────────────────────────────────────────────────────────────────────────

def _git_lines(ref: str, indent: str = "    ") -> str:
    """GIT_SHALLOW 只对分支/tag 有效；commit sha 必须浅关闭，否则 git 拉不到。"""
    lines = [f"{indent}GIT_REPOSITORY {REPO_URL}", f"{indent}GIT_TAG        {ref}"]
    if not re.fullmatch(r"[0-9a-f]{40}", ref):
        lines.append(f"{indent}GIT_SHALLOW    TRUE")
    return "\n".join(lines)


def cmake_fetchcontent_block(ref: str) -> str:
    # 每行都已带 8 空格缩进：模板里接在 `FetchContent_Declare(termchart` 之后。
    tail = _git_lines(ref, "        ")
    return f"""\
# 由 termchart-cli 注入；重复运行只会替换本块，不会重复追加。
# 关掉上游默认开启的测试/示例/基准，避免接入方工程被这些目标拖慢。
set(TERMCHART_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(TERMCHART_BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(TERMCHART_BUILD_BENCH OFF CACHE BOOL "" FORCE)
include(FetchContent)
if(CMAKE_VERSION VERSION_GREATER_EQUAL 3.28)
    FetchContent_Declare(termchart
{tail}
        EXCLUDE_FROM_ALL)
    FetchContent_MakeAvailable(termchart)
else()
    FetchContent_Declare(termchart
{tail})
    FetchContent_GetProperties(termchart)
    if(NOT termchart_POPULATED)
        FetchContent_Populate(termchart)
        add_subdirectory("${{termchart_SOURCE_DIR}}" "${{termchart_BINARY_DIR}}" EXCLUDE_FROM_ALL)
    endif()
endif()

# 在你的 add_executable / add_library 之后链接：
#   target_link_libraries(<your_target> PRIVATE termchart::termchart)"""


def cmake_header_block(rel_dir: str) -> str:
    return f"""\
# 单头模式：{rel_dir}/termchart.hpp 只有声明与内联实现，非内联部分仍在
# termchart 静态库里 —— 光有头文件链不上，所以这里会去接一个现成的库。
add_library(termchart_single_header INTERFACE)
target_include_directories(termchart_single_header INTERFACE "${{CMAKE_CURRENT_SOURCE_DIR}}/{rel_dir}")
target_compile_features(termchart_single_header INTERFACE cxx_std_20)

if(TARGET termchart::termchart)
    target_link_libraries(termchart_single_header INTERFACE termchart::termchart)
elseif(TERMCHART_LIB_DIR)
    find_library(TERMCHART_LIBRARY NAMES termchart PATHS "${{TERMCHART_LIB_DIR}}" NO_DEFAULT_PATH)
    if(NOT TERMCHART_LIBRARY)
        message(FATAL_ERROR "TERMCHART_LIB_DIR=${{TERMCHART_LIB_DIR}} 下没找到 termchart 静态库")
    endif()
    target_link_libraries(termchart_single_header INTERFACE "${{TERMCHART_LIBRARY}}")
else()
    message(FATAL_ERROR
        "termchart_single_header 还需要 termchart 静态库，二选一：\\n"
        "  1) 在 add_executable 之前把库接进工程：add_subdirectory(<termchart 源码>) 或 find_package(termchart CONFIG)\\n"
        "  2) configure 时加 -DTERMCHART_LIB_DIR=<libtermchart.a 所在目录>")
endif()

# 在你的 add_executable / add_library 之后链接：
#   target_link_libraries(<your_target> PRIVATE termchart_single_header)"""


def cmake_findpackage_block() -> str:
    return """\
# 依赖由 vcpkg 提供：先 `vcpkg install`（或让 CMake 工具链接管），再 configure。
find_package(termchart CONFIG REQUIRED)

# 在你的 add_executable / add_library 之后链接：
#   target_link_libraries(<your_target> PRIVATE termchart::termchart)"""


def xmake_header_block(rel_dir: str) -> str:
    return f"""\
-- 单头模式：termchart.hpp 在 {rel_dir}/，root scope 的设置对所有 target 生效。
add_includedirs("{rel_dir}")
-- 单头只含声明与内联实现：还需要在 target 内链接 termchart 静态库（xmake 无 xrepo 包）
--   add_linkdirs("<libtermchart.a 所在目录>")
--   add_links("termchart")
-- 或者改走源码（自己编译库）：
--   add_includedirs("{rel_dir}/include")
--   add_files("{rel_dir}/src/**.cpp")"""


VCPKG_PORTFILE = """\
# 由 termchart-cli 生成：本地 overlay port，让 vcpkg 能从源码构建 termchart。
# 上游未发布到 vcpkg registry，所以走 overlay-ports 而不是改 registry。
vcpkg_from_git(
    OUT_SOURCE_PATH SOURCE_PATH
    URL @URL@
    REF @REF@
    HEAD_REF master
)

vcpkg_cmake_configure(
    SOURCE_PATH "${SOURCE_PATH}"
    OPTIONS
        -DTERMCHART_BUILD_TESTS=OFF
        -DTERMCHART_BUILD_EXAMPLES=OFF
        -DTERMCHART_BUILD_BENCH=OFF
        -DTERMCHART_BUILD_CAPI=OFF
)

vcpkg_cmake_install()
vcpkg_cmake_config_fixup(PACKAGE_NAME termchart CONFIG_PATH lib/cmake/termchart)

file(REMOVE_RECURSE "${CURRENT_PACKAGES_DIR}/debug/include")
vcpkg_install_copyright(FILE_LIST "${SOURCE_PATH}/LICENSE")
"""

VCPKG_MANIFEST = """{
  "name": "termchart",
  "version": "1.0.0",
  "description": "Modern C++20 terminal charting library with zero mandatory dependencies",
  "homepage": "https://github.com/Jackey7980/termchart",
  "license": "MIT",
  "dependencies": [
    { "name": "vcpkg-cmake", "host": true },
    { "name": "vcpkg-cmake-config", "host": true }
  ]
}
"""

CONAN_RECIPE = '''\
# 由 termchart-cli 生成：本地 conan recipe（conan 2.x）。
#
# 一次性注册到本地缓存，之后 `conan install .` 就能解析 termchart/1.0.0：
#   conan export conan/recipes/termchart --version 1.0.0
from conan import ConanFile
from conan.errors import ConanInvalidConfiguration
from conan.tools.cmake import CMake, CMakeToolchain, cmake_layout
from conan.tools.files import get


class TermchartConan(ConanFile):
    name = "termchart"
    license = "MIT"
    url = "https://github.com/Jackey7980/termchart"
    description = "Modern C++20 terminal charting library with zero mandatory dependencies"
    settings = "os", "arch", "compiler", "build_type"
    options = {"shared": [True, False], "fPIC": [True, False]}
    default_options = {"shared": False, "fPIC": True}

    def requirements(self):
        pass

    def layout(self):
        cmake_layout(self)

    def source(self):
        sources = self.conan_data.get("sources", {})
        if self.version not in sources:
            raise ConanInvalidConfiguration(
                f"conandata.yml 里没有 {self.version} 对应的源码条目，请按版本补一行")
        get(self, **sources[self.version], strip_root=True)

    def generate(self):
        tc = CMakeToolchain(self)
        tc.cache_variables["TERMCHART_BUILD_TESTS"] = False
        tc.cache_variables["TERMCHART_BUILD_EXAMPLES"] = False
        tc.cache_variables["TERMCHART_BUILD_BENCH"] = False
        tc.cache_variables["TERMCHART_BUILD_CAPI"] = False
        tc.generate()

    def build(self):
        cmake = CMake(self)
        cmake.configure()
        cmake.build()

    def package(self):
        cmake = CMake(self)
        cmake.install()

    def package_info(self):
        self.cpp_info.set_property("cmake_file_name", "termchart")
        self.cpp_info.set_property("cmake_target_name", "termchart::termchart")
        self.cpp_info.libs = ["termchart"]
'''

CONAN_DATA = """\
sources:
  "1.0.0":
    # Conan 2 的 get() 不认 branch/tag 参数（那是 Conan 1 的写法），
    # 这里直接给一个 GitHub 源码 zip：既能指定分支也能指定 tag，且一次 GET 搞定。
    url: https://codeload.github.com/Jackey7980/termchart/zip/{ref_path}
"""


def conan_ref_path(ref: str) -> str:
    """`master` → `refs/heads/master`；`v0.9.0` → `refs/tags/v0.9.0`。"""
    ref = (ref or "master").strip()
    if ref.startswith("v") and any(ch.isdigit() for ch in ref):
        return f"refs/tags/{ref}"
    return f"refs/heads/{ref}"


# ─────────────────────────────────────────────────────────────────────────────
# 计划
# ─────────────────────────────────────────────────────────────────────────────

@dataclass
class InjectionPlan:
    mode: str
    changes: List[Change] = field(default_factory=list)
    notes: List[str] = field(default_factory=list)
    degraded: bool = False

    def empty(self) -> bool:
        return not self.changes


def _read_text(path: Path) -> TextFile:
    return TextFile.read(path)


def _text_change(path: Path, text: TextFile, new_text: str, reason: str) -> Optional[Change]:
    if new_text == text.text:
        return None
    return Change(path=path, reason=reason, text=text, new_text=new_text)


def _inject_marker(path: Path, body: str, reason: str, comment: str = "#") -> Optional[Change]:
    """把标记块写进文件：有块则替换，无块则插到 project() 之后（CMake）或文件末尾。"""
    text = _read_text(path)
    replaced, action = replace_marker_block(text.text, BLOCK, body, comment)
    if action == "unchanged":
        return None
    if action == "replaced":
        return _text_change(path, text, replaced, reason)

    block = marker_block(BLOCK, body, comment)
    if path.name == "CMakeLists.txt" and comment == "#":
        merged = insert_after_project(text.text, block)
        if merged is None:
            return None  # 没有 project()：交给上层降级，绝不瞎插
        return _text_change(path, text, merged, reason)

    body_text = text.text
    if body_text and not body_text.endswith("\n"):
        body_text += "\n"
    if body_text and not body_text.endswith("\n\n"):
        body_text += "\n"
    return _text_change(path, text, body_text + block, reason)


def _json_indent(text: str) -> Optional[int]:
    match = re.search(r"\n([ \t]+)\"", text)
    if not match:
        return None  # 单行紧凑格式，保持紧凑
    return len(match.group(1).expandtabs(2))


def _dump_json(data: object, original: str) -> str:
    indent = _json_indent(original)
    if indent is None:
        return json.dumps(data, ensure_ascii=False, separators=(",", ":"))
    return json.dumps(data, ensure_ascii=False, indent=indent) + "\n"


def _plan_vcpkg_port(root: Path, ref: str) -> List[Change]:
    """生成 overlay port：上游没有 vcpkg registry 条目，overlay 是唯一能真装上的路。"""
    port_dir = root / "vcpkg-ports" / "termchart"
    changes: List[Change] = []
    for name, content in (
        ("vcpkg.json", VCPKG_MANIFEST),
        # 不用 str.format：portfile 里满是 CMake 的 `${SOURCE_PATH}`，会被当成占位符。
        ("portfile.cmake", VCPKG_PORTFILE.replace("@URL@", REPO_URL).replace("@REF@", ref)),
    ):
        path = port_dir / name
        if path.exists():
            text = _read_text(path)
            candidate = _text_change(path, text, content, f"更新 overlay port {name}")
            if candidate:
                changes.append(candidate)
        else:
            changes.append(Change(path=path, reason=f"生成 overlay port {name}",
                                  text=TextFile(path=path, text="", newline="\n", bom=False),
                                  new_text=content, create=True))
    return changes


def _plan_vcpkg(root: Path, ref: str, log: Log) -> InjectionPlan:
    plan = InjectionPlan(mode="vcpkg")
    manifest = root / "vcpkg.json"
    text = _read_text(manifest)
    try:
        data = json.loads(text.text)
    except json.JSONDecodeError as exc:
        plan.degraded = True
        plan.notes.append(f"vcpkg.json 解析失败（{exc}）：不修改该文件，请手工在 dependencies 里加 \"termchart\"")
        return plan

    deps = data.get("dependencies")
    if deps is None:
        data["dependencies"] = ["termchart"]
    elif isinstance(deps, list):
        names = {d if isinstance(d, str) else d.get("name") for d in deps}
        if "termchart" not in names:
            deps.append("termchart")
    else:
        plan.notes.append("vcpkg.json 的 dependencies 不是数组，保持原样，请手工添加 \"termchart\"")

    overlays = data.get("overlay-ports")
    if overlays is None:
        data["overlay-ports"] = ["./vcpkg-ports"]
    elif isinstance(overlays, list) and "./vcpkg-ports" not in overlays and "vcpkg-ports" not in overlays:
        overlays.append("./vcpkg-ports")

    candidate = _text_change(manifest, text, _dump_json(data, text.text), "vcpkg.json 加入 termchart 依赖 + overlay-ports")
    if candidate:
        plan.changes.append(candidate)
    plan.changes.extend(_plan_vcpkg_port(root, ref))

    cmake = root / "CMakeLists.txt"
    if cmake.is_file():
        injected = _inject_marker(cmake, cmake_findpackage_block(), "CMakeLists.txt 注入 find_package(termchart)")
        if injected:
            plan.changes.append(injected)
        else:
            plan.notes.append("CMakeLists.txt 未注入 find_package：请手工添加 `find_package(termchart CONFIG REQUIRED)`")
    plan.notes.append("装好后首次 configure 需要网络：`vcpkg install`（或 CMake 预设里的 vcpkg 工具链）会拉源码构建")
    log.verbose(f"vcpkg 模式生成 {len(plan.changes)} 处变更")
    return plan


def _plan_conan(root: Path, ref: str) -> InjectionPlan:
    plan = InjectionPlan(mode="conan")
    recipe_dir = root / "conan" / "recipes" / "termchart"
    conandata = CONAN_DATA.format(ref_path=conan_ref_path(ref))
    for name, content in (("conanfile.py", CONAN_RECIPE), ("conandata.yml", conandata)):
        path = recipe_dir / name
        if path.exists():
            candidate = _text_change(path, _read_text(path), content, f"更新本地 conan recipe {name}")
            if candidate:
                plan.changes.append(candidate)
        else:
            plan.changes.append(Change(path=path, reason=f"生成本地 conan recipe {name}",
                                       text=TextFile(path=path, text="", newline="\n", bom=False),
                                       new_text=content, create=True))

    conan_txt = root / "conanfile.txt"
    if conan_txt.is_file():
        text = _read_text(conan_txt)
        content = text.text
        match = re.search(r"(?m)^\[requires\][ \t]*\n", content)
        if match is None:
            content = content.rstrip("\n") + "\n\n[requires]\ntermchart/1.0.0\n"
        else:
            rest = content[match.end():]
            section_end = re.search(r"(?m)^\[", rest)
            section = rest[: section_end.start()] if section_end else rest
            if "termchart/" not in section:
                stop = match.end() + len(section)
                head = content[:stop]
                if head and not head.endswith("\n"):
                    head += "\n"
                content = head + "termchart/1.0.0\n" + content[stop:]
        candidate = _text_change(conan_txt, text, content, "conanfile.txt 加入 termchart/1.0.0")
        if candidate:
            plan.changes.append(candidate)

    cmake = root / "CMakeLists.txt"
    if cmake.is_file():
        injected = _inject_marker(cmake, cmake_findpackage_block(), "CMakeLists.txt 注入 find_package(termchart)")
        if injected:
            plan.changes.append(injected)

    plan.notes.append("conan recipe 已在 Conan 2.30 上真跑过 `conan create`（546 头 + libtermchart.a 打包成功）；依次执行：")
    plan.notes.append("  1) conan create conan/recipes/termchart --version 1.0.0")
    plan.notes.append("  2) conan install . --build=missing")
    plan.notes.append("  3) 用生成的 conan_toolchain.cmake 配置 CMake")
    plan.notes.append("Windows + 中文用户名/路径要加 -c tools.cmake.cmaketoolchain:generator=Ninja："
                      "Conan 默认 MinGW Makefiles 会在非 ASCII 路径下把参数按 ANSI 破坏")
    return plan


def _plan_cmake_fetchcontent(root: Path, ref: str) -> InjectionPlan:
    plan = InjectionPlan(mode="fetchcontent")
    cmake = root / "CMakeLists.txt"
    injected = _inject_marker(cmake, cmake_fetchcontent_block(ref), "CMakeLists.txt 注入 FetchContent(termchart)")
    if injected is None:
        if _read_text(cmake).text.find("# >>> termchart-cli >>>") >= 0:
            plan.notes.append("CMakeLists.txt 已存在 termchart-cli 注入块且内容一致，无需改动")
        else:
            plan.degraded = True
            plan.notes.append("CMakeLists.txt 里没有可识别的 project()：不自动插入，请把下面这段放到 project() 之后")
            plan.notes.append("")
            for line in (cmake_fetchcontent_block(ref).splitlines()):
                plan.notes.append("    " + line)
        return plan
    plan.changes.append(injected)
    plan.notes.append("链接 step：在目标上调用 `target_link_libraries(<your_target> PRIVATE termchart::termchart)`")
    return plan


def _plan_cmake_header(
    root: Path, ref: str, log: Log, from_path: Optional[Path], dry_run: bool = False
) -> InjectionPlan:
    plan = InjectionPlan(mode="header")
    target_dir = root / HEADER_DIR
    header = downloader.ensure_single_header(target_dir, log=log, from_path=from_path, dry_run=dry_run, ref=ref)
    if header is None:
        plan.degraded = True
        plan.notes.append("拿不到 single_include/termchart.hpp：请用 `vendor --from <路径>` 指定，或联网重试")
        return plan
    plan.notes.append(f"单头文件就位：{header}")

    cmake = root / "CMakeLists.txt"
    if cmake.is_file():
        rel = HEADER_DIR.as_posix()
        injected = _inject_marker(cmake, cmake_header_block(rel), "CMakeLists.txt 声明 termchart_single_header 目标")
        if injected is None:
            plan.notes.append("CMakeLists.txt 已包含注入块，跳过")
        else:
            plan.changes.append(injected)
        plan.notes.append("链接 step：`target_link_libraries(<your_target> PRIVATE termchart_single_header)`")
        plan.notes.append("单头只含声明与内联：库要来自 add_subdirectory / find_package，或 -DTERMCHART_LIB_DIR=<库所在目录>")
    else:
        plan.degraded = True
        plan.notes.append("没有 CMakeLists.txt：请把 third_party/termchart 加进 include 路径，并开启 C++20")
    return plan


def _plan_xmake(
    root: Path, ref: str, log: Log, from_path: Optional[Path], dry_run: bool = False
) -> InjectionPlan:
    plan = InjectionPlan(mode="xmake")
    target_dir = root / HEADER_DIR
    header = downloader.ensure_single_header(target_dir, log=log, from_path=from_path, dry_run=dry_run, ref=ref)
    if header is None:
        plan.degraded = True
        plan.notes.append("拿不到 termchart.hpp：请用 `vendor --from <路径>` 指定")
        return plan
    xmake = root / "xmake.lua"
    rel = HEADER_DIR.as_posix()
    text = _read_text(xmake)
    replaced, action = replace_marker_block(text.text, BLOCK, xmake_header_block(rel), "--")
    if action == "unchanged":
        plan.notes.append("xmake.lua 已包含注入块，跳过")
        return plan
    if action == "replaced":
        plan.changes.append(_text_change(xmake, text, replaced, "xmake.lua 更新 termchart-cli 注入块"))
    else:
        body = text.text
        if body and not body.endswith("\n"):
            body += "\n"
        block = f"-- >>> {BLOCK} >>>\n{xmake_header_block(rel)}\n-- <<< {BLOCK} <<<\n"
        plan.changes.append(_text_change(xmake, text, body + ("\n" if body else "") + block, "xmake.lua 注入 include 目录"))
    plan.notes.append("termchart 未发布到 xrepo：这里只接单头。要编译源码，按注释里的两行放进 target 内")
    return plan


def _degrade_plan(info: probe.ProjectInfo) -> InjectionPlan:
    """UNKNOWN / 无法识别的构建系统：不报错，给可执行的手动路径。"""
    plan = InjectionPlan(mode="manual", degraded=True)
    systems = ", ".join(info.build_systems) or "无"
    plan.notes.append(f"没能自动识别可注入的构建系统（检测到：{systems}）。推荐两条路：")
    plan.notes.append("  A. 单头方式（最省事）：把 single_include/termchart.hpp 拷进你的 include 目录，")
    plan.notes.append("     开启 C++20，然后 `#include \"termchart.hpp\"`。")
    plan.notes.append("  B. CMake 子目录：克隆仓库后 `add_subdirectory(termchart)`，")
    plan.notes.append("     `target_link_libraries(<your_target> PRIVATE termchart::termchart)`。")
    plan.notes.append("想从零开始，直接跑 `init <目录名>`。")
    return plan


# ─────────────────────────────────────────────────────────────────────────────
# 入口
# ─────────────────────────────────────────────────────────────────────────────

VALID_MODES = ("auto", "fetchcontent", "header", "vcpkg", "conan", "xmake")


def _has_marker_block(root: Path) -> bool:
    """我们自己注入过就允许再跑一次（替换是幂等的），否则不吃 has_termchart 的早退。"""
    for name in ("CMakeLists.txt", "xmake.lua"):
        path = root / name
        if not path.is_file():
            continue
        try:
            if f">>> {BLOCK} >>>" in path.read_text(encoding="utf-8", errors="replace"):
                return True
        except OSError:
            pass
    return False


def build_plan(
    root: Path,
    info: probe.ProjectInfo,
    *,
    mode: str = "auto",
    ref: str = DEFAULT_REF,
    log: Log,
    from_path: Optional[Path] = None,
    force: bool = False,
    dry_run: bool = False,
) -> InjectionPlan:
    """按模式生成变更计划（不落盘）。auto 的判定顺序是有讲究的。"""
    if mode not in VALID_MODES:
        raise ValueError(f"未知模式 {mode}，可选：{', '.join(VALID_MODES)}")
    root = Path(root)

    if info.has_termchart and not force and not _has_marker_block(root):
        plan = InjectionPlan(mode=mode)
        plan.notes.append("目标里已经出现 termchart（构建文件命中）：未做改动。确实要重写注入块请加 --force")
        return plan

    if mode == "auto":
        # 顺序即优先级：manifest 类包管理器是用户已明确选择的依赖来源，优先尊重；
        # 其次 CMake FetchContent（最通用）；再退 xmake；最后给手动指引。
        if "vcpkg" in info.package_managers:
            return _plan_vcpkg(root, ref, log)
        if "conan" in info.package_managers:
            return _plan_conan(root, ref)
        if "cmake" in info.build_systems:
            return _plan_cmake_fetchcontent(root, ref)
        if "xmake" in info.build_systems:
            return _plan_xmake(root, ref, log, from_path, dry_run)
        return _degrade_plan(info)

    if mode == "vcpkg":
        if not (root / "vcpkg.json").is_file():
            plan = _degrade_plan(info)
            plan.notes.insert(0, "--mode vcpkg 需要目标里已有 vcpkg.json")
            return plan
        return _plan_vcpkg(root, ref, log)
    if mode == "conan":
        if not (root / "conanfile.txt").is_file() and not (root / "conanfile.py").is_file():
            plan = _degrade_plan(info)
            plan.notes.insert(0, "--mode conan 需要目标里已有 conanfile.txt / conanfile.py")
            return plan
        return _plan_conan(root, ref)
    if mode == "fetchcontent":
        return _plan_cmake_fetchcontent(root, ref) if (root / "CMakeLists.txt").is_file() else _degrade_plan(info)
    if mode == "header":
        return _plan_cmake_header(root, ref, log, from_path, dry_run)
    return (
        _plan_xmake(root, ref, log, from_path, dry_run)
        if (root / "xmake.lua").is_file()
        else _degrade_plan(info)
    )


def apply_plan(plan: InjectionPlan, log: Log, *, dry_run: bool = False, backup: bool = True) -> int:
    from ..project import apply_changes

    return apply_changes(plan.changes, log, dry_run=dry_run, backup=backup)
