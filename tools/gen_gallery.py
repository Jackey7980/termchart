#!/usr/bin/env python3
"""gen_gallery.py —— 生成 docs/gallery/ 的示例输出快照、docs/gallery.md 索引，
以及 docs/images/ 的 PNG 配图（把终端字符画面交给库转成位图）。

快照产物是生成物：扫描 examples/CMakeLists.txt 的示例清单，对每个示例在
--build-dir（默认 build/debug-windows）里运行，捕获 stdout、剥掉 ANSI 后
写入 docs/gallery/<示例名>.txt，并汇总成 docs/gallery.md 索引
（示例名 → 一句话职责 ← 取自示例源文件首行 `// <名>.cpp —— 职责`）。

PNG 产物（--png 模式）走**库代码**：先运行示例拿到带 ANSI 颜色的字符画面，
解析 SGR 得到样式，再经 ctypes 调 termchart_capi 的 `tc_canvas_*` 把字符逐格
放进库的 Canvas，最后 `tc_canvas_render(TC_OUT_PNG)` → 库内
`gui::render_cells_to_bitmap` + `media::image::encode(Png)` 写出位图。
工具自身不画一个像素、不写 PNG 字节。README 上的全部配图都由这里生成：
终端画面是字符栅格化，分层图走示例自带的 `--png`（SceneRenderer → encode_png）。

示例输出依赖终端尺寸的（如 03_function_plot）在此拿到的是非 tty 下的默认
画布输出，作为"外观指纹"仍然稳定：示例本体不按 tty 探测改变构图，只按
stdout 是否为 tty 调整颜色降级，剥 ANSI 后不影响文本内容。

--check 模式不写文件，只比对现有产物与重新生成的结果，不一致即非零退出
（与 tools/_genutil.py 的仓库夹具约定一致）。
"""
from __future__ import annotations

import os
import re
import subprocess
import sys
import tempfile
import unicodedata
from pathlib import Path

from _genutil import ROOT, emit, wants_check

EXAMPLES_CMAKE = ROOT / "examples" / "CMakeLists.txt"
GALLERY_DIR = ROOT / "docs" / "gallery"
IMAGES_DIR = ROOT / "docs" / "images"

# CSI 序列 + OSC 序列 + 其余单字符转义（含 \x1b(B 等字符集切换）。
ANSI_RE = re.compile(
    r"\x1b\[[0-9;:?]*[ -/]*[@-~]"          # CSI
    r"|\x1b\][^\x07\x1b]*(?:\x07|\x1b\\)?"  # OSC（BEL 或 ST 结束）
    r"|\x1b[@-Z\\-_]"                        # 其余转义（含字符集切换）
)
CSI_RE = re.compile(r"\x1b\[([0-9;:?]*)[ -/]*[@-~]")

# README 配图：(示例名, 输出文件名, 取前 N 行；None = 全部)
PNG_SPECS: list[tuple[str, str, int | None]] = [
    ("06_dashboard", "term_dashboard.png", None),
    ("43_contour", "term_contour.png", None),
    ("05_showcase", "term_showcase.png", None),
    ("19_metro_map", "term_metro_map.png", None),
    ("60_dense_sugiyama", "sugiyama_dense.png", None),  # Scene → SceneRenderer → PNG
    ("59_quick_plot", "term_quick_plot.png", 16),  # 只取第一张图
]

# 这些示例自带库内位图出口（TERMCHART_PNG 环境变量 → gui::render_cells_to_bitmap
# → encode_png）。走它们才能保留示例构造时的完整样式（非 tty 下终端 ANSI 会降级）。
NATIVE_PNG = {"06_dashboard", "43_contour", "05_showcase", "19_metro_map"}


def strip_ansi(text: str) -> str:
    # \r 要归一化：渲染器用 \r 做"行内覆盖"（diff 帧重绘状态行），
    # 且行尾常出现 \r\r\n。剥掉 ANSI 后若保留 \r，emit 的 read_text/write_text
    # 会做换行翻译（\r 也算行结束符），导致写入与回读不一致、--check 永远红。
    text = ANSI_RE.sub("", text)
    return text.replace("\r\n", "\n").replace("\r", "")


def example_list() -> list[str]:
    """从 examples/CMakeLists.txt 的第一个 foreach(example ...) 提取清单。"""
    text = EXAMPLES_CMAKE.read_text(encoding="utf-8")
    m = re.search(r"foreach\(example((?:\s+\w+)+)\)", text)
    if not m:
        raise SystemExit(f"无法从 {EXAMPLES_CMAKE.relative_to(ROOT)} 解析示例清单")
    return m.group(1).split()


def description_of(name: str) -> str:
    """职责一句话：源文件首行 `// <名>.cpp —— 职责`，找不到则明确标注。"""
    src = ROOT / "examples" / f"{name}.cpp"
    if src.exists():
        head = src.read_text(encoding="utf-8", errors="replace").splitlines()[:5]
        for line in head:
            m = re.match(r"^//\s*" + re.escape(name) + r"\.cpp\s*——\s*(.+?)\s*$", line)
            if m:
                return m.group(1)
    return "（源文件首行注释未写职责，待补）"


def find_binary(build_dir: Path, name: str) -> Path:
    base = build_dir / "examples" / name
    for cand in (base, base.with_suffix(".exe")):
        if cand.is_file():
            return cand
    raise SystemExit(
        f"[缺少二进制] {base.with_suffix('.exe').relative_to(ROOT)} —— "
        f"请先构建（cmake --build --preset <预设>），或用 --build-dir 指定别的构建目录"
    )


def run_example(binary: Path, args: list[str] | None = None,
                env_extra: dict[str, str] | None = None) -> bytes:
    env = os.environ.copy()
    if env_extra:
        env.update(env_extra)
    proc = subprocess.run(
        [str(binary), *(args or [])],
        capture_output=True,
        timeout=120,
        cwd=str(ROOT),
        env=env,
    )
    if proc.returncode != 0:
        raise SystemExit(
            f"[运行失败] {binary.name} 退出码 {proc.returncode}\n"
            + proc.stderr.decode("utf-8", errors="replace")[:2000]
        )
    return proc.stdout


def run_example_text(binary: Path) -> str:
    return strip_ansi(run_example(binary).decode("utf-8", errors="replace"))


def gallery_index(entries: list[tuple[str, str]]) -> str:
    lines = [
        "<!-- 由 tools/gen_gallery.py 生成，禁手改。更新方式：重跑该脚本。 -->",
        "# 示例画廊",
        "",
        "表里每个示例都对应一个可以直接跑的源码：点『在浏览器里运行』会打开 `editor.html`，",
        "页面用 Emception（Emscripten 的纯 WASM 移植）把示例源码现场编译成 wasm 再执行，",
        "右侧就是它在终端里本该输出的字符画面（带颜色）。首次打开需下载工具链，约 20–40 秒。",
        "",
        "依赖桌面后端（Qt / Tk / X11 / Win32 / Cocoa / JNI）或原生线程的示例，浏览器内的工具链",
        "编不出来，编辑器里只展示源码并说明原因；它们的终端输出仍以文本快照形式保留。",
        "",
        "| 示例 | 职责 | 运行 | 快照 |",
        "| --- | --- | --- | --- |",
    ]
    for name, desc in entries:
        # 职责注释里可能出现 "|"（如"line | bar | heatmap"），不转义会拆坏表格单元格。
        safe_desc = desc.replace("|", "·")
        lines.append(
            f"| `{name}` | {safe_desc} | [在浏览器里运行](editor.html?example={name}) "
            f"| [文本快照](gallery/{name}.txt) |"
        )
    lines.append("")
    return "\n".join(lines) + "\n"


# ── 字符 → PNG：样式解析 + 库 Canvas 落格 ────────────────────────────────

def display_width(text: str) -> int:
    """终端显示宽度：组合记号 0、东亚宽/全角 2、其余 1。"""
    width = 0
    for ch in text:
        if unicodedata.combining(ch) or unicodedata.category(ch) == "Mn":
            continue
        width += 2 if unicodedata.east_asian_width(ch) in ("W", "F") else 1
    return width


def apply_sgr(params: list[int], state: tuple[object, object, int]) -> tuple[object, object, int]:
    """把 SGR 参数并入当前样式。库 Style 只认 fg/bg/attrs 三件事。"""
    fg, bg, attrs = state
    i = 0
    while i < len(params):
        p = params[i]
        if p == 0:
            fg = bg = None
            attrs = 0
        elif p == 1:
            attrs |= 1
        elif p == 2:
            attrs |= 2
        elif p == 3:
            attrs |= 4
        elif p == 4:
            attrs |= 8
        elif p == 7:
            attrs |= 16
        elif p in (22,):
            attrs &= ~(1 | 2)
        elif p == 23:
            attrs &= ~4
        elif p == 24:
            attrs &= ~8
        elif p == 27:
            attrs &= ~16
        elif 30 <= p <= 37:
            fg = ("ansi16", p - 30)
        elif 90 <= p <= 97:
            fg = ("ansi16", p - 90 + 8)
        elif 40 <= p <= 47:
            bg = ("ansi16", p - 40)
        elif 100 <= p <= 107:
            bg = ("ansi16", p - 100 + 8)
        elif p in (38, 48) and i + 1 < len(params):
            mode = params[i + 1]
            color: object
            if mode == 5 and i + 2 < len(params):
                color = ("indexed", params[i + 2])
                i += 2
            elif mode == 2 and i + 4 < len(params):
                color = ("rgb", params[i + 2], params[i + 3], params[i + 4])
                i += 4
            else:
                i += 1
                continue
            if p == 38:
                fg = color
            else:
                bg = color
        elif p == 39:
            fg = None
        elif p == 49:
            bg = None
        i += 1
    return fg, bg, attrs


def make_style(raw: object, fg: object, bg: object, attrs: int) -> object:
    """用库 CAPI 的 tc_style 结构描述当前 SGR 状态。"""
    st = raw.tc_style_default()
    for slot, color in ((st.fg, fg), (st.bg, bg)):
        if not color:
            continue
        kind = color[0]
        if kind == "rgb":
            slot.kind = raw.TC_COLOR_RGB
            slot.r, slot.g, slot.b = color[1], color[2], color[3]
        elif kind == "indexed":
            slot.kind = raw.TC_COLOR_INDEXED
            slot.index = color[1]
        else:
            slot.kind = raw.TC_COLOR_ANSI16
            slot.index = color[1]
    st.attrs = attrs
    return st


def chars_to_png(raw: object, canvas_cls: object, text: str, rows: int | None) -> bytes:
    """字符画面 → PNG 字节：SGR 解析后逐段交给库 Canvas 落格，库渲染导出。"""
    lines = text.replace("\r\n", "\n").replace("\r", "").split("\n")
    if rows is not None:
        lines = lines[:rows]
    while lines and not lines[-1].strip():
        lines.pop()
    if not lines:
        raise SystemExit("[空画面] 示例没有输出任何字符")

    cols = max(display_width(strip_ansi(line)) for line in lines)
    canvas = canvas_cls(cols, len(lines))
    state: tuple[object, object, int] = (None, None, 0)

    for y, line in enumerate(lines):
        x = 0
        pos = 0
        for match in CSI_RE.finditer(line):
            segment = line[pos:match.start()]
            if segment:
                canvas.text(x, y, segment, make_style(raw, *state))
                x += display_width(segment)
            if match.group(0).endswith("m"):
                params = [int(p) if p.isdigit() else 0
                          for p in match.group(1).split(";") if p != ""]
                state = apply_sgr(params, state)
            pos = match.end()
        segment = line[pos:]
        if segment:
            canvas.text(x, y, segment, make_style(raw, *state))
    return canvas.render("png")


def emit_bytes(path: Path, content: bytes, check: bool) -> bool:
    """PNG 是二进制，不能走 _genutil.emit 的文本比较。"""
    rel = path.relative_to(ROOT).as_posix()
    if check:
        if not path.exists():
            print(f"[缺少生成物] {rel}", file=sys.stderr)
            return True
        if path.read_bytes() != content:
            print(f"[生成物过期] {rel}", file=sys.stderr)
            return True
        print(f"一致：{rel}")
        return False
    if path.exists() and path.read_bytes() == content:
        print(f"无变化：{rel}")
        return False
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(content)
    print(f"已生成：{rel}")
    return True


def generate_pngs(build_dir: Path, check: bool) -> int:
    sys.path.insert(0, str(ROOT / "bindings" / "python"))
    try:
        import termchart_capi as tc
        from termchart_capi import _capi as raw
    except ImportError as exc:
        raise SystemExit(
            f"[缺少库绑定] {exc} —— 字符转图片全程走库代码，需要 Python ctypes 绑定与共享库"
        ) from exc

    changed = False
    for name, out_name, rows in PNG_SPECS:
        binary = find_binary(build_dir, name)
        if name in NATIVE_PNG:
            # 示例自带库内出口：样式不降级，与原 README 配图逐字节同构。
            with tempfile.TemporaryDirectory() as tmp:
                path = Path(tmp) / out_name
                run_example(binary, env_extra={"TERMCHART_PNG": str(path)})
                png = path.read_bytes() if path.exists() else b""
        elif name == "60_dense_sugiyama":
            # 分层图走 Scene → gui::SceneRenderer → encode_png（同一条库内管线）。
            with tempfile.TemporaryDirectory() as tmp:
                path = Path(tmp) / out_name
                run_example(binary, args=["--png", str(path)])
                png = path.read_bytes() if path.exists() else b""
        else:
            # 没有内置出口的示例：把 ANSI 字符画面经库 Canvas 转成位图，
            # 再用库自身位图缩放把 9×16 格收敛到 README 惯用的 6×10 格。
            text = run_example(binary).decode("utf-8", errors="replace")
            png = chars_to_png(raw, tc.Canvas, text, rows)
            bitmap = tc.decode_image(png)
            width = bitmap.width * 6 // 9
            height = bitmap.height * 10 // 16
            png = bitmap.scaled_to(width, height).encode("png")
        if not png:
            raise SystemExit(f"[PNG 为空] {name} 没有产出任何位图字节")
        changed |= emit_bytes(IMAGES_DIR / out_name, png, check)

    return 1 if changed and check else 0


def main(argv: list[str]) -> int:
    check = wants_check(argv)
    png_mode = "--png" in argv
    build_dir = ROOT / "build" / "debug-windows"
    if "--build-dir" in argv:
        i = argv.index("--build-dir")
        build_dir = Path(argv[i + 1])
        if not build_dir.is_absolute():
            build_dir = ROOT / build_dir

    if png_mode:
        return generate_pngs(build_dir, check)

    changed = False
    entries: list[tuple[str, str]] = []
    for name in example_list():
        out = run_example_text(find_binary(build_dir, name))
        changed |= emit(GALLERY_DIR / f"{name}.txt", out, check)
        entries.append((name, description_of(name)))

    changed |= emit(ROOT / "docs" / "gallery.md", gallery_index(entries), check)
    return 1 if changed and check else 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
