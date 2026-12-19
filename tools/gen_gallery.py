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

两种校验语义严格分开：
  * --check：纯静态、只依赖源码与 Python 标准库（不跑示例、不加载共享库）。
    校验 docs/gallery.md 索引与示例清单/职责注释一致、每个示例都有非空文本快照、
    以及 docs/images/*.png 的稳定元数据（位深/含 alpha/宽高比/文件大小区间，
    字符栅格图还要求宽高是 GALLERY_CELL_W_PX×GALLERY_CELL_H_PX 的整数倍）。
    刻意不比对像素 hash：FreeType 版本/抗锯齿/hinting 跨平台会漂移；
    视觉回归由人在 PR 里看图。
  * --verify-build：构建后校验，需要示例二进制与 termchart_capi 共享库。
    重新生成图/快照并与仓库内产物比对稳定元数据/文本（不比对像素字节）。
    单独放在 CI 的构建后 job（gallery-verify）里，显式列出 cmake --build 目标。
"""
from __future__ import annotations

import os
import re
import struct
import subprocess
import sys
import tempfile
import unicodedata
from dataclasses import dataclass
from pathlib import Path

from _genutil import ROOT, emit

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

# 画廊配图统一的终端格像素尺寸：四个示例的 TERMCHART_PNG 出口都固定传
# CellBitmapOptions{cell_w=24.0, cell_h=40.0}（高分辨率配图，README 里放大也清晰），
# 其余字符栅格化配图也换算到这一格度量，保证六张图风格一致。
GALLERY_CELL_W_PX = 24
GALLERY_CELL_H_PX = 40

# 库内 gui::CellBitmapOptions 的默认格是 9×16；CAPI Canvas.render("png") 目前
# 不暴露格尺寸，59 这类字符栅格化的图先按默认 9×16 渲染，再保持列数/行数不变
# 换算到 GALLERY_CELL_*。若库默认格改变，下面的整除断言会先报错而不是悄悄错图。
CANVAS_DEFAULT_CELL_W_PX = 9
CANVAS_DEFAULT_CELL_H_PX = 16

# 自动化只断言跨平台稳定的元数据，不比对像素 hash（FreeType 版本/抗锯齿/hinting
# 都会让 hash 漂移）；视觉回归由人在 PR 里查看图片 diff。
GALLERY_ASPECT_RATIO_RANGE = (1.8, 2.4)
GALLERY_FILE_BYTES_RANGE = (150_000, 12_000_000)

PNG_SIGNATURE = b"\x89PNG\r\n\x1a\n"
PNG_COLOR_TYPE_RGBA = 6


@dataclass(frozen=True)
class PngMeta:
    width: int
    height: int
    bit_depth: int
    color_type: int
    interlace: int
    byte_size: int

    @property
    def aspect_ratio(self) -> float:
        return self.width / self.height

    @property
    def has_alpha(self) -> bool:
        return self.color_type in (4, PNG_COLOR_TYPE_RGBA)


def parse_png_meta(data: bytes, label: str) -> PngMeta:
    if len(data) < 33 or data[:8] != PNG_SIGNATURE:
        raise SystemExit(f"[PNG 非法] {label}：签名缺失或文件过短")
    if data[8:12] != b"\x00\x00\x00\x0d" or data[12:16] != b"IHDR":
        raise SystemExit(f"[PNG 非法] {label}：首个 chunk 不是标准 IHDR")
    width, height, bit_depth, color_type, _comp, _filt, interlace = struct.unpack(
        ">IIBBBBB", data[16:29]
    )
    return PngMeta(width, height, bit_depth, color_type, interlace, len(data))


# 除 60_dense_sugiyama（Scene → SceneRenderer 直出）外，五张图都是终端格栅格化。
CELL_GRID_PNGS = {out for name, out, _ in PNG_SPECS if name != "60_dense_sugiyama"}


def check_png_metadata(meta: PngMeta, label: str, *, cell_grid: bool) -> list[str]:
    errors: list[str] = []
    if meta.width <= 0 or meta.height <= 0:
        errors.append(f"{label}: 宽高非法 {meta.width}×{meta.height}")
    if meta.bit_depth != 8:
        errors.append(f"{label}: 位深 {meta.bit_depth} != 8")
    if not meta.has_alpha:
        errors.append(f"{label}: 色彩类型 {meta.color_type} 不含 alpha")
    lo, hi = GALLERY_ASPECT_RATIO_RANGE
    if not (lo <= meta.aspect_ratio <= hi):
        errors.append(f"{label}: 宽高比 {meta.aspect_ratio:.3f} 超出区间 [{lo}, {hi}]")
    lo, hi = GALLERY_FILE_BYTES_RANGE
    if not (lo <= meta.byte_size <= hi):
        errors.append(f"{label}: 文件大小 {meta.byte_size}B 超出区间 [{lo}, {hi}]")
    if cell_grid and (meta.width % GALLERY_CELL_W_PX or meta.height % GALLERY_CELL_H_PX):
        errors.append(
            f"{label}: {meta.width}×{meta.height} 不是画廊格 "
            f"{GALLERY_CELL_W_PX}×{GALLERY_CELL_H_PX} 的整数倍"
        )
    return errors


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


# 快照跨平台一致性：示例会打印运行时绝对路径、系统字体探测结果、像素/字节计数等
# 平台相关值，CI 在 Linux 跑 --verify-build，与本地 Windows 生成的快照比对前必须
# 先归一化。只抹平台差异，不改语义、不改行数。
def normalize_platform_text(text: str, binary: Path) -> str:
    # argv[0]（71）：把可执行文件完整路径（含 Windows 乱码路径与 .exe）换成二进制名。
    token_re = re.compile(r"\S*" + re.escape(binary.stem) + r"(?:\.exe)?", re.IGNORECASE)
    text = token_re.sub(binary.stem, text)
    # 系统字体探测（73/75）：各平台命中不同字体或回退占位框，标题带墨迹像素数跟着变。
    text = re.sub(r"^system CJK font: .*$", "system CJK font: <platform-dependent>",
                  text, flags=re.MULTILINE)
    text = re.sub(r"^(title band ink: )\d+( px)", r"\1<N>\2", text, flags=re.MULTILINE)
    # 临时文件路径（78/82）：临时目录随平台变化，只保留文件名。
    text = re.sub(r"(SVG 已写入 )(.+?)(（终帧）)",
                  lambda m: f"{m.group(1)}<tmp>/{Path(m.group(2)).name}{m.group(3)}", text)
    text = re.sub(r"(\(临时文件: )(.+?)(\))",
                  lambda m: f"{m.group(1)}<tmp>/{Path(m.group(2)).name}{m.group(3)}", text)
    # JPEG 字节数（83）：场景文本栅格化随平台/工具链字体抗锯齿与浮点运算漂移。
    text = re.sub(r"^(encoded JPEG: )\d+( bytes)", r"\1<N>\2", text, flags=re.MULTILINE)
    # 32_quick_text 用 ApiOptions.width(40) 打印短文本，某些平台会在行尾补空格
    # 到 40 列；快照以"去掉行尾空白"为准（终端语义里行尾空白不可见）。
    if binary.stem == "32_quick_text":
        text = "\n".join(line.rstrip() for line in text.splitlines()) + "\n"
    return text


def run_example_text(binary: Path) -> str:
    raw = strip_ansi(run_example(binary).decode("utf-8", errors="replace"))
    return normalize_platform_text(raw, binary)


def emit_snapshot(path: Path, content: str, verify: bool) -> bool:
    """快照写入/校验：统一 CRLF/LF，避免 Windows 与 CI 的行尾误判。

    .gitattributes 规定 eol=lf，git blob 与 CI 检出都是 LF；Windows 工作树
    却是 CRLF。直接用 _genutil.emit 按原始字符串比较会把同一份文本判成过期
    （32_quick_text 在 CI 曾因此红）。生成时按 LF 落盘，校验时两端归一。
    """
    import difflib
    canonical = content.replace("\r\n", "\n")
    rel = path.relative_to(ROOT).as_posix()
    if not verify:
        path.parent.mkdir(parents=True, exist_ok=True)
        if path.is_file() and path.read_text(encoding="utf-8").replace("\r\n", "\n") == canonical:
            print(f"无变化：{rel}")
            return False
        path.write_text(canonical, encoding="utf-8", newline="")
        print(f"已生成：{rel}")
        return True
    if not path.is_file():
        print(f"[缺少生成物] {rel}", file=sys.stderr)
        return True
    existing = path.read_text(encoding="utf-8").replace("\r\n", "\n")
    if existing == canonical:
        print(f"一致：{rel}")
        return False
    diff = difflib.unified_diff(existing.splitlines(keepends=True),
                                canonical.splitlines(keepends=True),
                                fromfile=f"{rel} (仓库内)", tofile=f"{rel} (重新生成)", n=2)
    print(f"[生成物过期] {rel}\n" + "".join(list(diff)[:80]), file=sys.stderr)
    return True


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


def emit_png(path: Path, content: bytes) -> None:
    rel = path.relative_to(ROOT).as_posix()
    if path.exists() and path.read_bytes() == content:
        print(f"无变化：{rel}")
        return
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(content)
    print(f"已生成：{rel}")


def load_capi() -> tuple[object, object]:
    sys.path.insert(0, str(ROOT / "bindings" / "python"))
    try:
        import termchart_capi as tc
        from termchart_capi import _capi as raw
    except ImportError as exc:
        raise SystemExit(
            f"[缺少库绑定] {exc} —— 字符转图片全程走库代码，需要 Python ctypes 绑定与共享库"
            "（--verify-build 需先构建示例与 termchart_capi；--check 是纯静态模式）"
        ) from exc
    return tc, raw


def render_gallery_png(binary: Path, name: str, out_name: str, rows: int | None,
                       tc_mod: object, raw: object) -> bytes:
    if name in NATIVE_PNG:
        # 示例自带库内出口：样式不降级。
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / out_name
            run_example(binary, env_extra={"TERMCHART_PNG": str(path)})
            return path.read_bytes() if path.exists() else b""
    if name == "60_dense_sugiyama":
        # 分层图走 Scene → gui::SceneRenderer → encode_png（同一条库内管线）。
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / out_name
            run_example(binary, args=["--png", str(path)])
            return path.read_bytes() if path.exists() else b""
    # 没有内置出口的示例：ANSI 字符画面经库 Canvas 按默认格 9×16 栅格化，
    # 再保持列数/行数不变换算到画廊格 24×40。
    text = run_example(binary).decode("utf-8", errors="replace")
    png = chars_to_png(raw, tc_mod.Canvas, text, rows)
    bitmap = tc_mod.decode_image(png)
    if (bitmap.width % CANVAS_DEFAULT_CELL_W_PX
            or bitmap.height % CANVAS_DEFAULT_CELL_H_PX):
        raise SystemExit(
            f"[格度量失配] {name}: Canvas 默认位图 {bitmap.width}×{bitmap.height} "
            f"不是 {CANVAS_DEFAULT_CELL_W_PX}×{CANVAS_DEFAULT_CELL_H_PX} 的整数倍，"
            "库默认格尺寸已变，请同步 CANVAS_DEFAULT_CELL_* 常量"
        )
    width = bitmap.width // CANVAS_DEFAULT_CELL_W_PX * GALLERY_CELL_W_PX
    height = bitmap.height // CANVAS_DEFAULT_CELL_H_PX * GALLERY_CELL_H_PX
    return bitmap.scaled_to(width, height).encode("png")


def generate_pngs(build_dir: Path, verify_build: bool) -> int:
    tc_mod, raw = load_capi()
    errors: list[str] = []
    for name, out_name, rows in PNG_SPECS:
        binary = find_binary(build_dir, name)
        png = render_gallery_png(binary, name, out_name, rows, tc_mod, raw)
        if not png:
            raise SystemExit(f"[PNG 为空] {name} 没有产出任何位图字节")
        meta = parse_png_meta(png, out_name)
        cell_grid = out_name in CELL_GRID_PNGS
        meta_errors = check_png_metadata(meta, out_name, cell_grid=cell_grid)
        if not verify_build:
            if meta_errors:
                raise SystemExit("\n".join(f"[元数据非法] {e}" for e in meta_errors))
            emit_png(IMAGES_DIR / out_name, png)
            continue
        path = IMAGES_DIR / out_name
        if not path.exists():
            errors.append(f"缺少仓库内配图：{path.relative_to(ROOT)}")
            continue
        committed = parse_png_meta(path.read_bytes(), out_name)
        errors.extend(meta_errors)
        errors.extend(check_png_metadata(committed, f"{out_name}(仓库内)", cell_grid=cell_grid))
        for field in ("width", "height", "bit_depth", "color_type", "interlace"):
            regen, stored = getattr(meta, field), getattr(committed, field)
            if regen != stored:
                errors.append(
                    f"{out_name}: 重建后 {field}={regen} ≠ 仓库内 {stored}（图结构已变；"
                    "请在本地重跑生成，由人查看图片 diff 后再提交）"
                )
        if not meta_errors:
            print(f"metadata 一致：docs/images/{out_name} "
                  f"({meta.width}×{meta.height}, {meta.byte_size}B, RGBA/8bit)")
    if errors:
        print("\n".join(f"[构建后校验失败] {e}" for e in errors), file=sys.stderr)
        return 1
    if verify_build:
        print(f"配图构建后校验通过：{len(PNG_SPECS)} 张配图元数据与仓库内一致（不比对像素 hash）")
    return 0


def check_static() -> int:
    """纯静态校验：只读源码 / 文本快照 / PNG 头，不跑示例、不加载共享库。"""
    errors: list[str] = []
    names = example_list()
    entries = [(name, description_of(name)) for name in names]
    index_path = ROOT / "docs" / "gallery.md"
    if not index_path.exists():
        errors.append("缺少 docs/gallery.md")
    elif index_path.read_text(encoding="utf-8") != gallery_index(entries):
        errors.append("docs/gallery.md 与示例清单/职责注释不一致（重跑 tools/gen_gallery.py）")
    for name in names:
        snap = GALLERY_DIR / f"{name}.txt"
        if not snap.exists() or snap.stat().st_size == 0:
            errors.append(f"缺少或为空的文本快照：{snap.relative_to(ROOT)}")
    for _, out_name, _ in PNG_SPECS:
        path = IMAGES_DIR / out_name
        if not path.exists():
            errors.append(f"缺少配图：{path.relative_to(ROOT)}")
            continue
        try:
            meta = parse_png_meta(path.read_bytes(), out_name)
        except SystemExit as exc:
            errors.append(str(exc))
            continue
        errors.extend(check_png_metadata(meta, out_name, cell_grid=out_name in CELL_GRID_PNGS))
    if errors:
        print("\n".join(f"[静态校验失败] {e}" for e in errors), file=sys.stderr)
        return 1
    print(f"配图与画廊静态校验通过：{len(names)} 个文本快照、{len(PNG_SPECS)} 张配图元数据合法")
    return 0


def main(argv: list[str]) -> int:
    check = "--check" in argv
    verify_build = "--verify-build" in argv
    png_mode = "--png" in argv
    if check and verify_build:
        raise SystemExit("--check（纯静态）与 --verify-build（构建后）互斥，请分开调用")
    if check and png_mode:
        raise SystemExit("--check 纯静态校验不接受 --png；构建后配图校验请用 --png --verify-build")
    if check:
        return check_static()
    build_dir = ROOT / "build" / "debug-windows"
    if "--build-dir" in argv:
        i = argv.index("--build-dir")
        build_dir = Path(argv[i + 1])
        if not build_dir.is_absolute():
            build_dir = ROOT / build_dir

    if png_mode:
        return generate_pngs(build_dir, verify_build)

    changed = False
    entries: list[tuple[str, str]] = []
    for name in example_list():
        out = run_example_text(find_binary(build_dir, name))
        changed |= emit_snapshot(GALLERY_DIR / f"{name}.txt", out, verify_build)
        entries.append((name, description_of(name)))

    changed |= emit_snapshot(ROOT / "docs" / "gallery.md", gallery_index(entries), verify_build)
    if verify_build:
        if changed:
            print("[构建后校验失败] 示例快照/画廊索引与当前构建输出不一致", file=sys.stderr)
            return 1
        print("示例快照与画廊索引构建后校验一致")
        return 0
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
