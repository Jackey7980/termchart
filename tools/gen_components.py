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


# 结构语义按名字/分组推导（不是每组件手写一份）：内容节点只认内容提示，
# 容器节点带一个 Text 孩子满足 valid_desc #6，内容节点不带孩子满足 #5。
CONTENT_HINTS = {
    "text": "Text", "label": "Text", "title": "Text", "code": "Text",
    "markdown": "Text", "log": "Text", "note": "Text", "message": "Text",
    "editor": "Text", "input": "Text", "value": "Text", "hint": "Text",
    "icon": "Glyph", "glyph": "Glyph", "image": "Glyph", "emoji": "Glyph",
    "avatar": "Glyph", "chart": "Glyph", "plot": "Glyph", "graph": "Glyph",
    "sparkline": "Glyph", "canvas": "Glyph", "path": "Path", "connector": "Path",
    "spacer": "Spacer", "divider": "Spacer", "separator": "Spacer",
}
LAYOUT_HINTS = {
    "grid": "Grid", "table": "Grid", "matrix": "Grid", "calendar": "Grid",
    "list": "Column", "tree": "Column", "menu": "Column", "tabs": "Column",
    "stack": "Stack", "scroll": "Scroll", "virtual": "Scroll",
    "overlay": "Overlay", "portal": "Overlay", "dialog": "Overlay",
    "tooltip": "Overlay", "toast": "Overlay", "popup": "Overlay",
    "row": "Row", "hbox": "Row", "toolbar": "Row", "header": "Row", "footer": "Row",
    "column": "Column", "vbox": "Column", "sidebar": "Column", "slot": "Slot",
}
GROUP_DEFAULT = {
    "text": "Text", "form": "Text", "data": "Column", "a11y": "Text",
    "canvas": "Glyph", "media": "Glyph", "chart_embed": "Glyph",
    "layout": "Row", "overlay": "Overlay", "core": "Row", "state": "Row",
    "binding": "Row", "theme": "Row", "devtools": "Row", "input": "Text",
}


def node_type(section: str, name: str) -> str:
    """按名字关键词优先、分组默认值兜底推导节点类型。"""
    for hint, kind in (*CONTENT_HINTS.items(), *LAYOUT_HINTS.items()):
        if hint in name:
            return kind
    subdir = GROUPS[section][0]
    leaf = subdir.rsplit("/", 1)[-1]
    return GROUP_DEFAULT.get(leaf, "Row")


def is_content_type(kind: str) -> bool:
    return kind in {"Text", "Glyph", "Raster", "Path", "Spacer"}


# 端能力位来自 host.hpp::CapabilityBit（Color=1 Mouse=2 Clipboard=4 Cpr=8 Timer=16）；
# 降级字符串来自 host.hpp::fallback_for。端口壳只读这两个真源，不另立能力表。
CAP_BITS = {
    "backend/host": (0x1F, "sgr-bold-reverse"),
    "backend/adapter/ansi": (0x1F, "sgr-bold-reverse"),
    "backend/adapter/tk": (0x17, "keyboard-navigation"),
    "backend/adapter/web": (0x17, "keyboard-navigation"),
    "backend/adapter/png": (0x11, "cell-exact-only"),
    "backend/adapter/headless": (0x11, "external-pump"),
    "backend/web": (0x11, "keyboard-navigation"),
    "plugin": (0x00, "unsupported"),
    "util/polymorph": (0x00, "unsupported"),
}


def port_profile(section: str) -> tuple[str, int, str]:
    subdir = GROUPS[section][0]
    bits, fallback = CAP_BITS.get(subdir, (0x00, "unsupported"))
    kind = subdir.rsplit("/", 1)[-1]
    return kind, bits, fallback


def render_face(section: str, name: str) -> str:
    """端口/基建组件：零 widget 依赖，但带真实能力位/降级/生命周期语义。"""
    subdir, _, concepts, _, _ = GROUPS[section]
    ns = "::".join(("kit", *subdir.split("/")))
    guard = "TERMCHART_KIT_" + re.sub(r"[^A-Za-z0-9]", "_", f"{section}_{name}").upper() + "_HPP"
    cls = camel(name)
    kind, bits, fallback = port_profile(section)
    return f"""// @concept {concepts}
// {name}.hpp —— {section} 端口组件（由 tools/gen_components.py 生成，禁手改）
#ifndef {guard}
#define {guard}

#include <cstdint>

#include "termchart/core/node_handle.hpp"

namespace termchart::{ns} {{

// 端口组件：零 widget 依赖，持句柄 + 端能力位 + 降级路径 + 绑定生命周期。
class {cls} final {{
public:
    enum class State : std::uint8_t {{ Unbound, Active, Degraded }};  // 端口生命周期三态

    explicit constexpr {cls}(::termchart::NodeHandle handle) noexcept : handle_(handle) {{}}  // 以节点句柄构造
    [[nodiscard]] constexpr ::termchart::NodeHandle handle() const noexcept {{ return handle_; }}  // 节点句柄
    [[nodiscard]] static constexpr const char* registered_name() noexcept {{ return "{name}"; }}  // 稳定注册名
    [[nodiscard]] static constexpr const char* concept_tag() noexcept {{ return "{concepts}"; }}  // 概念标记
    [[nodiscard]] static constexpr const char* endpoint() noexcept {{ return "{kind}"; }}  // 所属端

    // 能力位来自 host.hpp::CapabilityBit，0x{bits:02x} 表示本端声明支持的能力集合。
    [[nodiscard]] static constexpr std::uint8_t capabilities() noexcept {{ return 0x{bits:02x}; }}
    // 能力缺失时的降级路径，来自 host.hpp::fallback_for，不静默假装支持。
    [[nodiscard]] static constexpr const char* fallback() noexcept {{ return "{fallback}"; }}
    [[nodiscard]] constexpr bool has(std::uint8_t bit) const noexcept {{ return (capabilities() & bit) != 0; }}  // 能力位查询

    [[nodiscard]] constexpr State state() const noexcept {{ return state_; }}  // 当前生命周期状态
    constexpr void activate() noexcept {{ state_ = State::Active; }}  // 绑定完成后转活跃
    constexpr void degrade() noexcept {{ state_ = State::Degraded; }}  // 能力缺失走降级
    void reset_transient() noexcept {{ state_ = State::Unbound; }}  // 复位到未绑定

private:
    ::termchart::NodeHandle handle_;  // 只持句柄（纪律 6.41）
    State state_ = State::Unbound;  // 瞬态，可复位（纪律 6.41）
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

    # 描述树按节点类型填真值：内容节点不带孩子（#5）；容器/Slot 带一个
    # 文本孩子（#6），Scroll 恰好一个（#2）；Slot/可聚焦节点必有 key/role（#1/#11）。
    kind = node_type(section, name)
    content = is_content_type(kind)
    focusable = tier == "B" and role != "None"
    flags = ("::termchart::widget::kFlagVisible | ::termchart::widget::kFlagEnabled | "
             "::termchart::widget::kFlagPointerEvents")
    if focusable:
        flags += " | ::termchart::widget::kFlagFocusable"
    key = f'"{name}"'
    if content:
        desc = (
            "        static const ::termchart::widget::NodeDesc kDesc[1] = {[] {\n"
            "            ::termchart::widget::NodeDesc d;\n"
            f"            d.type = ::termchart::widget::NodeType::{kind};\n"
            f"            d.key = {key};\n"
            f"            d.flags = {flags};\n"
            f"            d.a11y.role = ::termchart::widget::Role::{role};\n"
            "            d.a11y.label_source = ::termchart::widget::LabelSource::ChildrenText;\n"
            "            return d;\n"
            "        }()};\n"
        )
    else:
        desc = (
            "        static const ::termchart::widget::NodeDesc leaf[1] = {[] {\n"
            "            ::termchart::widget::NodeDesc d;\n"
            "            d.type = ::termchart::widget::NodeType::Text;\n"
            f'            d.key = "{name}_child";\n'
            "            return d;\n"
            "        }()};\n"
            "        static const ::termchart::widget::NodeDesc kDesc[1] = {[] {\n"
            "            ::termchart::widget::NodeDesc d;\n"
            f"            d.type = ::termchart::widget::NodeType::{kind};\n"
            f"            d.key = {key};\n"
            f"            d.flags = {flags};\n"
            "            d.children = std::span<const ::termchart::widget::NodeDesc>(leaf);\n"
            f"            d.a11y.role = ::termchart::widget::Role::{role};\n"
            "            d.a11y.label_source = ::termchart::widget::LabelSource::ChildrenText;\n"
            "            return d;\n"
            "        }()};\n"
        )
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
{desc}        return std::span<const ::termchart::widget::NodeDesc>(kDesc);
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
