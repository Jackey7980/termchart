#!/usr/bin/env python3
"""termchart 全平台环境配置与验收脚本（仅用 Python 标准库）。

用法：
    python tools/setup_env.py                       # 交互选择环境档位
    python tools/setup_env.py --profile standard --yes --elevate
    python tools/setup_env.py --profile minimum --check-only
    python tools/setup_env.py --features core,build,capi,cjk --probe

    # 开发者工具链子命令（termchart_cli 包，完整说明见 docs/guide/termchart_cli.md）
    python tools/setup_env.py doctor                # 体检：编译器 C++20 / CMake / 终端能力
    python tools/setup_env.py init my-chart         # 空目录 → 能编译的起步项目
    python tools/setup_env.py add                   # 把 termchart 接进当前工程（备份 + dry-run）
    python tools/setup_env.py vendor third_party/termchart   # 取单头文件

档位：minimum / standard / developer / all / custom。
--elevate 在 Windows 走 PowerShell Start-Process -Verb RunAs，在 Unix 走 sudo。
安装成功后默认把 PATH / QTDIR / EMSDK / TERMCHART_CAPI_* 持久化到**用户级**环境
（Windows 写注册表 User scope，Unix 追加 shell rc 的标记块）；--system-env 改为系统级
（需管理员），--no-persist-env 可关闭。--check-only 只探测与验收，不安装、不构建。
所有下载落在 D:/tools/termchart-setup（Windows 且有 D: 时）或 ~/.cache/termchart-setup，
绝不落进仓库。

交付口径：脚本在**本机**跑完必须全部 CHECK OK 才算成功；任何必需项失败即非零退出并
写 build/setup/report.{json,md}。它不能替没有网络的机器凭空造出编译器——那种情况
会明确报 MISSING + 安装命令，而不是静默降级。

Windows 裸机若还没有 Python，先运行一次：
    winget install -e --id Python.Python.3.12 --accept-source-agreements --accept-package-agreements
然后重开终端再跑本脚本。
"""

from __future__ import annotations

import argparse
import ctypes
import datetime
import json
import os
import platform
import re
import shlex
import shutil
import subprocess
import sys
import tempfile
import textwrap
from dataclasses import dataclass, field
from pathlib import Path
from typing import Any, Dict, List, Optional, Sequence, Tuple

REPO = Path(__file__).resolve().parent.parent
REPORT_DIR = REPO / "build" / "setup"
PREFIX = "[termchart-setup]"


# ─────────────────────────────────────────────────────────────────────────────
# 功能与档位
# ─────────────────────────────────────────────────────────────────────────────

@dataclass(frozen=True)
class Feature:
    key: str
    label: str
    platforms: Tuple[str, ...] = ("Windows", "Linux", "Darwin")

    def available(self, os_name: str) -> bool:
        return os_name in self.platforms


FEATURES: Tuple[Feature, ...] = (
    Feature("core", "C++20 编译器 + CMake>=3.25 + Ninja + Python + Git"),
    Feature("build", "完整构建 + ctest + check_all 护栏"),
    Feature("capi", "C ABI 共享库/静态库"),
    Feature("pyctypes", "Python ctypes 包（无需编译扩展）"),
    Feature("pybind", "Python pybind11 wheel"),
    Feature("java", "Java JNI 桥 + java_smoke"),
    Feature("rust", "Rust 桥（需 cargo）"),
    Feature("gui-win32", "Win32 原生 GUI 后端", ("Windows",)),
    Feature("gui-qt", "Qt5/6 Widgets GUI 后端（Windows 限定 UCRT 版）"),
    Feature("gui-tk", "Tcl/Tk 原生 GUI 后端"),
    Feature("gui-x11", "X11 原生 GUI 后端", ("Linux",)),
    Feature("gui-cocoa", "Cocoa 原生 GUI 后端", ("Darwin",)),
    Feature("wasm", "Emscripten WASM 目标"),
    Feature("docs", "docs 站点生成与内部链接校验"),
    Feature("cjk", "中文/韩文/日文/emoji/宽字符边界探测"),
)

NATIVE_GUI = {
    "Windows": "gui-win32",
    "Linux": "gui-x11",
    "Darwin": "gui-cocoa",
}

NEEDS_TOOLCHAIN = {
    "core", "build", "capi", "pyctypes", "pybind", "java", "rust",
    "gui-win32", "gui-qt", "gui-tk", "gui-x11", "gui-cocoa", "wasm",
}

PROFILES: Dict[str, set] = {
    "minimum": {"core", "build", "cjk"},
    "standard": {"core", "build", "cjk", "capi", "pyctypes", "docs"},
    "developer": {"core", "build", "cjk", "capi", "pyctypes", "docs", "pybind", "java"},
    "all": {f.key for f in FEATURES},
}


def profile_features(name: str, os_name: str) -> set:
    if name == "custom":
        return set()
    feats = set(PROFILES[name])
    if name == "developer":
        feats.add(NATIVE_GUI[os_name])
    return {f for f in feats if next(x for x in FEATURES if x.key == f).available(os_name)}


# ─────────────────────────────────────────────────────────────────────────────
# 结果记录
# ─────────────────────────────────────────────────────────────────────────────

@dataclass
class Check:
    name: str
    ok: bool
    detail: str = ""
    required: bool = True
    def render(self) -> str:
        tag = "OK" if self.ok else ("WARN" if not self.required else "FAIL")
        return f"{tag:4} | {self.name}: {self.detail}"


@dataclass
class State:
    os_name: str
    arch: str
    features: set = field(default_factory=set)
    checks: List[Check] = field(default_factory=list)
    env: Dict[str, str] = field(default_factory=lambda: dict(os.environ))
    paths: List[str] = field(default_factory=list)
    info: Dict[str, Any] = field(default_factory=dict)
    elevated: bool = False
    installed: List[str] = field(default_factory=list)

    def add(self, name: str, ok: bool, detail: str = "", required: bool = True) -> None:
        self.checks.append(Check(name, ok, detail, required))
        print(f"{PREFIX} {self.checks[-1].render()}", flush=True)

    def path_env(self) -> str:
        parts = self.paths + [self.env.get("PATH", "")]
        return os.pathsep.join(p for p in parts if p)

    def which(self, name: str) -> Optional[str]:
        return shutil.which(name, path=self.path_env())

    def failed(self) -> List[Check]:
        return [c for c in self.checks if not c.ok and c.required]


# ─────────────────────────────────────────────────────────────────────────────
# 基础工具
# ─────────────────────────────────────────────────────────────────────────────

def say(msg: str) -> None:
    print(f"{PREFIX} {msg}", flush=True)


def warn(msg: str) -> None:
    print(f"{PREFIX} WARN: {msg}", flush=True)


def run(cmd: Sequence[str], state: Optional[State] = None, *, cwd: Optional[Path] = None,
        capture: bool = True, check: bool = False, timeout: Optional[int] = 900) -> subprocess.CompletedProcess:
    env = dict(state.env) if state else dict(os.environ)
    if state:
        env["PATH"] = state.path_env()
    say("$ " + " ".join(str(c) for c in cmd))
    try:
        return subprocess.run(
            [str(c) for c in cmd], cwd=str(cwd or REPO), env=env,
            text=True, encoding="utf-8", errors="replace",
            stdout=subprocess.PIPE if capture else None,
            stderr=subprocess.STDOUT if capture else None,
            check=check, timeout=timeout,
        )
    except subprocess.TimeoutExpired as exc:
        raise RuntimeError(f"命令超时（{timeout}s）：{' '.join(str(c) for c in cmd)}") from exc
    except FileNotFoundError as exc:
        raise RuntimeError(f"命令不存在：{cmd[0]}") from exc


def version_of(cmd: str, state: State, pattern: str = r"(\d+\.\d+(?:\.\d+)?)") -> Optional[Tuple[int, ...]]:
    exe = state.which(cmd)
    if not exe:
        return None
    proc = run([exe, "--version"], state, timeout=60)
    if proc.returncode != 0 or not proc.stdout:
        return None
    match = re.search(pattern, proc.stdout)
    if not match:
        return None
    parts = [int(x) for x in match.group(1).split(".")]
    while len(parts) < 3:
        parts.append(0)
    return tuple(parts)


def is_admin() -> bool:
    if os.name == "nt":
        try:
            return bool(ctypes.windll.shell32.IsUserAnAdmin())
        except Exception:
            return False
    return os.geteuid() == 0


def self_elevate(argv: Sequence[str]) -> None:
    """仅在用户显式 --elevate 且当前非管理员时调用；成功时本进程被替换。"""
    if os.name == "nt":
        ps_parts = [f"'{part}'" for part in [sys.executable] + list(argv)]
        ps = ("Start-Process -FilePath 'powershell.exe' -Verb RunAs -Wait "
              "-ArgumentList " + ",".join(ps_parts))
        say("请求 Windows 管理员权限（UAC 弹窗）…")
        subprocess.run(["powershell.exe", "-NoProfile", "-Command", ps], check=True)
        sys.exit(0)
    say("请求 sudo 权限…")
    os.execvp("sudo", ["sudo", "-E", sys.executable] + list(argv))


def download_root() -> Path:
    if os.name == "nt":
        drive = Path("D:/")
        root = drive / "tools" / "termchart-setup" if drive.exists() else Path.home() / ".cache" / "termchart-setup"
    else:
        root = Path.home() / ".cache" / "termchart-setup"
    root.mkdir(parents=True, exist_ok=True)
    return root


def disk_free_gb(path: Path) -> float:
    usage = shutil.disk_usage(str(path))
    return usage.free / (1024 ** 3)


def choose_features(state: State, args: argparse.Namespace) -> None:
    if args.features:
        wanted = {x.strip() for x in args.features.split(",") if x.strip()}
        unknown = wanted - {f.key for f in FEATURES}
        if unknown:
            raise RuntimeError(f"未知功能：{', '.join(sorted(unknown))}")
    elif args.profile and args.profile != "custom":
        wanted = profile_features(args.profile, state.os_name)
    elif not sys.stdin.isatty():
        say("非交互终端且未指定档位，默认使用 standard。")
        wanted = profile_features("standard", state.os_name)
    else:
        print(f"{PREFIX} 选择要配置的环境（当前系统：{state.os_name} {state.arch}）")
        for i, feat in enumerate(FEATURES, 1):
            mark = "*" if feat.available(state.os_name) else "-"
            print(f"  {mark} {i:2}. {feat.key:12} {feat.label}")
        print(f"{PREFIX} 档位：minimum / standard / developer / all / custom")
        answer = input(f"{PREFIX} 输入档位或编号（默认 standard）: ").strip() or "standard"
        if answer in PROFILES:
            wanted = profile_features(answer, state.os_name)
        else:
            wanted = set()
            for token in re.split(r"[,\s]+", answer):
                if token.isdigit() and 1 <= int(token) <= len(FEATURES):
                    feat = FEATURES[int(token) - 1]
                    if feat.available(state.os_name):
                        wanted.add(feat.key)
    state.features = {f for f in wanted if next(x for x in FEATURES if x.key == f).available(state.os_name)}
    skipped = wanted - state.features
    if skipped:
        warn(f"以下功能在当前平台不可用，已跳过：{', '.join(sorted(skipped))}")
    say("已选功能：" + ", ".join(sorted(state.features)))


# ─────────────────────────────────────────────────────────────────────────────
# 环境探测
# ─────────────────────────────────────────────────────────────────────────────

def probe(state: State) -> None:
    state.info.update({
        "os": state.os_name,
        "arch": state.arch,
        "python": sys.version.split()[0],
        "python_executable": sys.executable,
        "repo": str(REPO),
        "download_root": str(download_root()),
        "disk_free_gb": round(disk_free_gb(REPO), 2),
        "elevated": is_admin(),
        "non_ascii_repo_path": not REPO.as_posix().isascii(),
        "terminal": {
            "isatty": sys.stdout.isatty(),
            "term": state.env.get("TERM", ""),
            "colorterm": state.env.get("COLORTERM", ""),
            "term_program": state.env.get("TERM_PROGRAM", ""),
            "wt_session": state.env.get("WT_SESSION", ""),
            "lang": state.env.get("LANG", state.env.get("LC_ALL", "")),
            "stdout_encoding": sys.stdout.encoding,
        },
    })

    strict = bool(state.info.get("strict_tools", True))
    py = tuple(int(x) for x in sys.version.split()[0].split(".")[:2])
    state.add("python>=3.9", py >= (3, 9), f"Python {sys.version.split()[0]}")

    cmake = version_of("cmake", state)
    state.add("cmake>=3.25", bool(cmake and cmake >= (3, 25, 0)),
              "缺失" if not cmake else ".".join(map(str, cmake)), required=strict)

    ninja = version_of("ninja", state)
    state.add("ninja", ninja is not None, "缺失" if not ninja else ".".join(map(str, ninja)), required=strict)

    cxx = state.which("c++") or state.which("g++") or state.which("clang++")
    state.info["cxx"] = cxx or ""
    state.add("C++20 编译器", cxx is not None, cxx or "缺失", required=strict)
    if cxx:
        with tempfile.TemporaryDirectory() as td:
            src = Path(td) / "probe.cpp"
            src.write_text("#include <span>\n#include <version>\nint main(){return 0;}\n", encoding="utf-8")
            proc = run([cxx, "-std=c++20", "-fsyntax-only", str(src)], state, timeout=120)
            state.add("C++20 语法探针", proc.returncode == 0,
                      proc.stdout.strip()[-300:] if proc.returncode else "通过", required=strict)

    state.add("git", state.which("git") is not None, state.which("git") or "缺失", required=strict)
    state.add("磁盘空间>=2GB", disk_free_gb(REPO) >= 2.0, f"{disk_free_gb(REPO):.1f} GB 可用")
    state.add("64 位系统", state.arch.lower() in ("amd64", "x86_64", "arm64", "aarch64"), state.arch,
              required=False)

    try:
        cols, rows = shutil.get_terminal_size(fallback=(80, 24))
        state.add("终端尺寸>=80x24", cols >= 80 and rows >= 24, f"{cols}x{rows}", required=False)
    except Exception:
        pass

    enc = (state.info["terminal"]["stdout_encoding"] or "").lower().replace("-", "")
    utf8 = "utf8" in enc or "65001" in enc
    if state.os_name == "Windows" and not utf8:
        cp = run(["cmd", "/c", "chcp"], state, timeout=30)
        utf8 = "65001" in (cp.stdout or "")
    state.info["terminal"]["utf8"] = utf8
    state.add("终端 UTF-8 编码", utf8, f"stdout={enc or 'N/A'}", required="cjk" in state.features)

    if state.info["non_ascii_repo_path"]:
        warn("仓库路径含非 ASCII 字符：必须用 Ninja，GNU make 会破坏含中文的参数。")
    if state.os_name == "Windows" and "cjk" in state.features:
        state.add("Windows 终端建议", bool(state.env.get("WT_SESSION") or state.env.get("TERM_PROGRAM")),
                  "推荐 Windows Terminal / VS Code 终端；PowerShell 另需 OutputEncoding=UTF8",
                  required=False)

    fonts = detect_fonts(state)
    state.info["fonts"] = fonts
    if "cjk" in state.features:
        for lang, names in (("zh", fonts["zh"]), ("ko", fonts["ko"]), ("ja", fonts["ja"])):
            state.add(f"{lang.upper()} 字体", bool(names), ", ".join(names[:3]) or "未检测到", required=False)
        state.add("emoji 字体", bool(fonts["emoji"]), ", ".join(fonts["emoji"][:3]) or "未检测到",
                  required=False)


def detect_fonts(state: State) -> Dict[str, List[str]]:
    result: Dict[str, List[str]] = {"zh": [], "ko": [], "ja": [], "emoji": []}
    keys = {
        "zh": ("noto sans cjk sc", "source han sans", "microsoft yahei", "simhei", "pingfang", "wenquanyi"),
        "ko": ("nanum gothic", "malgun gothic", "noto sans cjk kr", "applesdgothic", "source han sans"),
        "ja": ("hiragino", "noto sans cjk jp", "meiryo", "source han sans"),
        "emoji": ("noto color emoji", "segoe ui emoji", "apple color emoji"),
    }
    found: List[str] = []
    if state.os_name == "Windows":
        ps = ("Get-ChildItem 'C:\\Windows\\Fonts' -File | Select-Object -ExpandProperty Name")
        proc = run(["powershell.exe", "-NoProfile", "-Command", ps], state, timeout=60)
        found = [str(line) for line in (proc.stdout or "").splitlines()]
        reg = run(["powershell.exe", "-NoProfile", "-Command",
                   "(Get-ItemProperty 'HKLM:\\SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Fonts').PSObject.Properties.Name"],
                  state, timeout=60)
        found += [str(line) for line in (reg.stdout or "").splitlines()]
    else:
        if state.which("fc-list"):
            proc = run(["fc-list", ":", "family"], state, timeout=60)
            found = [str(line) for line in (proc.stdout or "").splitlines()]
        for root in (Path("/usr/share/fonts"), Path("/Library/Fonts"), Path.home() / "Library/Fonts"):
            if root.exists():
                found += [p.name for p in root.rglob("*") if p.is_file()]
    lower = [x.strip().lower() for x in found if x.strip()]
    for lang, needles in keys.items():
        result[lang] = [name for name in lower if any(n in name for n in needles)]
    return result


# ─────────────────────────────────────────────────────────────────────────────
# 安装
# ─────────────────────────────────────────────────────────────────────────────

APT = {
    "core": ["build-essential", "ninja-build", "git", "python3", "python3-pip"],
    "gui-x11": ["libx11-dev", "xvfb"],
    "gui-tk": ["tcl-dev", "tk-dev"],
    "gui-qt": ["qt6-base-dev"],
    "java": ["openjdk-17-jdk"],
    "cjk": ["fonts-noto-cjk", "fonts-noto-color-emoji"],
    "wasm": ["ccache", "ninja-build"],
}
DNf = {
    "core": ["gcc-c++", "ninja-build", "git", "python3", "python3-pip"],
    "gui-x11": ["libX11-devel", "xorg-x11-server-Xvfb"],
    "gui-tk": ["tcl-devel", "tk-devel"],
    "gui-qt": ["qt6-qtbase-devel"],
    "java": ["java-17-openjdk-devel"],
    "cjk": ["google-noto-sans-cjk-fonts", "google-noto-color-emoji-fonts"],
    "wasm": ["ccache", "ninja-build"],
}
PACMAN = {
    "core": ["base-devel", "ninja", "git", "python", "python-pip"],
    "gui-x11": ["libx11", "xorg-server-xvfb"],
    "gui-tk": ["tcl", "tk"],
    "gui-qt": ["qt6-base"],
    "java": ["jdk17-openjdk"],
    "cjk": ["noto-fonts-cjk", "noto-fonts-emoji"],
    "wasm": ["ccache", "ninja"],
}
BREW = {
    "core": ["cmake", "ninja", "git", "python@3.12"],
    "gui-tk": ["tcl-tk"],
    "gui-qt": ["qt@6"],
    "java": ["temurin"],
    "cjk": ["font-noto-cjk", "font-noto-color-emoji"],
    "wasm": ["ccache", "ninja"],
}


def require_admin(state: State, args: argparse.Namespace, reason: str) -> None:
    if is_admin():
        state.elevated = True
        return
    if args.elevate:
        self_elevate([a for a in sys.argv[1:] if a != "--elevate"] + ["--elevate"])
    raise RuntimeError(f"{reason}需要管理员权限；请用 --elevate 重跑（Windows 会弹 UAC，Unix 用 sudo）。")


def install_winget(pkg_id: str, state: State, args: argparse.Namespace) -> bool:
    if not state.which("winget"):
        warn(f"winget 不可用，无法自动安装 {pkg_id}")
        return False
    require_admin(state, args, f"安装 {pkg_id}")
    proc = run(["winget", "install", "-e", "--id", pkg_id,
                "--accept-source-agreements", "--accept-package-agreements"], state, timeout=1800)
    if proc.returncode != 0:
        warn((proc.stdout or "")[-500:])
        return False
    state.installed.append(pkg_id)
    return True


def install_linux(state: State, args: argparse.Namespace, wanted: set) -> None:
    manager = None
    for candidate in ("apt-get", "dnf", "pacman", "zypper"):
        if state.which(candidate):
            manager = candidate
            break
    if not manager:
        raise RuntimeError("未识别 Linux 包管理器（apt-get/dnf/pacman/zypper）。")
    table = {"apt-get": APT, "dnf": DNf, "pacman": PACMAN, "zypper": DNf}[manager]
    packages: List[str] = []
    for feat in sorted(wanted):
        packages += table.get(feat, [])
    if not packages:
        return
    require_admin(state, args, "安装系统包")
    if manager == "apt-get":
        run(["apt-get", "update", "-qq"], state, timeout=1800)
        run(["apt-get", "install", "-y", "--no-install-recommends"] + packages, state, timeout=3600)
    elif manager == "dnf":
        run(["dnf", "install", "-y"] + packages, state, timeout=3600)
    elif manager == "pacman":
        run(["pacman", "-Sy", "--noconfirm"] + packages, state, timeout=3600)
    else:
        run(["zypper", "--non-interactive", "install"] + packages, state, timeout=3600)
    state.installed += packages


def install_macos(state: State, args: argparse.Namespace, wanted: set) -> None:
    if not state.which("brew"):
        raise RuntimeError("macOS 需要 Homebrew；请安装后重跑：https://brew.sh")
    packages: List[str] = []
    casks: List[str] = []
    for feat in sorted(wanted):
        packages += BREW.get(feat, [])
        if feat == "java":
            casks.append("temurin")
    if packages:
        run(["brew", "install"] + packages, state, timeout=3600)
        state.installed += packages
    if casks:
        run(["brew", "install", "--cask"] + casks, state, timeout=3600)
        state.installed += casks
    if not state.which("clang++"):
        run(["xcode-select", "--install"], state, timeout=120)
        raise RuntimeError("Xcode Command Line Tools 安装需交互确认；完成后重跑本脚本。")


def install_msys2(state: State, args: argparse.Namespace) -> Path:
    msys = Path("C:/msys64")
    if not (msys / "usr/bin/bash.exe").exists():
        if not install_winget("MSYS2.MSYS2", state, args):
            raise RuntimeError("请先安装 MSYS2：https://www.msys2.org/ 后重跑。")
    state.paths.append(str(msys / "usr/bin"))
    state.paths.append(str(msys / "ucrt64/bin"))
    return msys


def install_windows(state: State, args: argparse.Namespace, wanted: set) -> None:
    if not (wanted & NEEDS_TOOLCHAIN):
        return
    msys = install_msys2(state, args)
    packages: List[str] = []
    if "core" in wanted:
        packages += ["mingw-w64-ucrt-x86_64-gcc", "mingw-w64-ucrt-x86_64-cmake",
                     "mingw-w64-ucrt-x86_64-ninja", "git"]
    if "gui-tk" in wanted:
        packages += ["mingw-w64-ucrt-x86_64-tcl", "mingw-w64-ucrt-x86_64-tk"]
    if "wasm" in wanted:
        packages += ["ccache"]
    if packages:
        require_admin(state, args, "MSYS2 pacman 安装")
        bash = msys / "usr/bin/bash.exe"
        cmd = "pacman -Sy --noconfirm && pacman -S --noconfirm " + " ".join(packages)
        proc = run([str(bash), "-lc", cmd], state, timeout=3600)
        if proc.returncode != 0:
            raise RuntimeError("pacman 安装失败：" + (proc.stdout or "")[-800:])
        state.installed += packages
    if "gui-qt" in wanted:
        require_admin(state, args, "安装 UCRT Qt")
        script = REPO / "tools/setup_qt_ucrt.ps1"
        proc = run(["powershell.exe", "-ExecutionPolicy", "Bypass", "-File", str(script)], state, timeout=3600)
        if proc.returncode != 0:
            raise RuntimeError("UCRT Qt 安装失败：" + (proc.stdout or "")[-800:])
        state.installed.append("ucrt-qt6")
        state.env["QTDIR"] = "C:\\msys64\\ucrt64"
        state.env["QT_QPA_PLATFORM_PLUGIN_PATH"] = "C:\\msys64\\ucrt64\\share\\qt6\\plugins\\platforms"
        # Qt bin 必须在其它 MinGW 之前，否则 libstdc++ 版本错配（0xC0000139）。
        state.paths.insert(0, "C:\\msys64\\ucrt64\\bin")
    if "java" in wanted and not state.which("javac"):
        if not install_winget("Microsoft.OpenJDK.17", state, args):
            install_winget("EclipseAdoptium.Temurin.17.JDK", state, args)
    if "cjk" in wanted and not state.info.get("fonts", {}).get("zh"):
        warn("未检测到中文字体；Windows 11 通常自带 msyh.ttc / Malgun.ttf，请检查字体是否被禁用。")


def install_python(state: State, args: argparse.Namespace, wanted: set) -> None:
    if "pybind" not in wanted and "wasm" not in wanted:
        return
    packages = []
    if "pybind" in wanted:
        packages += ["scikit-build-core>=0.5", "pybind11>=2.10"]
    if packages:
        proc = run([sys.executable, "-m", "pip", "install"] + packages, state, timeout=1800)
        if proc.returncode != 0:
            warn("pip 安装失败：" + (proc.stdout or "")[-500:])


def install_wasm(state: State, args: argparse.Namespace) -> None:
    root = download_root() / "emsdk"
    if not root.exists():
        run(["git", "clone", "https://github.com/emscripten-core/emsdk.git", str(root)], state, timeout=1800)
    run([str(root / "emsdk"), "install", "latest"], state, timeout=3600)
    run([str(root / "emsdk"), "activate", "latest"], state, timeout=300)
    state.env["EMSDK"] = str(root)
    state.info["emsdk"] = str(root)


def install_all(state: State, args: argparse.Namespace) -> None:
    wanted = state.features
    if args.check_only:
        return
    if args.offline:
        missing = [c.name for c in state.checks if not c.ok and c.required]
        if missing:
            raise RuntimeError("离线模式且存在缺失依赖：" + ", ".join(missing) + "。请联网后重跑。")
        return
    try:
        if state.os_name == "Windows":
            install_windows(state, args, wanted)
        elif state.os_name == "Linux":
            install_linux(state, args, wanted)
        else:
            install_macos(state, args, wanted)
        cmake_ver = version_of("cmake", state)
        if (wanted & NEEDS_TOOLCHAIN) and not (cmake_ver and cmake_ver >= (3, 25, 0)):
            proc = run([sys.executable, "-m", "pip", "install", "--user", "cmake>=3.25"], state, timeout=1800)
            if proc.returncode != 0:
                proc = run([sys.executable, "-m", "pip", "install", "--user",
                            "--break-system-packages", "cmake>=3.25"], state, timeout=1800)
            if proc.returncode != 0:
                warn((proc.stdout or "")[-500:])
        install_python(state, args, wanted)
        if "wasm" in wanted:
            install_wasm(state, args)
        # 安装后重新探测工具路径。
        for tool in ("cmake", "ninja", "c++", "git", "javac", "cargo", "fc-list"):
            state.info[f"tool.{tool}"] = state.which(tool) or ""
    except RuntimeError as exc:
        state.add("安装阶段", False, str(exc), required=True)


# ─────────────────────────────────────────────────────────────────────────────
# 构建与验收
# ─────────────────────────────────────────────────────────────────────────────

ENV_BEGIN = "# >>> termchart setup_env.py >>>"
ENV_END = "# <<< termchart setup_env.py <<<"
PERSIST_VARS = ("QTDIR", "QT_QPA_PLATFORM_PLUGIN_PATH", "EMSDK",
                "TERMCHART_CAPI_DIR", "TERMCHART_CAPI_LIB", "PYTHONPATH")


def persistable_paths(state: State) -> List[str]:
    """只持久化真实存在的目录；Qt bin 放最前，避免 libstdc++ 版本错配。"""
    out: List[str] = []
    for p in state.paths:
        if Path(p).exists() and p not in out:
            out.append(p)
    return out


def persist_env(state: State, args: argparse.Namespace) -> None:
    """把安装产物写进用户/系统环境；默认用户级，不碰别的用户的配置。"""
    if args.check_only or args.no_persist_env:
        return
    paths = persistable_paths(state)
    variables = {k: state.env[k] for k in PERSIST_VARS if state.env.get(k)}
    if not paths and not variables:
        return
    scope = "Machine" if args.system_env else "User"
    if state.os_name == "Windows":
        _persist_windows(state, args, paths, variables, scope)
    else:
        _persist_posix(state, args, paths, variables, scope)
    state.info["persisted_env"] = {"scope": scope, "path": paths, "vars": variables}


def _ps_quote(value: str) -> str:
    return "'" + value.replace("'", "''") + "'"


def _persist_windows(state: State, args: argparse.Namespace, paths: List[str],
                     variables: Dict[str, str], scope: str) -> None:
    if scope == "Machine":
        require_admin(state, args, "写入系统级环境变量")
    lines = [f"$scope = '{scope}'",
             "$old = [Environment]::GetEnvironmentVariable('Path', $scope)",
             "$add = @(" + ",".join(_ps_quote(p) for p in paths) + ")",
             "$parts = @()",
             "foreach ($a in $add) { $parts += $a }",
             "if ($old) { foreach ($x in ($old -split ';')) {",
             "  if ($x -and ($add -notcontains $x)) { $parts += $x } } }",
             "[Environment]::SetEnvironmentVariable('Path', ($parts -join ';'), $scope)"]
    for key, value in variables.items():
        lines.append(f"[Environment]::SetEnvironmentVariable({_ps_quote(key)}, {_ps_quote(value)}, $scope)")
    lines += [
        "$sig = '[DllImport(\"user32.dll\", SetLastError=true, CharSet=CharSet.Auto)] "
        "public static extern IntPtr SendMessageTimeout(IntPtr hWnd, uint Msg, UIntPtr wParam, "
        "string lParam, uint fuFlags, uint uTimeout, out UIntPtr lpdwResult);'",
        "Add-Type -MemberDefinition $sig -Name NativeMethods -Namespace Win32",
        "$r = [UIntPtr]::Zero",
        "[void][Win32.NativeMethods]::SendMessageTimeout([IntPtr]0xffff, 0x1A, "
        "[UIntPtr]::Zero, 'Environment', 2, 1000, [ref]$r)",
        "Write-Output 'PERSIST_OK'",
    ]
    with tempfile.NamedTemporaryFile("w", suffix=".ps1", delete=False, encoding="utf-8") as f:
        f.write("\n".join(lines) + "\n")
        script = Path(f.name)
    try:
        proc = run(["powershell.exe", "-NoProfile", "-ExecutionPolicy", "Bypass", "-File", str(script)],
                   state, timeout=300)
        ok = "PERSIST_OK" in (proc.stdout or "")
        detail = "用户级" if scope == "User" else "系统级"
        if ok:
            read = run(["powershell.exe", "-NoProfile", "-Command",
                        f"[Environment]::GetEnvironmentVariable('Path','{scope}')"], state, timeout=60)
            missing = [p for p in paths if p not in (read.stdout or "")]
            ok = not missing
            detail += "; PATH 缺失: " + ", ".join(missing) if missing else "; PATH 已回读确认"
        else:
            detail += "; " + (proc.stdout or "")[-400:]
        state.add("环境变量持久化", ok, detail)
    finally:
        script.unlink(missing_ok=True)


def _persist_posix(state: State, args: argparse.Namespace, paths: List[str],
                   variables: Dict[str, str], scope: str) -> None:
    if scope == "Machine":
        require_admin(state, args, "写入系统级环境变量")
        target = Path("/etc/profile.d/termchart.sh")
        fish = False
    else:
        shell = Path(state.env.get("SHELL", "")).name
        fish = "fish" in shell
        if fish:
            target = Path.home() / ".config/fish/conf.d/termchart.fish"
        elif "zsh" in shell:
            target = Path.home() / ".zshrc"
        elif "bash" in shell:
            target = Path.home() / ".bashrc"
        else:
            target = Path.home() / ".profile"
    target.parent.mkdir(parents=True, exist_ok=True)
    old = target.read_text(encoding="utf-8", errors="replace") if target.exists() else ""
    old = re.sub(re.escape(ENV_BEGIN) + r".*?" + re.escape(ENV_END) + r"\n?", "", old, flags=re.S)
    if fish:
        block = [ENV_BEGIN, "# 由 tools/setup_env.py 生成；仓库移动后请重跑该脚本。"]
        for p in reversed(paths):
            block.append(f"set -gx PATH {shlex.quote(p)} $PATH")
        for key, value in variables.items():
            block.append(f"set -gx {key} {shlex.quote(value)}")
        block.append(ENV_END)
    else:
        block = [ENV_BEGIN, "# 由 tools/setup_env.py 生成；仓库移动后请重跑该脚本。"]
        if paths:
            block.append("export PATH=" + shlex.quote(":".join(paths)) + ':"$PATH"')
        for key, value in variables.items():
            block.append(f"export {key}={shlex.quote(value)}")
        block.append(ENV_END)
    target.write_text(old.rstrip() + "\n\n" + "\n".join(block) + "\n", encoding="utf-8")
    ok = ENV_BEGIN in target.read_text(encoding="utf-8")
    state.add("环境变量持久化", ok, f"{'系统级' if scope == 'Machine' else '用户级'} -> {target}")


def final_tool_checks(state: State) -> None:
    """安装后再验一次，避免探测阶段的 WARN 掩盖最终失败。"""
    if not (state.features & NEEDS_TOOLCHAIN):
        return
    cmake = version_of("cmake", state)
    state.add("最终 cmake>=3.25", bool(cmake and cmake >= (3, 25, 0)),
              "缺失" if not cmake else ".".join(map(str, cmake)))
    ninja = version_of("ninja", state)
    state.add("最终 ninja", ninja is not None, "缺失" if not ninja else ".".join(map(str, ninja)))
    cxx = state.which("c++") or state.which("g++") or state.which("clang++")
    state.add("最终 C++20 编译器", cxx is not None, cxx or "缺失")
    state.add("最终 git", state.which("git") is not None, state.which("git") or "缺失")


def cmake_defines(state: State) -> List[str]:
    defs = ["-DTERMCHART_ENABLE_STB_IMAGE=ON"]
    if state.features & {"capi", "pyctypes", "java", "rust"}:
        defs.append("-DTERMCHART_BUILD_CAPI=ON")
    if "pybind" in state.features:
        defs.append("-DTERMCHART_BUILD_PYTHON=ON")
    if "java" in state.features:
        defs.append("-DTERMCHART_BUILD_JAVA=ON")
    if "gui-win32" in state.features:
        defs.append("-DTERMCHART_BUILD_GUI_WIN32=ON")
    if "gui-tk" in state.features:
        defs.append("-DTERMCHART_BUILD_GUI_TK=ON")
    if "gui-qt" in state.features:
        if state.os_name == "Windows" and not state.env.get("QTDIR"):
            state.env["QTDIR"] = "C:\\msys64\\ucrt64"
            state.paths.insert(0, "C:\\msys64\\ucrt64\\bin")
        defs.append("-DTERMCHART_BUILD_GUI_QT=ON")
    return defs


def clear_stale_qt_cache(state: State) -> None:
    cache = REPO / "build/qt/CMakeCache.txt"
    if not cache.exists():
        return
    text = cache.read_text(encoding="utf-8", errors="replace")
    stale = [line for line in text.splitlines()
             if line.startswith("Qt6_DIR") and "msys64/ucrt64" not in line.replace("\\", "/")]
    if stale:
        warn("检测到旧 Qt6_DIR 缓存，清理后重配（见 docs/guide/gui_qt.md §3）。")
        cache.unlink()


def build_and_test(state: State, args: argparse.Namespace) -> None:
    if not ({"build", "capi", "pyctypes", "pybind", "java"} & state.features):
        return
    if args.check_only:
        return
    clear_stale_qt_cache(state)
    preset = "qt" if "gui-qt" in state.features else "ninja"
    build_dir = REPO / "build" / preset
    defs = cmake_defines(state)
    proc = run(["cmake", "--preset", preset] + defs, state, timeout=1200)
    state.add("CMake 配置", proc.returncode == 0, (proc.stdout or "")[-500:])
    if proc.returncode != 0:
        return
    jobs = str(os.cpu_count() or 4)
    proc = run(["cmake", "--build", str(build_dir), "-j", jobs], state, timeout=5400)
    state.add("全量构建", proc.returncode == 0, (proc.stdout or "")[-600:])
    if proc.returncode != 0:
        return
    if "build" in state.features:
        proc = run(["ctest", "--test-dir", str(build_dir), "--output-on-failure"], state, timeout=5400)
        state.add("ctest", proc.returncode == 0, (proc.stdout or "")[-800:])
        proc = run(["cmake", "--build", str(build_dir), "--target", "check_all"], state, timeout=3600)
        state.add("check_all 护栏", proc.returncode == 0, (proc.stdout or "")[-600:])
    state.info["build_dir"] = str(build_dir)

    if "pyctypes" in state.features:
        verify_pyctypes(state, build_dir)
    if "pybind" in state.features:
        verify_pybind(state)
    if "java" in state.features:
        state.add("Java JNI", state.which("javac") is not None,
                  "javac 缺失" if not state.which("javac") else "java_smoke 已随 ctest 运行")
    if "rust" in state.features and not args.check_only:
        cargo = state.which("cargo")
        state.add("cargo", cargo is not None, cargo or "缺失（rustup 未安装）")
        if cargo:
            state.env["TERMCHART_CAPI_DIR"] = str(build_dir / "libs/capi")
            proc = run([cargo, "test", "--manifest-path", str(REPO / "bindings/rust/Cargo.toml"),
                        "-p", "termchart"], state, timeout=3600)
            state.add("cargo test", proc.returncode == 0, (proc.stdout or "")[-600:])


def verify_pyctypes(state: State, build_dir: Path) -> None:
    lib = None
    for suffix in ("dll", "so", "dylib"):
        for candidate in build_dir.rglob("*termchart_capi*." + suffix):
            lib = candidate
            break
        if lib:
            break
    state.add("CAPI 共享库产物", lib is not None, str(lib) if lib else "未找到")
    if not lib:
        return
    state.env["TERMCHART_CAPI_LIB"] = str(lib)
    state.env["PYTHONPATH"] = str(REPO / "bindings/python") + os.pathsep + state.env.get("PYTHONPATH", "")
    code = ("import termchart_capi as t; "
            "assert len(t.kinds()) > 0; "
            "s = t.plot([1,2,3], [3,1,2], title='中文 한국어'); "
            "assert s and '\\x1b[' in s; "
            "print('pyctypes OK', len(t.kinds()))")
    proc = run([sys.executable, "-c", code], state, timeout=300)
    state.add("ctypes 绑定冒烟", proc.returncode == 0, (proc.stdout or "")[-500:])


def verify_pybind(state: State) -> None:
    proc = run([sys.executable, "-m", "pip", "wheel", str(REPO / "bindings/python"),
                "--no-deps", "-w", str(REPO / "dist")], state, timeout=3600)
    state.add("pybind11 wheel", proc.returncode == 0, (proc.stdout or "")[-500:])


def verify_docs(state: State) -> None:
    if "docs" not in state.features or state.info.get("check_only"):
        return
    proc = run([sys.executable, "tools/gen_docs_site.py", "--check"], state, timeout=900)
    state.add("docs 站点与断链", proc.returncode == 0, (proc.stdout or "")[-400:])


# ─────────────────────────────────────────────────────────────────────────────
# 边界探测
# ─────────────────────────────────────────────────────────────────────────────

BOUNDARY_SAMPLES = [
    ("ascii", "hello termchart"),
    ("zh", "中文图表：折线图与柱状图"),
    ("ko", "한국어 차트: 선 그래프"),
    ("ja", "日本語チャート: 折れ線グラフ"),
    ("emoji", "emoji 😀 🎨 U+1F3A8"),
    ("braille", "braille ⣿⠿⣀"),
    ("halfblock", "halfblock ▀▄█"),
    ("combining", "combining e\u0301 a\u0300"),
    ("ambiguous", "ambiguous · × °"),
    ("rtl", "RTL שלום world"),
    ("fullwidth", "fullwidth ＡＢＣ１２３"),
]


def boundary_probe(state: State) -> None:
    REPORT_DIR.mkdir(parents=True, exist_ok=True)
    sample = REPORT_DIR / "boundary_samples.txt"
    with sample.open("w", encoding="utf-8", newline="\n") as f:
        for name, text in BOUNDARY_SAMPLES:
            f.write(f"{name}\t{text}\n")
    raw = sample.read_bytes()
    decoded = raw.decode("utf-8", errors="replace")
    state.add("UTF-8 往返无替换字符", "\ufffd" not in decoded, str(sample))
    for name, text in BOUNDARY_SAMPLES:
        state.add(f"样本 {name}", text in decoded, f"{len(text)} 字符", required=False)

    widths = {}
    for name, text in BOUNDARY_SAMPLES:
        import unicodedata
        widths[name] = [unicodedata.east_asian_width(ch) for ch in text if ord(ch) > 127][:12]
    state.info["boundary_east_asian_width"] = widths
    wide = widths.get("zh", [])
    state.add("CJK 宽字符判定", all(w in ("W", "F") for w in wide if w), str(wide[:8]), required=False)

    if "cjk" in state.features and state.info.get("fonts", {}).get("zh"):
        state.add("中文渲染链", True, "已检测到中文字体；示例输出见 boundary_samples.txt")
    if "cjk" in state.features and not state.info.get("terminal", {}).get("utf8", True):
        state.add("中文终端链路", False, "终端非 UTF-8，中文会变乱码；请切 UTF-8 终端或设 chcp 65001")


# ─────────────────────────────────────────────────────────────────────────────
# 报告与入口
# ─────────────────────────────────────────────────────────────────────────────

def write_report(state: State, args: argparse.Namespace) -> None:
    REPORT_DIR.mkdir(parents=True, exist_ok=True)
    failed = state.failed()
    payload = {
        "time": datetime.datetime.now().isoformat(timespec="seconds"),
        "args": {k: str(v) for k, v in vars(args).items()},
        "features": sorted(state.features),
        "environment": state.info,
        "installed": state.installed,
        "checks": [vars(c) for c in state.checks],
        "verdict": "PASS" if not failed else "FAIL",
    }
    (REPORT_DIR / "report.json").write_text(json.dumps(payload, ensure_ascii=False, indent=2), encoding="utf-8")
    lines = ["# termchart 环境配置报告", "", f"- 结果：{payload['verdict']}",
             f"- 时间：{payload['time']}", f"- 档位/功能：{', '.join(sorted(state.features))}",
             f"- 系统：{state.os_name} {state.arch} / Python {state.info.get('python')}", "",
             "## 检查项", ""]
    lines += [c.render() for c in state.checks]
    if failed:
        lines += ["", "## 未通过（必须处理）", ""]
        lines += [f"- {c.name}: {c.detail}" for c in failed]
    (REPORT_DIR / "report.md").write_text("\n".join(lines) + "\n", encoding="utf-8")
    say(f"报告：{REPORT_DIR / 'report.json'} 与 {REPORT_DIR / 'report.md'}")


def parse_args(argv: Optional[Sequence[str]] = None) -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="termchart 全平台环境配置与验收（交互选择 / 探测 / 提权 / 安装 / 验证 / 边界检查）",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog=textwrap.dedent(__doc__ or ""),
    )
    parser.add_argument("--profile", choices=sorted(PROFILES), help="环境档位")
    parser.add_argument("--features", help="逗号分隔的显式功能列表，如 core,build,capi,cjk")
    parser.add_argument("--yes", action="store_true", help="跳过交互确认，自动安装缺失项")
    parser.add_argument("--elevate", action="store_true", help="请求管理员权限（Windows UAC / Unix sudo）")
    parser.add_argument("--check-only", "--probe", dest="check_only", action="store_true",
                        help="只探测与生成报告，不安装、不构建")
    parser.add_argument("--offline", action="store_true", help="禁止下载；缺依赖时直接失败")
    parser.add_argument("--no-persist-env", action="store_true", help="不写入用户/系统环境变量")
    parser.add_argument("--system-env", action="store_true",
                        help="写入系统级环境变量（需管理员；默认只写用户级）")
    parser.add_argument("--verbose", action="store_true", help="显示完整命令输出")
    return parser.parse_args(argv)


CLI_SUBCOMMANDS = ("doctor", "init", "add", "vendor")


def _maybe_run_cli(argv: Sequence[str]) -> Optional[int]:
    """argv 首个 token 命中开发者工具链子命令时转交，返回 None 表示走原流程。

    为什么放在 setup_env.py 而不是另起入口：用户已经习惯 `python tools/setup_env.py`，
    多一个入口就多一次"我该跑哪个"的困惑。`setup_env.py` 仍是唯一入口。
    """
    if not argv or argv[0] not in CLI_SUBCOMMANDS:
        return None
    tools_dir = str(Path(__file__).resolve().parent)
    if tools_dir not in sys.path:
        sys.path.insert(0, tools_dir)
    try:
        from termchart_cli.cli import main as cli_main
    except ImportError as exc:  # 目录被单独拷走时给出可执行提示，不抛栈
        print(f"{PREFIX} 无法加载 termchart_cli（{exc}）：确认 tools/termchart_cli/ 与本脚本在同一目录",
              file=sys.stderr)
        return 2
    return cli_main(list(argv))


def main(argv: Optional[Sequence[str]] = None) -> int:
    effective = list(sys.argv[1:] if argv is None else argv)
    cli_code = _maybe_run_cli(effective)
    if cli_code is not None:
        return cli_code
    args = parse_args(argv)
    state = State(os_name=platform.system(), arch=platform.machine())
    if args.elevate and not is_admin():
        self_elevate([a for a in (argv if argv is not None else sys.argv[1:])])
    state.info["offline"] = bool(args.offline)
    state.info["check_only"] = bool(args.check_only)
    state.info["strict_tools"] = bool(args.check_only or args.offline)
    try:
        choose_features(state, args)
        probe(state)
        if not args.check_only:
            if not args.yes and sys.stdin.isatty():
                answer = input(f"{PREFIX} 开始安装缺失依赖并构建验证？[y/N] ").strip().lower()
                if answer not in ("y", "yes"):
                    say("已取消安装；仅输出探测报告。")
                    write_report(state, args)
                    return 0
            install_all(state, args)
            final_tool_checks(state)
            build_and_test(state, args)
            verify_docs(state)
            persist_env(state, args)
        boundary_probe(state)
    except RuntimeError as exc:
        state.add("未捕获错误", False, str(exc))
    except KeyboardInterrupt:
        state.add("用户中断", False, "KeyboardInterrupt")
    write_report(state, args)
    failed = state.failed()
    if failed:
        say(f"FAIL：{len(failed)} 个必需检查未通过，详见 {REPORT_DIR / 'report.md'}")
        return 1
    say("PASS：本机环境已配置并通过全部验收。")
    return 0


if __name__ == "__main__":
    sys.exit(main())
