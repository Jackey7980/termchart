"""项目文件操作的安全原语：备份、原子写、标记块、CMake 注入点定位。

这个模块存在的唯一理由是"改别人代码不能翻车"：
  * 任何写入前必须有 `.bak`（`--no-backup` 之外不允许关）；
  * 写入用 tmp + os.replace，中途 Ctrl+C 不会留下半截文件；
  * 原文件的换行风格（CRLF/LF）与 BOM 原样保留，否则一次注入会把整个
    CMakeLists.txt 变成全文件 diff；
  * 注入用成对标记块，重复运行是**替换**而不是追加（幂等）。
"""

from __future__ import annotations

import difflib
import os
import re
import shutil
from dataclasses import dataclass, field
from pathlib import Path
from typing import Iterable, List, Optional, Tuple

from .log import Log

BOM = "\ufeff"


# ─────────────────────────────────────────────────────────────────────────────
# 文本读写（保留 BOM / 换行风格）
# ─────────────────────────────────────────────────────────────────────────────

@dataclass
class TextFile:
    path: Path
    text: str          # 已剥离 BOM 的正文
    newline: str       # "\r\n" 或 "\n"
    bom: bool

    @classmethod
    def read(cls, path: Path) -> "TextFile":
        raw = path.read_bytes()
        bom = raw.startswith(b"\xef\xbb\xbf")
        body = raw.decode("utf-8-sig")
        newline = "\r\n" if "\r\n" in body else "\n"
        # 统一成 LF 在内存里编辑，写回时再还原，避免混合换行被"洗"成单一风格
        return cls(path=path, text=body.replace("\r\n", "\n"), newline=newline, bom=bom)

    def render(self, text: str) -> bytes:
        if self.newline != "\n":
            text = text.replace("\n", self.newline)
        data = text.encode("utf-8")
        return (b"\xef\xbb\xbf" + data) if self.bom else data

    def write(self, text: str) -> None:
        write_atomic(self.path, self.render(text))


def write_atomic(path: Path, data: bytes) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    tmp = path.with_name(path.name + ".termchart-tmp")
    tmp.write_bytes(data)
    os.replace(tmp, path)


# ─────────────────────────────────────────────────────────────────────────────
# 备份
# ─────────────────────────────────────────────────────────────────────────────

def backup_file(path: Path, log: Log, *, enabled: bool = True) -> Optional[Path]:
    """生成不覆盖历史备份的 `<name>.bak`（冲突时 .bak.1/.bak.2…）。"""
    if not enabled or not path.exists():
        return None
    candidate = path.with_name(path.name + ".bak")
    index = 0
    while candidate.exists():
        index += 1
        candidate = path.with_name(f"{path.name}.bak.{index}")
    shutil.copy2(path, candidate)
    log.record(f"备份 {path} -> {candidate}")
    return candidate


# ─────────────────────────────────────────────────────────────────────────────
# 标记块（幂等注入的核心）
# ─────────────────────────────────────────────────────────────────────────────

def marker_block(name: str, body: str, comment: str = "#") -> str:
    """生成成对标记块；body 不含首尾空行。"""
    return (
        f"{comment} >>> {name} >>>\n"
        f"{body.rstrip()}\n"
        f"{comment} <<< {name} <<<\n"
    )


def replace_marker_block(text: str, name: str, body: str, comment: str = "#") -> Tuple[str, str]:
    """把已有标记块替换成新内容；没有则返回 ("", needs_insert)。

    返回 (新文本, 动作)，动作 ∈ {"replaced", "unchanged", "absent"}。
    """
    block = marker_block(name, body, comment)
    pattern = re.compile(
        rf"^{re.escape(comment)} >>> {re.escape(name)} >>>\n.*?^{re.escape(comment)} <<< {re.escape(name)} <<<\n?",
        re.MULTILINE | re.DOTALL,
    )
    match = pattern.search(text)
    if match is None:
        return text, "absent"
    if match.group(0) == block:
        return text, "unchanged"
    return text[: match.start()] + block + text[match.end():], "replaced"


# ─────────────────────────────────────────────────────────────────────────────
# CMake：找到 project(...) 调用的右括号
# ─────────────────────────────────────────────────────────────────────────────

def find_cmake_insert_offset(text: str) -> Optional[int]:
    """返回 `project(...)` 之后第一个安全插入位置的偏移。

    为什么不是"文件末尾"：FetchContent 的 target 必须先声明再被
    target_link_libraries 引用，而用户的 target 通常写在 project() 之后——
    插在末尾会让 `add_executable(app)` 之前没有 termchart 目标。插在
    project() 之后是两边都成立的唯一位置。

    括号配平会跳过 `#` 注释（CMake 注释里出现 `(` 很常见）。
    """
    for match in re.finditer(r"(?m)^\s*project\s*\(", text):
        depth = 0
        in_comment = False
        for offset in range(match.end() - 1, len(text)):
            char = text[offset]
            if in_comment:
                if char == "\n":
                    in_comment = False
                continue
            if char == "#":
                in_comment = True
            elif char == "(":
                depth += 1
            elif char == ")":
                depth -= 1
                if depth == 0:
                    end = offset + 1
                    # 吃掉行尾换行，插入内容自带首尾换行
                    while end < len(text) and text[end] in " \t":
                        end += 1
                    if end < len(text) and text[end] == "\n":
                        end += 1
                    return end
        return None
    return None


def insert_after_project(text: str, block: str) -> Optional[str]:
    offset = find_cmake_insert_offset(text)
    if offset is None:
        return None
    head, tail = text[:offset], text[offset:]
    if head and not head.endswith("\n\n"):
        head = head.rstrip("\n") + "\n\n"
    if tail and not tail.startswith("\n"):
        tail = "\n" + tail
    return head + block + tail


# ─────────────────────────────────────────────────────────────────────────────
# 变更计划与执行
# ─────────────────────────────────────────────────────────────────────────────

@dataclass
class Change:
    """一次待落地的文件变更（dry-run 下只打印）。"""

    path: Path
    reason: str
    text: TextFile              # 原始快照（含换行/BOM）
    new_text: str
    create: bool = False
    backups: List[Path] = field(default_factory=list)

    def diff(self) -> str:
        before = "" if self.create else self.text.text
        diff = difflib.unified_diff(
            before.splitlines(keepends=True),
            self.new_text.splitlines(keepends=True),
            fromfile=str(self.path) + (" (new)" if self.create else ""),
            tofile=str(self.path),
            n=3,
        )
        return "".join(diff)


def apply_changes(
    changes: Iterable[Change],
    log: Log,
    *,
    dry_run: bool = False,
    backup: bool = True,
) -> int:
    """落地变更；返回实际写盘的文件数。dry-run 只打印 diff。"""
    written = 0
    for change in changes:
        if dry_run:
            log.step(f"[dry-run] {change.reason}: {change.path}")
            diff = change.diff()
            if diff:
                for line in diff.splitlines():
                    log.dim("    " + line)
            continue
        if not change.create:
            saved = backup_file(change.path, log, enabled=backup)
            if saved is not None:
                change.backups.append(saved)
        if change.create:
            write_atomic(change.path, change.new_text.encode("utf-8"))
        else:
            change.text.write(change.new_text)
        log.ok(f"{change.reason}: {change.path}")
        written += 1
    return written


def git_dirty(root: Path) -> Optional[List[str]]:
    """返回工作区未提交/未跟踪文件；不是 git 仓库返回 None。"""
    import subprocess

    if not (root / ".git").exists():
        return None
    try:
        proc = subprocess.run(
            ["git", "-C", str(root), "status", "--porcelain"],
            capture_output=True, text=True, timeout=10,
        )
    except (OSError, subprocess.SubprocessError):
        return None
    if proc.returncode != 0:
        return None
    return [line for line in proc.stdout.splitlines() if line.strip()]
