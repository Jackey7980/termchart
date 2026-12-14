"""单头分发文件的获取：本地仓库优先，其次调用方指定路径，最后才联网。

优先级不是随便排的：`tools/` 通常就在仓库里，用户跑 CLI 时**永远**有
`single_include/termchart.hpp` 可用，联网只应该发生在"从别处拷来的脚本"场景。
这样离线机器、内网 CI、GitHub 限流都不会让工具变砖。

落盘后做一次内容校验（长度 + 关键符号），因为最常见的失败不是"下不到"，
而是"下到了 GitHub 的 404 HTML 页面"——直接写进去，用户要到编译期才发现。
"""

from __future__ import annotations

import hashlib
import shutil
import urllib.error
import urllib.request
from pathlib import Path
from typing import Optional

from ..log import Log
from ..project import backup_file

HEADER_NAME = "termchart.hpp"
REPO_WEB = "https://github.com/Jackey7980/termchart"
RAW_URL = "https://raw.githubusercontent.com/Jackey7980/termchart/{ref}/single_include/termchart.hpp"
MIN_BYTES = 4096


def repo_root() -> Optional[Path]:
    """当前脚本所在的仓库根（tools/../），不在仓库里则返回 None。

    刻意用 `absolute()` 而不是 `resolve()`：resolve 会解开 junction / 符号链接，
    在中文用户目录下会把 `C:/termchart` 变成 `C:/Users/琳琳/Desktop/...`，
    而这个路径随后会被写进生成的 CMakeLists —— Ninja 处理含中文的绝对源路径会
    在汇编阶段写不出 .obj（见 docs/development.md 坑 22）。
    """
    candidate = Path(__file__).absolute().parents[3]
    if (candidate / "single_include" / HEADER_NAME).is_file():
        return candidate
    return None


def local_single_header() -> Optional[Path]:
    root = repo_root()
    return (root / "single_include" / HEADER_NAME) if root else None


def _validate(path: Path) -> Optional[str]:
    """返回错误说明；None 表示通过。"""
    if not path.is_file():
        return "文件不存在"
    size = path.stat().st_size
    if size < MIN_BYTES:
        return f"体积异常（{size} 字节），大概率下到的是错误页而不是单头"
    head = path.read_bytes()[:8192].decode("utf-8", errors="ignore")
    if "termchart" not in head.lower():
        return "文件头里找不到 termchart 标识，内容可能不对"
    return None


def _download(url: str, log: Log, retries: int = 2) -> Optional[bytes]:
    request = urllib.request.Request(url, headers={"User-Agent": "termchart-cli/1.0"})
    last_error: Optional[str] = None
    for attempt in range(retries + 1):
        try:
            with urllib.request.urlopen(request, timeout=30) as response:  # noqa: S310 —— 固定域名
                return response.read()
        except urllib.error.HTTPError as exc:
            last_error = f"HTTP {exc.code}"
            if exc.code in (403, 404, 429):
                break  # 重试无意义
        except (urllib.error.URLError, OSError) as exc:
            last_error = str(exc)
        log.verbose(f"下载失败（第 {attempt + 1} 次）：{last_error}")
    log.warn(f"下载 {url} 失败：{last_error}")
    return None


def ensure_single_header(
    dest_dir: Path,
    *,
    log: Log,
    from_path: Optional[Path] = None,
    ref: str = "master",
    dry_run: bool = False,
) -> Optional[Path]:
    """确保 `dest_dir/termchart.hpp` 存在且可用；失败返回 None（不抛异常）。"""
    dest_dir = Path(dest_dir)
    dest = dest_dir / HEADER_NAME

    if from_path is not None:
        source = Path(from_path)
        if source.is_dir():
            source = source / HEADER_NAME
        if not source.is_file():
            log.err(f"--from 指向的路径里没有 {HEADER_NAME}：{from_path}")
            return None
        error = _validate(source)
        if error:
            log.err(f"{source} 校验失败：{error}")
            return None
        if dry_run:
            log.step(f"[dry-run] 将把 {source} 复制到 {dest}")
            return dest
        dest_dir.mkdir(parents=True, exist_ok=True)
        if dest.is_file() and dest.read_bytes() != source.read_bytes():
            saved = backup_file(dest, log)
            log.warn(f"覆盖已有单头，原文件备份为 {saved.name if saved else '(未备份)'}")
        shutil.copy2(source, dest)
        log.ok(f"单头就位（本地复制）：{dest}（{dest.stat().st_size} 字节）")
        return dest

    local = local_single_header()
    if local is not None:
        if dry_run:
            log.step(f"[dry-run] 将把仓库内单头 {local} 复制到 {dest}")
            return dest
        dest_dir.mkdir(parents=True, exist_ok=True)
        if dest.exists() and dest.read_bytes() == local.read_bytes():
            log.info(f"单头已是最新：{dest}")
            return dest
        if dest.is_file():
            saved = backup_file(dest, log)
            log.warn(f"覆盖已有单头，原文件备份为 {saved.name if saved else '(未备份)'}")
        shutil.copy2(local, dest)
        log.ok(f"单头就位（仓库内）：{dest}（{dest.stat().st_size} 字节）")
        return dest

    if dest.is_file() and _validate(dest) is None:
        log.info(f"目标已存在可用的单头：{dest}")
        return dest

    if dry_run:
        log.step(f"[dry-run] 将从 GitHub 下载 {RAW_URL.format(ref=ref)} 到 {dest}")
        return dest

    log.step(f"本地没有单头产物，从 GitHub 拉取（ref={ref}）…")
    payload = _download(RAW_URL.format(ref=ref), log)
    if payload is None:
        log.err("拿不到 termchart.hpp。离线环境请改用 `--from <仓库>/single_include/termchart.hpp`")
        return None
    dest_dir.mkdir(parents=True, exist_ok=True)
    dest.write_bytes(payload)
    error = _validate(dest)
    if error:
        dest.unlink(missing_ok=True)
        log.err(f"下载内容校验失败：{error}")
        return None
    digest = hashlib.sha256(payload).hexdigest()[:16]
    log.ok(f"单头就位（GitHub）：{dest}（{len(payload)} 字节，sha256:{digest}…）")
    return dest


def describe_source() -> str:
    local = local_single_header()
    return str(local) if local else f"GitHub: {REPO_WEB}"
