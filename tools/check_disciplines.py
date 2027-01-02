#!/usr/bin/env python3
"""check_disciplines.py —— §6 二十一组纪律总门禁（S15.4，规格 6.21–6.41）

不重写已有检查：能复用的一律 subprocess 调现有脚本；这里只补尚无工具的条目，
并把 21 条统一成一个退出点，便于 CI 与发布核验一次跑全。
"""
from __future__ import annotations

import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PY = sys.executable

# 已有脚本直接复用（编号 → 脚本）。
DELEGATED = {
    21: "check_layers.py",
    22: "check_widget_contract.py",
    23: "check_layers.py",
    30: "check_unit_literal.py",
    31: "golden_relock.py",
    32: "check_widget_contract.py",
    41: "check_no_raw_pointer_member.py",
}
EXTRA = {31: ["--check"], 22: ["--verify-style"]}

# 纯文本规则：编号 → (说明, 正则, 禁止出现的作用域)
TEXT_RULES = {
    24: ("组件不许 std::format / modules", re.compile(r"\bstd::format\s*<|^\s*module\s+", re.M), "include/termchart/widget"),
    25: ("组件不许漏出画法（直接写 ANSI 字节）", re.compile(r'\\x1b\[|\\033\['), "include/termchart/widget"),
    26: ("文本坐标只许簇索引：禁止 cp_index 变量名", re.compile(r"\bcp_index\b"), "include/termchart/widget"),
    27: ("端名词只在 adapter（禁止 widget 里出现 xterm/win32 字面量）",
         re.compile(r'"(?:xterm|win32|konsole)"'), "include/termchart/widget"),
    29: ("能力缺失不许静默吞掉：禁止 catch(...){ } 空块",
         re.compile(r"catch\s*\(\s*\.\.\.\s*\)\s*\{\s*\}"), "include/termchart"),
    33: ("呈现纪律：光标不许进 patch", re.compile(r"cursor.*patch\s*=\s*true"), "include/termchart/render"),
    34: ("端口纪律：IHost 之外不许 owns_loop 分支", re.compile(r"owns_loop\s*=="),
         "include/termchart/widget"),
    35: ("分页纪律：禁止裸 magic 行数", re.compile(r"\brow_count\s*=\s*\d{3,}"), "include/termchart/widget"),
}

# 6.28 / 6.36–6.40 的结构性断言：每条编号可挂多作用域规则。
# 这些是"会让内核漏端假设/语义走样"的红线，静态文本即可判定；
# 完整运行期验收由 check_acceptance.py 的 §7 对应用例承担。
MULTI_RULES: list[tuple[int, str, re.Pattern[str], tuple[str, ...]]] = [
    (28, "新端 diff=0 的结构前提：内核不得 include adapter", re.compile(
        r'#\s*include\s+[<"]termchart/backend/adapter/'),
        ("include/termchart/widget", "include/termchart/app",
         "include/termchart/util", "include/termchart/layout")),
    (36, "虚拟化纪律：offset 必须受控，容器不许私存 scroll_offset_",
        re.compile(r"\bscroll_offset_\b"), ("include/termchart/widget/virtual",)),
    (37, "焦点纪律：基类 focusable 默认必须 false",
        re.compile(r"focusable_\s*=\s*true"), ("include/termchart/widget",)),
    (37, "路由纪律：interaction 不许 dynamic_cast 判类型",
        re.compile(r"\bdynamic_cast\s*<"), ("include/termchart/interaction",)),
    (38, "Web 纪律：widget 层禁读视口尺寸",
        re.compile(r"\b(?:viewport_width|viewport_height|screen_width|screen_height)\b"),
        ("include/termchart/widget",)),
    (38, "Web 纪律：库内禁 !important",
        re.compile(r"!\s*important"), ("include/termchart",)),
    (39, "浮层纪律：五层制不靠整数 z-index",
        re.compile(r"\bz_index\b"), ("include/termchart",)),
    (40, "布局纪律：layout/core 不得依赖 widget/app",
        re.compile(r'#\s*include\s+[<"]termchart/(?:widget|app)/'),
        ("include/termchart/layout/core",)),
]

# 结构性文件断言：这些门禁的"存在性"本身即规格出口。
REQUIRED_FILES: dict[int, tuple[str, ...]] = {
    36: ("include/termchart/widget/virtual/height_index.hpp",
         "include/termchart/widget/virtual/virtual_list.hpp"),
    37: ("include/termchart/widget/focus_order.hpp",
         "include/termchart/interaction/focus.hpp"),
    38: ("include/termchart/widget/style/token.hpp",
         "include/termchart/widget/style/scope.hpp"),
    39: ("include/termchart/interaction/route.hpp",),  # P0：overlay_router 壳删除，浮层路由真源是 interaction/route.hpp
    40: ("include/termchart/layout/core/solver.hpp",
         "include/termchart/layout/core/intrinsic.hpp"),
}


def run_delegated() -> list[str]:
    problems: list[str] = []
    for number, script in sorted(DELEGATED.items()):
        args = [PY, str(ROOT / "tools" / script), *EXTRA.get(number, [])]
        if script == "golden_relock.py":
            args.append("--check")
        result = subprocess.run(args, cwd=str(ROOT), capture_output=True,
                                encoding="utf-8", errors="replace")
        if result.returncode != 0:
            problems.append(f"6.{number} {script}: " +
                            (result.stderr.strip().splitlines() or ["失败"])[0])
    return problems


def _scan(number: int, label: str, pattern: re.Pattern[str], scopes: tuple[str, ...]) -> list[str]:
    problems: list[str] = []
    for scope in scopes:
        base = ROOT / scope
        if not base.exists():
            continue
        for path in base.rglob("*"):
            if path.suffix not in {".hpp", ".cpp"} or not path.is_file():
                continue
            text = path.read_text(encoding="utf-8", errors="replace")
            for lineno, line in enumerate(text.splitlines(), 1):
                if line.strip().startswith(("//", "*")):
                    continue
                if pattern.search(line):
                    problems.append(f"6.{number} {label}: "
                                    f"{path.relative_to(ROOT)}:{lineno}")
    return problems


def run_text_rules() -> list[str]:
    problems: list[str] = []
    for number, (label, pattern, scope) in TEXT_RULES.items():
        problems += _scan(number, label, pattern, (scope,))
    for number, label, pattern, scopes in MULTI_RULES:
        problems += _scan(number, label, pattern, scopes)
    return problems


def run_required_files() -> list[str]:
    return [f"6.{number} 缺少规格要求的门禁锚点文件：{rel}"
            for number, rels in REQUIRED_FILES.items() for rel in rels
            if not (ROOT / rel).is_file()]


def rule_numbers() -> list[int]:
    return sorted(set(range(21, 42)))


def covered_numbers() -> set[int]:
    """21 条编号中已有可执行检查（含委托脚本与文本/文件断言）的集合。"""
    return (set(DELEGATED) | set(TEXT_RULES)
            | {number for number, _, _, _ in MULTI_RULES}
            | set(REQUIRED_FILES))


def main(argv: list[str]) -> int:
    problems = run_delegated() + run_text_rules() + run_required_files()
    if problems:
        print("§6 纪律门禁失败：", file=sys.stderr)
        for line in problems:
            print(f"  {line}", file=sys.stderr)
        return 1
    print(f"§6 二十一组纪律门禁通过（{len(rule_numbers())} 条规则）")
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
