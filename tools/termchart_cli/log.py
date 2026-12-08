"""终端输出 + 文件日志（仅标准库）。

为什么不用 colorama / rich：全仓工具链（tools/*.py、CI guardrails）一直只用
标准库，新增第三方依赖会让 `python tools/setup_env.py doctor` 在一台没装 pip
包的机器上直接 import 失败——工具的启动成本必须为零。ANSI 转义在 Windows
需要先开 VT（`SetConsoleMode` 的 `ENABLE_VIRTUAL_TERMINAL_PROCESSING`），
开不起来就自动退化为纯文本，不报错。

日志同时落盘（默认 `<项目>/.termchart/termchart_setup.log`，`setup` 子命令仍用
`build/setup/`）。落盘内容**去掉 ANSI**，否则用编辑器看日志会满屏乱码。
"""

from __future__ import annotations

import datetime
import os
import sys
from pathlib import Path
from typing import Optional, TextIO

PREFIX = "[termchart-cli]"

_RESET = "\x1b[0m"
_STYLES = {
    "step": "\x1b[36;1m",   # 青
    "ok": "\x1b[32;1m",     # 绿
    "warn": "\x1b[33;1m",   # 黄
    "err": "\x1b[31;1m",    # 红
    "dim": "\x1b[2m",
    "bold": "\x1b[1m",
}


def _enable_windows_vt() -> bool:
    """给当前控制台打开 ANSI 处理；失败返回 False（调用方退化纯文本）。"""
    if os.name != "nt":
        return True
    try:
        import ctypes

        kernel32 = ctypes.windll.kernel32
        handle = kernel32.GetStdHandle(-11)  # STD_OUTPUT_HANDLE
        mode = ctypes.c_uint32()
        if not kernel32.GetConsoleMode(handle, ctypes.byref(mode)):
            return False
        enable_vt = 0x0004
        return bool(kernel32.SetConsoleMode(handle, mode.value | enable_vt))
    except Exception:  # noqa: BLE001 —— 任何异常都只意味着"没有颜色"
        return False


class Log:
    """控制台 + 文件双写日志。

    color：None = 自动（tty 且环境未禁用），True/False 强制。
    quiet：只保留 warn/err（脚本化场景）。
    verbose：追加命令原文等调试细节。
    """

    def __init__(
        self,
        path: Optional[Path] = None,
        *,
        color: Optional[bool] = None,
        quiet: bool = False,
        verbose: bool = False,
        stream: Optional[TextIO] = None,
    ) -> None:
        self.stream = stream or sys.stdout
        self.verbose_enabled = verbose
        self.quiet = quiet
        # 英文版 Windows 的控制台代码页可能编不出中文（cp437/cp1252），
        # 那样 print 会抛 UnicodeEncodeError 把体检打断。改成替换字符，
        # 最坏情况显示 "?"，但绝不崩溃。
        if stream is None:
            for candidate in (sys.stdout, sys.stderr):
                try:
                    candidate.reconfigure(errors="replace")
                except (AttributeError, ValueError):
                    pass
        self._file: Optional[TextIO] = None
        self.path = Path(path) if path else None
        if self.path is not None:
            self.path.parent.mkdir(parents=True, exist_ok=True)
            # line-buffered：崩溃时也能留下最后一行上下文
            self._file = self.path.open("a", encoding="utf-8", buffering=1)
        auto = bool(getattr(self.stream, "isatty", lambda: False)()) and os.environ.get(
            "NO_COLOR"
        ) is None and os.environ.get("TERM") != "dumb"
        self.color = (_enable_windows_vt() and auto) if color is None else bool(color) and _enable_windows_vt()

    # ── 输出原语 ────────────────────────────────────────────────────────────
    def _emit(self, kind: str, message: str, *, file_only: bool = False) -> None:
        stamp = datetime.datetime.now().strftime("%Y-%m-%d %H:%M:%S")
        if self._file is not None:
            tag = kind.upper()
            for line in message.splitlines() or [""]:
                self._file.write(f"{stamp} [{tag}] {line}\n")
        if file_only or (self.quiet and kind not in ("warn", "err")):
            return
        body = message
        if self.color and kind in _STYLES:
            body = f"{_STYLES[kind]}{message}{_RESET}"
        head = f"{PREFIX} " if kind != "dim" else ""
        print(head + body, file=self.stream, flush=True)

    def step(self, message: str) -> None:
        self._emit("step", message)

    def info(self, message: str) -> None:
        self._emit("info", message)

    def ok(self, message: str) -> None:
        self._emit("ok", message)

    def warn(self, message: str) -> None:
        self._emit("warn", message)

    def err(self, message: str) -> None:
        self._emit("err", message)

    def dim(self, message: str) -> None:
        self._emit("dim", message)

    def verbose(self, message: str) -> None:
        if self.verbose_enabled:
            self._emit("dim", message)

    def record(self, message: str) -> None:
        """只落盘、不上屏：用于记录被 quiet 压掉的细节。"""
        self._emit("info", message, file_only=True)

    def close(self) -> None:
        if self._file is not None:
            self._file.close()
            self._file = None

    def __enter__(self) -> "Log":
        return self

    def __exit__(self, *exc: object) -> None:
        self.close()


def default_log_path(target: Optional[Path]) -> Path:
    """默认日志位置：项目内 .termchart/，无项目时落临时目录。"""
    if target is not None:
        return Path(target) / ".termchart" / "termchart_setup.log"
    return Path.cwd() / ".termchart" / "termchart_setup.log"


def confirm(question: str, *, default: bool = True, assume_yes: bool = False) -> bool:
    """交互确认；非 tty 或 --yes 时直接取默认值（脚本化不阻塞）。"""
    if assume_yes:
        return True
    if not sys.stdin.isatty():
        return default
    suffix = "[Y/n]" if default else "[y/N]"
    try:
        answer = input(f"{PREFIX} {question} {suffix} ").strip().lower()
    except (EOFError, KeyboardInterrupt):
        print("", file=sys.stderr)
        return False
    if not answer:
        return default
    return answer in ("y", "yes")
