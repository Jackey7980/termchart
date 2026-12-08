"""环境探针：目录状态 / 构建系统 / 包管理器 / 编译器 / 终端能力。

探测结果决定 CLI 走哪条分支，所以这里的原则是**宁可说不知道，也不要猜**：
识别不出来就归入 UNKNOWN，由上层给降级指引，而不是瞎改用户的构建文件。

C++20 的判定分两层：
  1. 版本号门槛（GCC>=10 / Clang>=11 / MSVC>=19.29）——快，但会误判
     "版本够了但标准库不全"的情况；
  2. 真编译一次 `concepts + <ranges> + <format>` 的最小片段——慢一点，
     但这是唯一可信的证据。doctor 默认两层都做，`--no-compile-check` 只做第 1 层。
"""

from __future__ import annotations

import json
import os
import platform
import re
import shutil
import subprocess
import sys
import tempfile
from dataclasses import dataclass, field
from enum import Enum
from pathlib import Path
from typing import Dict, List, Optional, Sequence, Tuple

from ..log import Log

# ─────────────────────────────────────────────────────────────────────────────
# 目录状态
# ─────────────────────────────────────────────────────────────────────────────

class ProjectState(str, Enum):
    EMPTY_DIR = "EMPTY_DIR"
    EXISTING_PROJECT = "EXISTING_PROJECT"
    UNKNOWN = "UNKNOWN"


BUILD_SYSTEM_FILES: Dict[str, Tuple[str, ...]] = {
    "cmake": ("CMakeLists.txt", "CMakeCache.txt"),
    "xmake": ("xmake.lua",),
    "meson": ("meson.build",),
    "make": ("Makefile", "makefile", "GNUmakefile"),
    "msbuild": (".sln", ".vcxproj", ".csproj"),
    "bazel": ("BUILD", "BUILD.bazel", "WORKSPACE", "MODULE.bazel"),
    "zig": ("build.zig",),
}

PACKAGE_MANAGER_FILES: Dict[str, Tuple[str, ...]] = {
    "vcpkg": ("vcpkg.json", "vcpkg-configuration.json"),
    "conan": ("conanfile.txt", "conanfile.py"),
    "cmake_deps": ("CPM.cmake", "dependencies.cmake"),
    "cargo": ("Cargo.toml",),
    "pip": ("requirements.txt", "pyproject.toml"),
}

_IGNORED_DIRS = {".git", ".hg", ".svn", ".termchart", ".vscode", ".idea", "__pycache__", "build", "node_modules"}


@dataclass
class ProjectInfo:
    path: Path
    state: ProjectState
    build_systems: List[str] = field(default_factory=list)
    package_managers: List[str] = field(default_factory=list)
    files: List[str] = field(default_factory=list)
    has_termchart: bool = False
    git_dirty: Optional[List[str]] = None

    @property
    def primary(self) -> Optional[str]:
        """首选构建系统：按"信息量"排序，cmake 优先（生态最广、注入最可靠）。"""
        for name in ("cmake", "xmake", "meson", "make", "bazel", "zig", "msbuild"):
            if name in self.build_systems:
                return name
        return None


def _matches(name: str, patterns: Sequence[str]) -> bool:
    return any(name == p or (p.startswith(".") and name.endswith(p)) for p in patterns)


def probe_dir(path: Path) -> ProjectInfo:
    path = Path(path)
    if not path.exists():
        return ProjectInfo(path=path, state=ProjectState.EMPTY_DIR)

    entries = [p for p in path.iterdir() if p.name not in _IGNORED_DIRS]
    files = [p.name for p in entries if p.is_file()]
    subdirs = [p.name for p in entries if p.is_dir()]

    build_systems = [k for k, pats in BUILD_SYSTEM_FILES.items() if any(_matches(f, pats) for f in files)]
    package_managers = [k for k, pats in PACKAGE_MANAGER_FILES.items() if any(_matches(f, pats) for f in files)]

    if build_systems:
        state = ProjectState.EXISTING_PROJECT
    elif files or subdirs:
        state = ProjectState.UNKNOWN
    else:
        state = ProjectState.EMPTY_DIR

    has_termchart = False
    for name in ("CMakeLists.txt", "xmake.lua", "meson.build", "vcpkg.json", "conanfile.txt"):
        candidate = path / name
        if candidate.is_file():
            try:
                if "termchart" in candidate.read_text(encoding="utf-8", errors="ignore"):
                    has_termchart = True
                    break
            except OSError:
                pass

    from ..project import git_dirty

    return ProjectInfo(
        path=path,
        state=state,
        build_systems=build_systems,
        package_managers=package_managers,
        files=sorted(files) + [d + "/" for d in sorted(subdirs)],
        has_termchart=has_termchart,
        git_dirty=git_dirty(path),
    )


# ─────────────────────────────────────────────────────────────────────────────
# 编译器
# ─────────────────────────────────────────────────────────────────────────────

@dataclass
class CompilerInfo:
    family: str            # gcc / clang / msvc / unknown
    executable: str
    version: Tuple[int, ...] = ()
    cxx20_by_version: bool = False
    cxx20_verified: Optional[bool] = None
    detail: str = ""

    @property
    def label(self) -> str:
        ver = ".".join(str(v) for v in self.version) if self.version else "?"
        return f"{self.family} {ver}"

    @property
    def supports_cxx20(self) -> bool:
        return self.cxx20_by_version and self.cxx20_verified is not False


_COMPILERS: Tuple[Tuple[str, Tuple[str, ...]], ...] = (
    ("msvc", ("cl", "cl.exe")),
    ("gcc", ("g++", "g++.exe", "c++")),
    ("clang", ("clang++", "clang++.exe")),
)

_CXX20_MIN: Dict[str, Tuple[int, ...]] = {
    "gcc": (10,),
    "clang": (11,),
    "msvc": (19, 29),
}

_VERSION_PATTERNS = (
    re.compile(r"version\s+(\d+)\.(\d+)(?:\.(\d+))?", re.IGNORECASE),  # cl
    re.compile(r"(\d+)\.(\d+)(?:\.(\d+))?"),                          # gcc/clang
)


def _parse_version(text: str) -> Tuple[int, ...]:
    for pattern in _VERSION_PATTERNS:
        match = pattern.search(text)
        if match:
            return tuple(int(g) for g in match.groups() if g is not None)
    return ()


def find_compilers(log: Optional[Log] = None) -> List[CompilerInfo]:
    found: List[CompilerInfo] = []
    seen: set = set()
    for family, names in _COMPILERS:
        for name in names:
            exe = shutil.which(name)
            if not exe:
                continue
            key = str(Path(exe).resolve()).lower()
            if key in seen:
                continue
            seen.add(key)
            info = CompilerInfo(family=family, executable=exe)
            try:
                proc = subprocess.run([exe, "--version"], capture_output=True, text=True, timeout=20)
                if proc.returncode != 0 or not proc.stdout.strip():
                    # MSVC 的 cl 只认 /Bv，但也常在无参时打印 banner 到 stderr
                    proc = subprocess.run([exe], capture_output=True, text=True, timeout=20)
                banner = (proc.stdout or "") + (proc.stderr or "")
            except (OSError, subprocess.SubprocessError) as exc:
                info.detail = f"无法执行：{exc}"
                if log:
                    log.verbose(f"编译器探测失败 {exe}: {exc}")
                continue
            info.version = _parse_version(banner)
            floor = _CXX20_MIN.get(family, (0,))
            info.cxx20_by_version = tuple(info.version[: len(floor)]) >= floor if info.version else False
            info.detail = banner.strip().splitlines()[0] if banner.strip() else ""
            found.append(info)
    return found


CXX20_PROBE = """\
#include <concepts>
#include <ranges>
#include <string>
#include <vector>

template <typename T>
concept Addable = requires(T a, T b) { a + b; };

static_assert(Addable<int>);

int main() {
    std::vector<int> data{1, 2, 3};
    auto squared = data | std::views::transform([](int v) { return v * v; });
    std::string out;
    for (int v : squared) { out += std::to_string(v); }
    return out.empty() ? 1 : 0;
}
"""


def verify_cxx20(compiler: CompilerInfo, log: Optional[Log] = None) -> Optional[bool]:
    """真编译一个 concepts + ranges 片段；返回 None 表示"没法验"（不当作失败）。"""
    with tempfile.TemporaryDirectory(prefix="termchart-cxx20-") as tmp:
        source = Path(tmp) / "probe.cpp"
        source.write_text(CXX20_PROBE, encoding="utf-8")
        if compiler.family == "msvc":
            cmd = [compiler.executable, "/nologo", "/std:c++20", "/EHsc", "/Zs", str(source)]
        else:
            cmd = [compiler.executable, "-std=c++20", "-fsyntax-only", str(source)]
        if log:
            log.verbose("编译检查：" + " ".join(cmd))
        try:
            proc = subprocess.run(cmd, capture_output=True, text=True, timeout=120, cwd=tmp)
        except (OSError, subprocess.SubprocessError) as exc:
            if log:
                log.verbose(f"编译检查无法执行：{exc}")
            return None
        ok = proc.returncode == 0
        if not ok and log:
            tail = (proc.stderr or proc.stdout or "").strip().splitlines()[-3:]
            log.verbose("编译检查失败：" + " / ".join(tail))
        compiler.cxx20_verified = ok
        return ok


# ─────────────────────────────────────────────────────────────────────────────
# 工具链与终端
# ─────────────────────────────────────────────────────────────────────────────

@dataclass
class ToolVersion:
    name: str
    found: bool
    version: str = ""
    path: str = ""
    minimum: str = ""
    ok: bool = False


def _tool_version(name: str, args: Sequence[str], minimum: str, pattern: str) -> ToolVersion:
    exe = shutil.which(name)
    if not exe:
        return ToolVersion(name=name, found=False, minimum=minimum)
    try:
        proc = subprocess.run([exe, *args], capture_output=True, text=True, timeout=20)
        text = (proc.stdout or "") + (proc.stderr or "")
    except (OSError, subprocess.SubprocessError):
        return ToolVersion(name=name, found=True, path=exe, minimum=minimum)
    match = re.search(pattern, text)
    version = match.group(1) if match else ""
    ok = False
    if version:
        def parts(v: str) -> Tuple[int, ...]:
            return tuple(int(x) for x in re.findall(r"\d+", v)[:4])

        ok = parts(version) >= parts(minimum)
    return ToolVersion(name=name, found=True, version=version, path=exe, minimum=minimum, ok=ok)


def probe_toolchain() -> List[ToolVersion]:
    return [
        _tool_version("cmake", ["--version"], "3.25", r"cmake version (\d+\.\d+(?:\.\d+)?)"),
        _tool_version("ninja", ["--version"], "1.10", r"(\d+\.\d+(?:\.\d+)?)"),
        _tool_version("git", ["--version"], "2.20", r"git version (\d+\.\d+(?:\.\d+)?)"),
        _tool_version("python", ["--version"], "3.8", r"Python (\d+\.\d+(?:\.\d+)?)"),
    ]


@dataclass
class TerminalInfo:
    tty: bool
    encoding: str
    utf8: bool
    color: bool
    program: str
    width: int

    def as_dict(self) -> Dict[str, object]:
        return {
            "tty": self.tty, "encoding": self.encoding, "utf8": self.utf8,
            "color": self.color, "program": self.program, "width": self.width,
        }


def probe_terminal() -> TerminalInfo:
    encoding = (getattr(sys.stdout, "encoding", "") or "").lower()
    utf8 = encoding.replace("-", "") in ("utf8", "utf8mb4") or encoding.startswith("utf-8")
    if os.name == "nt" and not utf8:
        # 控制台代码页 65001 时，Python 3.6+ 通常已报告 utf-8；这里只做兜底判断
        try:
            proc = subprocess.run(["chcp"], capture_output=True, text=True, timeout=5)
            utf8 = "65001" in (proc.stdout or "")
        except (OSError, subprocess.SubprocessError):
            pass
    program = (
        "Windows Terminal" if os.environ.get("WT_SESSION")
        else os.environ.get("TERM_PROGRAM") or os.environ.get("TERM", "")
    )
    # 颜色判定只认明确标记：把"没检测到"当成"支持真彩"会让用户以为配色正常，
    # 实际却是 16 色——那比直说不知道更糟。
    term = os.environ.get("TERM", "")
    color = (
        (bool(term) and term != "dumb")
        or bool(os.environ.get("COLORTERM"))
        or bool(os.environ.get("TERM_PROGRAM"))
        or bool(os.environ.get("WT_SESSION"))
        or os.environ.get("ConEmuANSI") == "ON"
        or sys.platform == "win32"
    )
    try:
        width = shutil.get_terminal_size((80, 24)).columns
    except OSError:
        width = 80
    return TerminalInfo(
        tty=bool(getattr(sys.stdout, "isatty", lambda: False)()),
        encoding=getattr(sys.stdout, "encoding", "") or "?",
        utf8=utf8, color=color, program=program or "未识别终端", width=width,
    )


# ─────────────────────────────────────────────────────────────────────────────
# doctor 汇总
# ─────────────────────────────────────────────────────────────────────────────

@dataclass
class Finding:
    name: str
    status: str        # OK / WARN / FAIL
    detail: str
    hint: str = ""

    def render(self) -> str:
        line = f"{self.status:4} | {self.name}: {self.detail}"
        return line + (f"   -> {self.hint}" if self.hint else "")


@dataclass
class DoctorReport:
    findings: List[Finding] = field(default_factory=list)
    compilers: List[CompilerInfo] = field(default_factory=list)
    terminal: Optional[TerminalInfo] = None
    project: Optional[ProjectInfo] = None

    @property
    def failed(self) -> List[Finding]:
        return [f for f in self.findings if f.status == "FAIL"]

    @property
    def warnings(self) -> List[Finding]:
        return [f for f in self.findings if f.status == "WARN"]

    def as_dict(self) -> Dict[str, object]:
        return {
            "ok": not self.failed,
            "findings": [vars(f) for f in self.findings],
            "compilers": [
                {"family": c.family, "path": c.executable, "version": ".".join(map(str, c.version)),
                 "cxx20_by_version": c.cxx20_by_version, "cxx20_verified": c.cxx20_verified}
                for c in self.compilers
            ],
            "terminal": self.terminal.as_dict() if self.terminal else None,
            "project": {
                "path": str(self.project.path), "state": self.project.state.value,
                "build_systems": self.project.build_systems,
                "package_managers": self.project.package_managers,
                "has_termchart": self.project.has_termchart,
            } if self.project else None,
        }


def run_doctor(
    path: Optional[Path] = None,
    *,
    log: Optional[Log] = None,
    compile_check: bool = True,
) -> DoctorReport:
    report = DoctorReport()
    os_name = platform.system()
    report.findings.append(Finding("系统", "OK", f"{os_name} {platform.machine()} / Python {platform.python_version()}"))

    tools = probe_toolchain()
    by_name = {t.name: t for t in tools}
    for name in ("cmake", "ninja", "git"):
        tool = by_name[name]
        if not tool.found:
            report.findings.append(Finding(name, "FAIL", "未找到", f"安装 {name}（setup 子命令可自动安装）"))
        elif not tool.ok:
            report.findings.append(Finding(name, "WARN", f"{tool.version} 低于 {tool.minimum}", "建议升级"))
        else:
            report.findings.append(Finding(name, "OK", tool.version))
    py = by_name["python"]
    report.findings.append(Finding("python", "OK" if py.found else "WARN", py.version or "未在 PATH 中找到 python"))

    compilers = find_compilers(log)
    report.compilers = compilers
    if not compilers:
        report.findings.append(Finding("C++20 编译器", "FAIL", "未找到 g++ / clang++ / cl",
                                       "运行 setup 子命令安装，或把编译器加入 PATH"))
    else:
        usable = [c for c in compilers if c.cxx20_by_version]
        for compiler in compilers:
            if compile_check and compiler.cxx20_by_version:
                verify_cxx20(compiler, log)
        verified = [c for c in compilers if c.supports_cxx20 and c.cxx20_verified is not False]
        if verified:
            best = verified[0]
            state = "OK" if best.cxx20_verified else "WARN"
            detail = f"{best.label} ({best.executable})"
            if best.cxx20_verified:
                detail += "，concepts/ranges 编译通过"
            report.findings.append(Finding("C++20 编译器", state, detail,
                                           "" if best.cxx20_verified else "版本够但编译检查未通过，建议升级"))
        else:
            detail = f"{compilers[0].label} 版本过低"
            report.findings.append(Finding("C++20 编译器", "FAIL", detail, "需要 GCC>=10 / Clang>=11 / MSVC>=19.29"))

    terminal = probe_terminal()
    report.terminal = terminal
    report.findings.append(Finding(
        "终端编码", "OK" if terminal.utf8 else "WARN",
        f"{terminal.encoding}（{'UTF-8' if terminal.utf8 else '非 UTF-8'}）",
        "" if terminal.utf8 else "Windows: chcp 65001 + 设置 PYTHONUTF8=1",
    ))
    report.findings.append(Finding(
        "终端能力", "OK" if terminal.color else "WARN",
        f"{terminal.program}，颜色={'是' if terminal.color else '否'}，宽={terminal.width}",
        "" if terminal.color else "盲文/半块仍可用，但真彩会退化为 16 色",
    ))

    if path is not None:
        project = probe_dir(path)
        report.project = project
        status = "OK" if project.state is not ProjectState.UNKNOWN else "WARN"
        systems = ", ".join(project.build_systems) or "无"
        detail = f"{project.state.value}，构建系统：{systems}"
        if project.state is ProjectState.UNKNOWN:
            detail += f"（{len(project.files)} 个文件但不识别构建系统）"
        report.findings.append(Finding("当前目录", status, detail,
                                       "" if status == "OK" else "可用 `init` 新建项目，或用单头方式接入"))
    return report


def doctor_exit_code(report: DoctorReport, *, strict: bool = False) -> int:
    if report.failed:
        return 1
    if strict and report.warnings:
        return 1
    return 0


def report_json(report: DoctorReport) -> str:
    return json.dumps(report.as_dict(), ensure_ascii=False, indent=2)
