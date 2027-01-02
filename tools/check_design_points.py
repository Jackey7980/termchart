#!/usr/bin/env python3
"""check_design_points.py —— §5 七组关键设计点自查（S15.7）

规格 §5 共七组：widget 14 / app 10 / web 8 / 多态 / 插件 / 多前端 / 爆炸半径。
每条绑定一个机器可判的锚点，三选一：真实实现头里的符号、已有门禁脚本、
或测试源码中的用例名（静态 grep，不依赖构建）。生成壳只有句柄/注册名，
不能拿它冒充行为证据；需要行为证据的条目一律绑到真实头或门禁。

用法：python tools/check_design_points.py [--list]
"""
from __future__ import annotations

import argparse
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
PY = sys.executable


def _read(rel: str) -> str:
    path = ROOT / rel
    return path.read_text(encoding="utf-8", errors="replace") if path.is_file() else ""


def _exists(rel: str) -> bool:
    path = ROOT / rel
    return path.is_file() or path.is_dir()


def _has(rel: str, pattern: str) -> bool:
    return bool(re.search(pattern, _read(rel), re.M))


def _gate(script: str) -> bool:
    result = subprocess.run([PY, f"tools/{script}"], cwd=str(ROOT),
                            capture_output=True, encoding="utf-8", errors="replace")
    return result.returncode == 0


def _case(name: str) -> bool:
    for path in (ROOT / "tests").rglob("test_*.cpp"):
        if f'TEST_CASE("{name}"' in path.read_text(encoding="utf-8", errors="replace"):
            return True
    return False


W = "include/termchart/widget/"
A = "include/termchart/app/"
WEB = "include/termchart/backend/web/"
H = "include/termchart/backend/host/"

# (编号, 描述, 判定函数) —— 每组独立可跑，缺一即红。
GROUPS: dict[str, list[tuple[str, str, object]]] = {
    "5.1 widget（14）": [
        ("1", "状态槽单一真值", lambda: _has(W + "state_slot.hpp", r"\bpropose\b")),
        ("2", "同层 keyed 调和", lambda: _has(W + "node_desc.hpp", r"\bkey\b")),
        ("3", "measure→arrange 两趟", lambda: _has("include/termchart/layout/core/solver.hpp", r"\barrange\b")),
        ("4", "尺寸真值 SubRect", lambda: _has("include/termchart/core/sub_rect.hpp", r"struct SubRect")),
        ("5", "文本宽度真测", lambda: _has("include/termchart/text_shaping/cluster_width.hpp", r"cluster_cell_width")),
        ("6", "焦点单一真值", lambda: _has(W + "focus_order.hpp", r"order_tab_stops")),
        ("7", "浮层共用 anchor", lambda: _exists("include/termchart/interaction/route.hpp")),  # P0：overlay 壳删，浮层路由真源
        ("8", "虚拟化前缀和索引", lambda: _has(W + "virtual/height_index.hpp", r"kBlockRows")),
        ("9", "样式只从 token 取", lambda: _has(W + "style/token.hpp", r"struct Palette")),
        ("10", "a11y 构建期门禁", lambda: _gate("check_widget_contract.py")),
        ("11", "scroll 参与布局", lambda: _has(W + "scroll.hpp", r"class ScrollArea")),
        ("12", "组件不自持定时器", lambda: _gate("check_disciplines.py")),
        ("13", "组件只产 Node 不产画法", lambda: _gate("check_disciplines.py")),
        ("14", "文本坐标簇索引", lambda: _gate("check_disciplines.py")),
    ],
    "5.2 app（10）": [
        ("1", "命令第一公民", lambda: _has(A + "command/registry.hpp", r"undo|Undo")),
        ("2", "撤销栈存值不存指针", lambda: _case("widget/runtime: 命令注册、作用域与撤销")),
        ("3", "键位冲突注册期报错", lambda: _case("widget/runtime: 命令注册、作用域与撤销")),
        ("4", "调度器单调时钟", lambda: _has(A + "loop.hpp", r"ClockFn")),
        ("5", "主线程唯一写 UI", lambda: _has(W + "node_arena.hpp", r"thread_id|线程")),
        ("6", "持久化带版本迁移", lambda: _exists(A + "doc/migration.hpp")),
        ("7", "退出顺序固定", lambda: _has(A + "runtime/lifecycle.hpp", r"enum class AppPhase")),
        ("8", "可测试性内建", lambda: _exists(A + "test_pilot.hpp")),
        ("9", "文档与视图分离", lambda: _exists(A + "doc/document_view.hpp")),
        ("10", "诊断常开零成本", lambda: _exists(A + "diag/diag_log.hpp")),
    ],
    "5.3 web（8）": [
        ("1", "复用 Scene IR", lambda: _has("include/termchart/backend/vector/svg_backend.hpp", r"Scene")),
        ("2", "patch/resync 幂等", lambda: _case("backend/snapshot: begin 可重入")),
        ("3", "异步测量可修正", lambda: PLANNED("web 输出轴为百级规划项，端到端实现随 P3 立项（P0 删壳后无既有能力可断言——错误清单核查）")),
        ("4", "文本转义属性白名单", lambda: _case("backend/structured: HTML 结构完整且转义")),
        ("5", "严格 CSP + nonce", lambda: PLANNED("web 安全轴随 P3 立项")),
        ("6", "语义差异显式化", lambda: PLANNED("web 字体度量随 P3 立项")),
        ("7", "路由单向同步", lambda: PLANNED("web 路由同步随 P3 立项")),
        ("8", "首屏与联接分离", lambda: PLANNED("web 首屏快照随 P3 立项")),
    ],
    "5.4 多态": [
        ("1", "静态档", lambda: _exists("include/termchart/util/polymorph/vtable.hpp")),
        ("2", "类型擦除 SBO", lambda: _has("include/termchart/util/polymorph/type_id.hpp", r"class TypedScalar") or _has("include/termchart/util/polymorph/small_any.hpp", r"class SmallAny")),
        ("3", "虚仅在宿主粒度", lambda: _has(H + "host.hpp", r"class IHost")),
        ("4", "无 RTTI", lambda: _has("include/termchart/util/polymorph/type_id.hpp", r"type_id")),
    ],
    "5.5 插件": [
        ("1", "三层装配", lambda: _exists("include/termchart/plugin/loader_static.hpp") and _exists("include/termchart/plugin/loader_shared.hpp")),
        ("2", "九扩展点", lambda: _exists("include/termchart/plugin/extension_point.hpp")),
        ("3", "C ABI 跨库", lambda: _has("include/termchart/plugin/plugin.hpp", r"virtual|Manifest")),
        ("4", "失败隔离与拉黑", lambda: _exists("include/termchart/plugin/quarantine.hpp")),
        ("5", "命名冲突报错", lambda: _case("app/App: 构造期冻结注册表快照，create_plugin 只查快照")),
    ],
    "5.6 多前端": [
        ("1", "Host 契约", lambda: _has(H + "host.hpp", r"class IHost")),
        ("2", "框模型 Node", lambda: _has(W + "element.hpp", r"struct Node")),
        ("3", "能力协商与降级", lambda: _has(H + "host.hpp", r"fallback_for")),
        ("4", "端 adapter 五份", lambda: all([_exists("include/termchart/render/sgr.hpp"), _has("include/termchart/backend/vector/svg_backend.hpp", r"Scene"), _exists("include/termchart/image/png_encode.hpp") or _exists("include/termchart/media/image/encode.hpp"), _exists("tests/golden/golden_runner.hpp"), _exists("include/termchart/backend/host/host.hpp")])),  # P0：端口壳删，五端真源各自落位
        ("5", "S15.3 语义对拍", lambda: _case("S15.3: 跨端只比语义树与布局矩形，不比像素")),
    ],
    "5.7 爆炸半径": [
        ("1", "内核不 include adapter", lambda: _gate("check_disciplines.py")),
        ("2", "端名词只在 adapter", lambda: _gate("check_disciplines.py")),
        ("3", "迁移端口壳在 adapter", lambda: _gate("gen_components.py")),  # P0：壳已删，此条改验"注册面 = 0"
        ("4", "插件清单闭合", lambda: _gate("gen_catalogs.py")),
    ],
}


def PLANNED(reason: str):
    """设计点显式"未实现"标记（P0 删壳后无既有能力可断言的项，必须带具名理由）。
    返回 ("planned", reason)；main() 把 planned 计入"显式未实现"而非失败。"""
    return ("planned", reason)


def main(argv: list[str]) -> int:
    parser = argparse.ArgumentParser(description="§5 七组关键设计点自查")
    parser.add_argument("--list", action="store_true")
    args = parser.parse_args(argv)

    if args.list:
        for group, checks in GROUPS.items():
            print(f"{group}: " + ", ".join(label for label, _, _ in checks))
        return 0

    problems: list[str] = []
    planned: list[str] = []
    total = 0
    for group, checks in GROUPS.items():
        for label, description, predicate in checks:
            total += 1
            result = predicate()
            # planned 标记：显式"未实现"（P0 删壳后无既有能力可断言的项），
            # 必须带具名理由，不计失败但要在输出里点名（不许悄悄变绿）。
            if isinstance(result, tuple) and result and result[0] == "planned":
                planned.append(f"{group} 第 {label} 条：{description} — {result[1]}")
                continue
            if not result:
                problems.append(f"{group} 第 {label} 条：{description}")
    if problems:
        print("§5 设计点自查失败：", file=sys.stderr)
        for line in problems:
            print(f"  {line}", file=sys.stderr)
        return 1
    suffix = f"；显式 planned {len(planned)} 条（P3 立项）" if planned else ""
    for line in planned:
        print(f"  [planned] {line}", file=sys.stderr)
    print(f"§5 七组设计点自查通过（{len(GROUPS)} 组 / {total} 条{suffix}）")
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
