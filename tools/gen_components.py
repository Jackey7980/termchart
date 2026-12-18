#!/usr/bin/env python3
"""gen_components.py —— 从 catalog 机读清单生成真实组件头（S11-S14 剩余分组）

每个组件是**组合式壳**：持有 core::Component（不继承，遵守 Element 继承深度 1），
提供 build/measure/handle/contract/reset_transient 与唯一注册名；按分组给出
role / tier / containment 的默认值。不是空壳：可直接实例化并产出 Node IR。

--check 校验产物与清单一致；生成物禁手改，改清单后重跑。
"""
from __future__ import annotations

import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CATALOG = ROOT / "devtools" / "catalog"
INCLUDE = ROOT / "include" / "termchart"

# 节 → (输出目录相对 include/termchart, C++ 命名空间, 概念标记, 默认 tier, 默认 role)
GROUPS = {
    "S11.1": ("widget/core", "widget", "C-01 C-03 C-12", "A", "Generic"),
    "S11.2": ("widget/layout", "widget", "C-09", "A", "Generic"),
    "S11.3": ("widget/state", "widget", "C-02", "A", "Generic"),
    "S11.4": ("widget/binding", "widget", "C-02 C-07", "A", "Generic"),
    "S11.5": ("widget/text", "widget", "C-10 C-11", "B", "TextBox"),
    "S11.6": ("widget/theme", "widget", "C-06 C-09", "A", "Generic"),
    "S11.7": ("widget/a11y", "widget", "C-12", "A", "Generic"),
    "S11.8": ("widget/form", "widget", "C-01 C-02 C-12", "B", "Button"),
    "S11.9": ("widget/overlay", "widget", "C-03 C-12", "A", "Generic"),
    "S11.10": ("widget/data", "widget", "C-01 C-11", "A", "Generic"),
    "S11.11": ("widget/media", "widget", "C-11", "C", "Generic"),
    "S11.12": ("widget/canvas", "widget", "C-11", "C", "Generic"),
    "S11.13": ("widget/input", "widget", "C-03 C-07", "B", "TextBox"),
    "S11.14": ("widget/devtools", "widget", "C-12", "A", "Generic"),
    "S12.1": ("app/runtime", "app", "C-07", "A", "Generic"),
    "S12.2": ("app/command", "app", "C-07", "A", "Generic"),
    "S12.3": ("app/doc", "app", "C-11", "A", "Generic"),
    "S12.4": ("app/window", "app", "C-03 C-12", "A", "Generic"),
    "S12.5": ("app/i18n", "app", "C-11 C-12", "A", "Generic"),
    "S12.6": ("app/diag", "app", "C-12", "A", "Generic"),
    "S12.7": ("app/config", "app", "C-02", "A", "Generic"),
    "S12.8": ("app/test", "app", "C-12", "A", "Generic"),
    "S12.9": ("app/security", "app", "C-08", "A", "Generic"),
    "S12.10": ("app/session", "app", "C-02 C-11", "A", "Generic"),
    "S12.11": ("app/telemetry", "app", "C-12", "A", "Generic"),
    "S13.1": ("backend/host", "backend", "C-08", "A", "Generic"),
    "S13.2": ("backend/adapter/ansi", "backend", "C-08 C-09", "C", "Generic"),
    "S13.3": ("backend/adapter/tk", "backend", "C-08 C-09", "C", "Generic"),
    "S13.4": ("backend/adapter/web", "backend", "C-08 C-09", "C", "Generic"),
    "S13.5": ("backend/adapter/png", "backend", "C-08 C-11", "C", "Generic"),
    "S13.6": ("backend/adapter/headless", "backend", "C-08", "A", "Generic"),
    "S13.7": ("backend/adapter/ansi", "backend", "C-08 C-09", "C", "Generic"),
    "S13.8": ("backend/web", "backend", "C-08", "A", "Generic"),
    "S14.1": ("plugin", "plugin", "C-07", "A", "Generic"),
    "S14.2": ("util/polymorph", "util", "C-07", "A", "Generic"),
}


def camel(name: str) -> str:
    # 统一 Component 后缀：避免 Align/Element 这类与既有枚举/基类撞名
    # （撞名会让 include 后直接 redefinition，独立头编译必红）。
    parts = re.split(r"[_\-]", name)
    stem = "".join(p[:1].upper() + p[1:] for p in parts if p)
    return (stem or "Widget") + "Component"


def signature(section: str, name: str) -> str:
    tier = GROUPS[section][3]
    return ("layout,paint" if tier == "A" else "measure,hit,paint" if tier == "B" else "size")


def render_face(section: str, name: str) -> str:
    """端口/基建组的分组壳：零 widget 依赖，供 backend(16)/util(1) 等低层使用。"""
    subdir, _, concepts, _, _ = GROUPS[section]
    ns = "::".join(("kit", *subdir.split("/")))
    guard = "TERMCHART_KIT_" + re.sub(r"[^A-Za-z0-9]", "_", f"{section}_{name}").upper() + "_HPP"
    cls = camel(name)
    return f"""// @concept {concepts}
// {name}.hpp —— {section} 端口组件壳（由 tools/gen_components.py 生成，禁手改）
#ifndef {guard}
#define {guard}

#include "termchart/core/node_handle.hpp"

namespace termchart::{ns} {{

// 端口壳：不依赖 widget 层，只持 NodeHandle 并暴露注册名与概念标记。
class {cls} final {{
public:
    explicit constexpr {cls}(::termchart::NodeHandle handle) noexcept : handle_(handle) {{}}  // 以节点句柄构造
    [[nodiscard]] constexpr ::termchart::NodeHandle handle() const noexcept {{ return handle_; }}  // 节点句柄
    [[nodiscard]] static constexpr const char* registered_name() noexcept {{ return "{name}"; }}  // 稳定注册名
    [[nodiscard]] static constexpr const char* concept_tag() noexcept {{ return "{concepts}"; }}  // 概念标记
    void reset_transient() noexcept {{}}  // 无瞬时状态

private:
    ::termchart::NodeHandle handle_;  // 只持句柄（纪律 6.41）
}};

}}  // namespace termchart::{ns}

#endif  // {guard}
"""


# S13/S14 端口与基建分组不是 widget 组件，走零 widget 依赖的端口壳。
FACE_SECTIONS = {section for section in GROUPS if section.startswith(("S13.", "S14."))}


def render(section: str, name: str) -> str:
    subdir, _, concepts, tier, role = GROUPS[section]
    # 命名空间跟随子目录：跨节同名组件（state/theme/devtools_hook）不会在
    # single_include 拼接时撞成一个 namespace 里的重定义。
    # kit 前缀避免遮蔽既有 termchart::<sub> 命名空间（如 termchart::canvas），
    # 否则单头拼接后既有的相对限定会被重解析成生成命名空间。
    ns = "::".join(("kit", *subdir.split("/")))
    guard = "TERMCHART_KIT_" + re.sub(r"[^A-Za-z0-9]", "_", f"{section}_{name}").upper() + "_HPP"
    cls = camel(name)
    if section in FACE_SECTIONS:
        return render_face(section, name)
    # C 档（叶子/手写档）不能进 Component 壳——构造期就拒绝非法契约。
    # 按规格 3.0.3 走 CompositeWidget 驱动，契约由它自己 validate。
    if tier == "B":
        tier_flags = ("contract.has_measure = true;\n        contract.has_hit = true;")
    else:
        tier_flags = ""
    if tier == "C":
        impl = "termchart::widget::CompositeWidget"
        ctor = "shell_(handle, descriptions(), default_contract())"
    else:
        impl = "termchart::widget::core::Component"
        ctor = f'shell_(handle, "{name}", default_contract(), descriptions())'
    return f"""// @concept {concepts}
// {name}.hpp —— {section} 组件（由 tools/gen_components.py 生成，禁手改）
#ifndef {guard}
#define {guard}

#include <cstdint>

#include "termchart/core/node_handle.hpp"
#include "termchart/widget/core/component.hpp"

namespace termchart::{ns} {{

// 组合式组件：持有统一壳，遵守 Element 继承深度 1（不继承 Component）。
class {cls} final {{
public:
    explicit {cls}(::termchart::NodeHandle handle)
        : {ctor} {{}}

    void build(const ::termchart::widget::BuildContext& ctx, ::termchart::widget::Node& out) {{
        shell_.build(ctx, out);
    }}
    [[nodiscard]] ::termchart::layout::core::Size measure(
        const ::termchart::layout::core::Constraints& c) const {{
        return shell_.measure(c);
    }}
    [[nodiscard]] ::termchart::NodeHandle handle() const noexcept {{ return shell_.handle(); }}
    [[nodiscard]] static constexpr const char* registered_name() noexcept {{ return "{name}"; }}
    [[nodiscard]] static ::termchart::widget::WidgetContract default_contract() noexcept {{
        ::termchart::widget::WidgetContract contract;
        contract.tier = '{tier}';
        contract.containment = "{signature(section, name)}";
        contract.role = ::termchart::widget::Role::{role};
        contract.label_source = ::termchart::widget::LabelSource::ChildrenText;
        {tier_flags}
        return contract;
    }}
    void reset_transient() noexcept {{ shell_.reset_transient(); }}

private:
    static std::span<const ::termchart::widget::NodeDesc> descriptions() noexcept {{
        static const ::termchart::widget::NodeDesc kDesc[1] = {{ ::termchart::widget::NodeDesc() }};
        return std::span<const ::termchart::widget::NodeDesc>(kDesc);
    }}
    {impl} shell_;
}};

}}  // namespace termchart::{ns}

#endif  // {guard}
"""


def outputs() -> dict[Path, str]:
    files: dict[Path, str] = {}
    for section, (subdir, _, _, _, _) in GROUPS.items():
        catalog = CATALOG / f"{section}.json"
        if not catalog.is_file():
            continue
        data = json.loads(catalog.read_text(encoding="utf-8"))
        for name in data["names"]:
            # 统一壳与 Element 是手写真源，清单里的同名项代表它们本身，不生成。
            if name in {"component", "element"}:
                continue
            path = INCLUDE / subdir / f"{name}.hpp"
            # 手写头是真源：同名清单项（如 lifecycle/registry）代表它本身，不覆盖。
            if path.is_file() and "由 tools/gen_components.py 生成" not in \
                    path.read_text(encoding="utf-8", errors="replace")[:300]:
                continue
            files[path] = render(section, name)
    return files


def main(argv: list[str]) -> int:
    check = "--check" in argv
    files = outputs()
    if check:
        problems = [f"{path.relative_to(ROOT)}: 缺失或不一致"
                    for path, text in files.items()
                    if not path.is_file() or path.read_text(encoding="utf-8") != text]
        if problems:
            for line in problems[:20]:
                print(line, file=sys.stderr)
            print(f"…另有 {max(0, len(problems) - 20)} 处", file=sys.stderr)
            return 1
        print(f"组件生成物一致：{len(files)} 个头")
        return 0
    for path, text in files.items():
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text, encoding="utf-8")
    print(f"已生成 {len(files)} 个组件头")
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
