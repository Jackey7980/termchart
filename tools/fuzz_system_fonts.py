#!/usr/bin/env python3
"""系统字体全量 fuzz 压测：把 Linux 系统字体目录的所有文件逐批喂给字体 fuzz 目标。

与 CI 的 --self-test / --iterations 合成语料不同，这里用的是**系统真实字体语料**
（Ubuntu runner 上 /usr/share/fonts 通常有 3000+ 个文件，含 0B 空文件、软链、
TTF/OTF/TTC/WOFF/WOFF2/BDF/PCF 等混合格式）。要点：
  * 全部文件都喂，不按后缀裁剪（嗅探入口本身就该吃任意字节）；
  * 0B 文件单独计数并同样喂入（fuzz_common::read_file 读到空串，target 按 size=0
    处理；symbolic link / 不可读文件安全跳过，不误判为崩溃）；
  * 分批传递以避免命令行参数过长；任一目标非零退出（崩溃/超时）立即失败。

用法：
  python tools/fuzz_system_fonts.py [--fuzz-dir build/ninja/fuzz] [--dirs DIR ...]
"""
import argparse
import os
import pathlib
import subprocess
import sys
import time

DEFAULT_DIRS = (
    "/usr/share/fonts",
    "/usr/local/share/fonts",
    os.path.expanduser("~/.fonts"),
    os.path.expanduser("~/.local/share/fonts"),
    "/Library/Fonts",
    "/System/Library/Fonts",
    "C:/Windows/Fonts",
)
TARGETS = ("fuzz_font_parse", "fuzz_font_write", "fuzz_font_ttx", "fuzz_font_ufo")
MAX_BATCH_ARGS = 128  # 每批文件数（控制 argv 长度与单批耗时）


def collect_fonts(dirs):
    files = []
    empty = 0
    skipped = 0
    seen = set()
    for root in dirs:
        base = pathlib.Path(root)
        if not base.is_dir():
            continue
        for dirpath, _, names in os.walk(base, followlinks=False):
            for name in names:
                p = pathlib.Path(dirpath) / name
                try:
                    st = p.stat()  # 跟随软链；断链由 OSError 跳过
                except OSError:
                    skipped += 1
                    continue
                if not os.path.isfile(p) or not os.access(p, os.R_OK):
                    skipped += 1
                    continue
                rp = str(p.resolve())
                if rp in seen:
                    continue
                seen.add(rp)
                files.append(rp)
                if st.st_size == 0:
                    empty += 1
    return sorted(files), empty, skipped


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--fuzz-dir", default="build/ninja/fuzz")
    ap.add_argument("--dirs", nargs="*", default=list(DEFAULT_DIRS))
    ap.add_argument("--targets", nargs="*", default=list(TARGETS))
    args = ap.parse_args()

    fuzz_dir = pathlib.Path(args.fuzz_dir)
    bins = []
    for name in args.targets:
        exe = fuzz_dir / (name + (".exe" if os.name == "nt" else ""))
        if not exe.is_file():
            print(f"MISSING fuzz target: {exe}", file=sys.stderr)
            return 2
        bins.append((name, str(exe)))

    files, empty, skipped = collect_fonts(args.dirs)
    print(f"SYSTEM_FONT_CORPUS files={len(files)} empty_0B={empty} skipped={skipped}")
    if not files:
        print("no readable system font files found", file=sys.stderr)
        return 2

    started = time.monotonic()
    for name, exe in bins:
        t0 = time.monotonic()
        for i in range(0, len(files), MAX_BATCH_ARGS):
            batch = files[i:i + MAX_BATCH_ARGS]
            r = subprocess.run([exe, *batch], capture_output=True, text=True,
                               errors="replace", timeout=1800)
            if r.returncode != 0:
                print(f"FAIL {name} batch {i // MAX_BATCH_ARGS}: rc={r.returncode}",
                      file=sys.stderr)
                print((r.stdout + r.stderr)[-2000:], file=sys.stderr)
                return 1
        print(f"PASS {name}: {len(files)} files in {time.monotonic() - t0:.1f}s")
    print(f"SYSTEM_FONT_FUZZ PASS total={len(files)} empty_0B={empty} "
          f"targets={len(bins)} elapsed={time.monotonic() - started:.1f}s")
    return 0


if __name__ == "__main__":
    sys.exit(main())
