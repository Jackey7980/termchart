#!/usr/bin/env python3
"""check_doc_coverage.py —— 公开头文档覆盖率棘轮门禁（check_all 的一项）。

为什么不用 Doxygen 的 WARN_IF_UNDOCUMENTED 直接当门禁：公开头使用 `//` 行注释
风格，Doxygen 只认 `///` / `/** */`；开 EXTRACT_ALL=NO + WARN_IF_UNDOCUMENTED
会一次产出约 6794 条类级未文档告警。这里改用宽松口径做**棘轮**：

  * 扫描 include/termchart/** 与 include/termchart_gui/** 的公开头；
  * 统计 class/struct/enum 定义与函数声明/定义（顶层与类内均计）；
  * 声明前紧邻注释块（`//`、`///`、`/** */`、`/* */`）或同行行尾注释即算已文档；
  * 另记录 strict 口径（仅 `///`、`//!`、`/** */` 等 Doxygen 真能识别的形式）；
  * 与 tools/doc_coverage_baseline.json 逐文件比较：未文档声明数**只许减不许增**，
    新增头文件的未文档声明必须为 0；
  * 同时把覆盖率汇总写成 docs/reference/doc_coverage.md（站点可见的仪表盘页），
    默认模式会校验它是否最新（与 --check 生成器同一口径）；
  * 断言 Doxygen 配置互斥锁：WARN_AS_ERROR=YES 时 WARN_IF_UNDOCUMENTED 必须为 NO。

用法：
    python tools/check_doc_coverage.py            # 校验门禁 + 报告一致
    python tools/check_doc_coverage.py --update   # 重新锁定基线并刷新报告
"""
from __future__ import annotations

import json
import re
import sys
from pathlib import Path

from _genutil import ROOT, emit, wants_check

INCLUDE_ROOTS = [ROOT / "include" / "termchart", ROOT / "include" / "termchart_gui"]
BASELINE = ROOT / "tools" / "doc_coverage_baseline.json"
REPORT = ROOT / "docs" / "reference" / "doc_coverage.md"
DOXYFILE = ROOT / "Doxyfile"

TYPE_RE = re.compile(
    r"^\s*(?:template\s*<.*?>\s*)?(?:inline\s+)?"
    r"(class|struct|enum(?:\s+class|\s+struct)?)\s+(\w+)"
)
NAMESPACE_RE = re.compile(r"^\s*(?:inline\s+)?namespace\b|^\s*extern\s+\"C\"")
FUNC_START_RE = re.compile(
    r"^\s*(?:template\s*<.*?>\s*)?"
    r"(?:\[\[[^\]]*\]\]\s*)*"
    r"(?:(?:inline|constexpr|consteval|static|virtual|explicit|friend|const|noexcept|"
    r"TERMCHART_API|TERMCHART_ABI_STABLE|TERMCHART_DEPRECATED)\s+)*"
    r"(?:[A-Za-z_][\w:<>,*&\s]*?\s+)?"
    r"(operator\s*[^\s(]+|[A-Za-z_]\w*)\s*\("
)
CONTROL_PREFIX = re.compile(
    r"^\s*(?:if|for|while|switch|catch|return|else|do|case|default|using|typedef|"
    r"static_assert|sizeof|alignof|decltype|new|delete|throw|requires)\b"
)
ASSIGN_BEFORE_PAREN = re.compile(r"(?<![=!<>])=(?!=)[^(]*\(")
IGNORED_MACRO = re.compile(r"^\s*[A-Z][A-Z0-9_]{3,}\s*\(")
PREPROCESSOR = re.compile(r"^\s*#")

# 只有这些“代码行以声明尾部结束”的写法才认为声明结束（用于跳过跨行签名的续行）。
TERMINATORS = (";", "{", ")", "}")


def split_code_comment(line: str) -> tuple[str, bool, bool, bool]:
    """返回 (去注释后的代码, 是否有注释行, 是否 strict 注释, 是否行尾注释)。

    近似处理：不解析字符串里的转义；公开头没有把 `//` 放进字符串字面量的写法。
    """
    stripped = line.strip()
    if stripped.startswith("///") or stripped.startswith("//!") or stripped.startswith("/**") \
            or stripped.startswith("/*!") or stripped.startswith("* ") or stripped == "*":
        return "", True, True, False
    if stripped.startswith("//") or stripped.startswith("/*"):
        return "", True, False, False
    i_plain = line.find("//")
    i_block = line.find("/*")
    cand = [i for i in (i_plain, i_block) if i >= 0]
    if not cand:
        return line, False, False, False
    cut = min(cand)
    comment = line[cut:]
    strict = comment.lstrip().startswith(("///", "//!", "/**", "/*!"))
    return line[:cut], False, strict, True


def is_decl_start(code: str) -> bool:
    s = code.strip()
    if not s or PREPROCESSOR.match(code):
        return False
    if NAMESPACE_RE.match(code):
        return False
    if CONTROL_PREFIX.match(code):
        return False
    if IGNORED_MACRO.match(code):
        return False
    if s.startswith(("using ", "typedef ", "friend ", "static_assert", "public:", "private:",
                     "protected:", "#endif", "#else", "#elif")):
        return False
    m = TYPE_RE.match(code)
    if m:
        # 前向声明 `class X;` 且无 `{` 不计；一行式 `struct X { ... };` 计入一个类型声明。
        if ";" in s and "{" not in s and ":" not in s:
            return False
        return True
    if "(" not in s:
        return False
    if ASSIGN_BEFORE_PAREN.search(s):
        return False
    return bool(FUNC_START_RE.match(code))


def paren_balance(code: str) -> int:
    return code.count("(") - code.count(")")


def analyze(path: Path) -> dict[str, int]:
    lines = path.read_text(encoding="utf-8", errors="replace").splitlines()
    total = doc_loose = doc_strict = 0
    prev_comment = False
    prev_strict = False
    in_decl = False
    in_macro = False
    pending_parens = 0
    for raw in lines:
        code, is_comment, is_strict, trailing = split_code_comment(raw)
        # 多行宏定义体不是公开声明，跳过其续行（否则 `class Cls final \` 会被误计）。
        if in_macro:
            if not raw.rstrip().endswith("\\"):
                in_macro = False
            prev_comment = False
            prev_strict = False
            continue
        if PREPROCESSOR.match(code) and raw.rstrip().endswith("\\"):
            in_macro = True
            prev_comment = False
            prev_strict = False
            continue
        if is_comment:
            prev_comment = True
            prev_strict = prev_strict or is_strict
            continue
        if not code.strip():
            if raw.strip() == "":
                prev_comment = False
                prev_strict = False
            continue

        if in_decl:
            pending_parens += paren_balance(code)
            if pending_parens <= 0 and any(t in code for t in TERMINATORS):
                in_decl = False
            prev_comment = False
            prev_strict = False
            continue

        if is_decl_start(code):
            total += 1
            if prev_comment or trailing:
                doc_loose += 1
            if prev_strict or (trailing and is_strict):
                doc_strict += 1
            # 跨行声明：括号未闭合或以续行符/逗号结尾时挂起，后续行不计新声明。
            s = code.strip()
            if paren_balance(code) > 0 or (s.endswith((",", "("))):
                in_decl = True
                pending_parens = paren_balance(code)
        prev_comment = False
        prev_strict = False
    return {"total": total, "documented": doc_loose, "strict": doc_strict}


def collect(selected: list[str] | None = None) -> dict[str, dict[str, int]]:
    files: dict[str, dict[str, int]] = {}
    if selected is not None:
        roots = [root.resolve() for root in INCLUDE_ROOTS]
        for raw in selected:
            path = Path(raw)
            if not path.is_absolute():
                path = ROOT / path
            path = path.resolve()
            if path.suffix != ".hpp" or not path.is_file():
                continue
            if not any(root == path or root in path.parents for root in roots):
                continue
            rel = path.relative_to(ROOT / "include").as_posix()
            if "detail/" in rel or "/detail/" in rel:
                continue
            files[rel] = analyze(path)
        return dict(sorted(files.items()))
    for root in INCLUDE_ROOTS:
        if not root.is_dir():
            continue
        for path in sorted(root.rglob("*.hpp")):
            rel = path.relative_to(ROOT / "include").as_posix()
            if "detail/" in rel or "/detail/" in rel:
                continue
            files[rel] = analyze(path)
    return files


def module_of(rel: str) -> str:
    parts = rel.split("/")
    if parts[0] == "termchart_gui":
        return "termchart_gui"
    if len(parts) < 3:
        return "（顶层头）"
    return parts[1]


def aggregate(files: dict[str, dict[str, int]]) -> list[tuple[str, int, int, int]]:
    mods: dict[str, list[int]] = {}
    for rel, st in files.items():
        row = mods.setdefault(module_of(rel), [0, 0, 0])
        row[0] += st["total"]
        row[1] += st["documented"]
        row[2] += st["strict"]
    return sorted(((m, v[0], v[1], v[2]) for m, v in mods.items()), key=lambda x: x[0])


def render_report(files: dict[str, dict[str, int]]) -> str:
    total = sum(s["total"] for s in files.values())
    doc = sum(s["documented"] for s in files.values())
    strict = sum(s["strict"] for s in files.values())
    pct = (100.0 * doc / total) if total else 0.0
    spct = (100.0 * strict / total) if total else 0.0
    version = "1.1.1"
    vpath = ROOT / "include" / "termchart" / "version.hpp"
    if vpath.is_file():
        m = re.search(r'TERMCHART_VERSION_STRING\s+"([^"]+)"', vpath.read_text(encoding="utf-8"))
        if m:
            version = m.group(1)
    out = [
        "<!-- 由 tools/check_doc_coverage.py 生成，禁手改。更新方式：python tools/check_doc_coverage.py --update -->",
        "# 文档覆盖率仪表盘",
        "",
        f"当前版本 **{version}** · 公开头 **{len(files)}** 个 · 声明 **{total}** 个 · "
        f"已文档 **{doc}**（{pct:.1f}%） · Doxygen 严格口径（`///` / `/** */`）**{strict}**（{spct:.1f}%）",
        "",
        "口径：`//` 行注释紧邻声明或同行行尾注释即计为“已文档”；"
        "严格口径只认 Doxygen 真正索引的 `///`、`//!`、`/** */`、`/*! */`。"
        "门禁是棘轮：未文档声明数只许减不许增，新增头文件必须 0 未文档声明"
        "（基线在 `tools/doc_coverage_baseline.json`，由 `check_all` 的 `check_doc_coverage` 守住）。",
        "",
        "## 按模块",
        "",
        "| 模块 | 头文件数 | 声明数 | 已文档 | 覆盖率 | 严格口径 |",
        "| --- | ---: | ---: | ---: | ---: | ---: |",
    ]
    for mod, t, d, s in aggregate(files):
        hcount = sum(1 for rel in files if module_of(rel) == mod)
        p = (100.0 * d / t) if t else 0.0
        out.append(f"| {mod} | {hcount} | {t} | {d} | {p:.1f}% | {s} |")
    out += [
        "",
        "## 如何提高覆盖率",
        "",
        "1. 新写/改动的公开声明用 `///` 或 `/** */` Doxygen 注释（至少一句 `\\brief`，函数补 `\\param`/`\\return`，枚举值用 `///<`）。",
        "2. 只改注释不会破坏 ABI/行为；改完运行 `python tools/check_doc_coverage.py --update` 收紧基线与刷新本页。",
        "3. 相关自定义命令（`ALIASES`）：`\\threadsafety{...}`、`\\complexity{...}`、`\\abi{...}`、`\\terminal{...}`、`\\since`。",
        "",
    ]
    return "\n".join(out)


def write_baseline(files: dict[str, dict[str, int]]) -> None:
    data = {
        "note": "生成的文档覆盖率基线；undocumented 只许减不许增。更新：python tools/check_doc_coverage.py --update",
        "files": {
            rel: {
                "total": st["total"],
                "documented": st["documented"],
                "undocumented": st["total"] - st["documented"],
                "strict": st["strict"],
            }
            for rel, st in sorted(files.items())
        },
    }
    BASELINE.write_text(json.dumps(data, ensure_ascii=False, indent=1) + "\n", encoding="utf-8")


def check_against_baseline(files: dict[str, dict[str, int]]) -> list[str]:
    if not BASELINE.is_file():
        return [f"[缺少基线] {BASELINE.relative_to(ROOT)} —— 先运行 --update 锁定基线"]
    base = json.loads(BASELINE.read_text(encoding="utf-8")).get("files", {})
    problems: list[str] = []
    for rel, st in sorted(files.items()):
        undoc = st["total"] - st["documented"]
        b = base.get(rel)
        if b is None:
            if undoc > 0:
                problems.append(
                    f"[新增头文件未达标] {rel}: {undoc}/{st['total']} 个公开声明缺文档"
                    f"（新增头文件必须全部有文档注释）"
                )
            continue
        if undoc > b.get("undocumented", 0):
            problems.append(
                f"[文档回退] {rel}: 未文档声明 {b.get('undocumented', 0)} -> {undoc}，"
                f"请给新增声明补注释（或确认后 --update）"
            )
    return problems


def check_doxyfile_coupling() -> list[str]:
    """锁：WARN_AS_ERROR=YES 时 WARN_IF_UNDOCUMENTED 必须为 NO。

    公开头普遍使用 `//` 而非 `///`；若打开 Doxygen 的 WARN_IF_UNDOCUMENTED
    并同时 WARN_AS_ERROR=YES，会一次产出数千条“未文档”告警让文档构建必败。
    文档覆盖率由本脚本的宽松棘轮门禁负责，两者不能同时打开。
    """
    if not DOXYFILE.is_file():
        return []
    conf: dict[str, str] = {}
    for raw in DOXYFILE.read_text(encoding="utf-8").splitlines():
        line = raw.split("#", 1)[0].strip()
        if "=" not in line:
            continue
        key, value = line.split("=", 1)
        conf[key.strip()] = value.strip()
    warn_as_error = conf.get("WARN_AS_ERROR", "NO").upper()
    warn_undoc = conf.get("WARN_IF_UNDOCUMENTED", "NO").upper()
    if warn_as_error.startswith("YES") and warn_undoc.startswith("YES"):
        return [
            "[Doxygen 配置互斥] Doxyfile 同时打开 WARN_AS_ERROR=YES 与 "
            "WARN_IF_UNDOCUMENTED=YES：公开头的 `//` 注释不被 Doxygen 识别，"
            "会产生数千条告警导致文档构建必败；请保持 WARN_IF_UNDOCUMENTED=NO"
            "（文档覆盖率由 check_doc_coverage.py 的棘轮门禁负责）"
        ]
    return []


def main() -> int:
    args = sys.argv[1:]
    update = "--update" in args
    selected: list[str] | None = None
    if "--files" in args:
        i = args.index("--files")
        selected = args[i + 1:]
    if update and selected is not None:
        raise SystemExit("--update 不能与 --files 同时使用（基线/报告是全量快照）")
    files = collect(selected)
    if selected is not None:
        problems = check_against_baseline(files)
        total = sum(s["total"] for s in files.values())
        doc = sum(s["documented"] for s in files.values())
        strict = sum(s["strict"] for s in files.values())
        print(f"文档覆盖率（部分文件 {len(files)} 个）：{doc}/{total}，严格口径 {strict}")
        for line in problems:
            print(line, file=sys.stderr)
        return 1 if problems else 0
    report = render_report(files)
    if update:
        write_baseline(files)
        emit(REPORT, report, check=False)
        total = sum(s["total"] for s in files.values())
        doc = sum(s["documented"] for s in files.values())
        print(f"基线已更新：{len(files)} 个公开头，{doc}/{total} 已文档"
              f"（{100.0 * doc / total if total else 0:.1f}%）")
        return 0

    rc = emit(REPORT, report, check=True)
    problems = check_doxyfile_coupling()
    problems += check_against_baseline(files)
    total = sum(s["total"] for s in files.values())
    doc = sum(s["documented"] for s in files.values())
    strict = sum(s["strict"] for s in files.values())
    print(f"文档覆盖率：{doc}/{total}（{100.0 * doc / total if total else 0:.1f}%），"
          f"严格口径 {strict}（{100.0 * strict / total if total else 0:.1f}%）")
    for p in problems:
        print(p, file=sys.stderr)
    return 1 if (problems or rc) else 0


if __name__ == "__main__":
    raise SystemExit(main())
