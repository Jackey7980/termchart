#!/usr/bin/env python3
"""低层身份组件收敛回归（身份底座与句柄/瞬态底座分离）。

守住五件事：
1. 口径闭合：445 填实组件 = 209 行为组件（widget 宏）+ 236 身份组件（显式类 + 双 CRTP 底座），无漏账；
2. 身份不丢：每个组件从落盘头仍能反读 registered_name / concept_tag / tier / role，
   限定名（命名空间::登记名）全局唯一、登记名与文件名一致，裸名只允许既有跨层端口别名，
   概念标签格式为 C-NN；
3. 去重到位：身份组件头是显式 class（不写成声明宏，保住 API 索引/Doxygen 可见性），
   只声明身份常量与构造转发，六个重复函数不再手写，句柄仍经 NodeHandle（64 位代际）不降级；
4. 护栏：组件带可变成员时必须自带 reset_transient 真清理，不许被默认空实现吞掉；
   共享底座放 core 最底层，零 widget 依赖、零虚函数；
5. 可见性：445 个组件类名都出现在 docs/reference/api.md（宏藏声明会让类整体消失）。
"""
from __future__ import annotations

import re
import sys
import unittest
from collections import Counter
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))

import component_catalog as cc  # noqa: E402

TOTAL, WIDGET_N, IDENTITY_N = 445, 209, 236
WIDGET_MACRO = "TERMCHART_WIDGET_COMPONENT("
REPEATED_FUNCS = ("handle()", "registered_name()", "concept_tag()", "tier()", "role()", "reset_transient()")

# 既有跨层端口组件的裸名重复（改造前即如此：各后端/宿主提供同名端口，命名空间不同、
# C++ 类名不冲突，库内无按全局名查表的注册表）。只允许这三组、且数量必须吻合，
# 新增任何裸名重复都会 fail-loud。
PORT_ALIASES = {
    "surface": {"backend/host/surface", "backend/adapter/ansi/surface",
                "backend/adapter/tk/surface", "backend/adapter/web/surface",
                "backend/adapter/png/surface", "backend/adapter/headless/surface"},
    "measure": {"layout/core/measure", "backend/adapter/web/measure"},
    "window": {"app/window/window", "backend/adapter/tk/window"},
}


def _namespace(rel: str) -> str:
    text = (cc.INCLUDE / f"{rel}.hpp").read_text(encoding="utf-8")
    m = re.search(r"^\s*namespace\s+([\w:]+)\s*\{", text, re.M)
    return m.group(1) if m else ""


def _strip_comments(text: str) -> str:
    return "\n".join(line for line in text.splitlines() if not line.lstrip().startswith("//"))


def _identity_components() -> list[tuple]:
    return [r for r in cc.remaining() if cc.component_kind(r[1]) == "identity"]


class IdentityComponentsTest(unittest.TestCase):
    def test_01_caliber_topology(self) -> None:
        comps = cc.remaining()
        kinds = Counter(cc.component_kind(rel) for _s, rel, *_ in comps)
        self.assertEqual(len(comps), TOTAL)
        self.assertEqual(kinds.get("widget", 0), WIDGET_N)
        self.assertEqual(kinds.get("identity", 0), IDENTITY_N)
        self.assertNotIn("unknown", kinds, f"无法分类的组件：{kinds}")
        self.assertEqual(sum(kinds.values()), TOTAL, "口径未闭合，有组件漏账")

    def test_02_identity_preserved_and_unique(self) -> None:
        seen: dict[str, str] = {}
        bare: dict[str, set[str]] = {}
        for _s, rel, *_ in cc.remaining():
            ident = cc.read_identity(rel)
            self.assertTrue(ident["name"], f"身份反读丢失：{rel}")
            self.assertEqual(ident["name"], rel.rsplit("/", 1)[-1],
                             f"注册名与文件名不一致：{rel} -> {ident['name']}")
            ns = _namespace(rel)
            self.assertTrue(ns, f"命名空间反读丢失：{rel}")
            qualified = f"{ns}::{ident['name']}"
            self.assertNotIn(qualified, seen,
                             f"限定名重复：{qualified} @ {rel} vs {seen.get(qualified)}")
            seen[qualified] = rel
            bare.setdefault(ident["name"], set()).add(rel)
            self.assertTrue(ident["concept"], f"概念标签丢失：{rel}")
            for token in ident["concept"].split():
                self.assertRegex(token, r"^C-\d{2}$", f"概念标签非法：{rel} -> {token}")
            self.assertIn(ident["tier"], ("A", "B", "C"), f"tier 非法：{rel}")
            self.assertTrue(ident["role"], f"role 丢失：{rel}")
        duplicates = {n: rels for n, rels in bare.items() if len(rels) > 1}
        self.assertEqual(set(duplicates), set(PORT_ALIASES),
                         f"出现未登记的裸名重复：{sorted(set(duplicates) - set(PORT_ALIASES))}")
        for name, rels in duplicates.items():
            self.assertEqual(rels, PORT_ALIASES[name],
                             f"裸名别名组成员发生变化：{name} -> {sorted(rels)}")

    def test_03_identity_headers_are_explicit_classes(self) -> None:
        for _s, rel, *_ in _identity_components():
            path = cc.INCLUDE / f"{rel}.hpp"
            code = _strip_comments(path.read_text(encoding="utf-8"))
            cls_match = re.search(r"^class\s+(\w+)\s+final\b", code, re.M)
            self.assertIsNotNone(cls_match, f"{rel} 身份组件必须是显式 final 类")
            cls = cls_match.group(1)
            self.assertIn(f"public ::termchart::core::ComponentIdentity<{cls}>", code,
                          f"{rel} 未继承身份底座")
            self.assertIn(f"public ::termchart::core::NodeHandleHolder<{cls}>", code,
                          f"{rel} 未继承句柄底座")
            for field in ("kName", "kConcept", "kTier", "kRole"):
                self.assertRegex(code, rf"static constexpr[^\n]*\b{field}\b",
                                 f"{rel} 缺少身份常量 {field}")
            self.assertNotIn("TERMCHART_IDENTITY_COMPONENT", code,
                             f"{rel} 又用回声明宏（会从 API 索引消失）")
            for fn in REPEATED_FUNCS:
                self.assertNotIn(fn, code, f"{rel} 仍手写重复函数 {fn}")
            includes = re.findall(r"#include\s+([^\n]+)", code)
            self.assertEqual(
                includes,
                ['"termchart/core/component_identity.hpp"',
                 '"termchart/core/node_handle_holder.hpp"'],
                f"{rel} 头文件依赖不干净：{includes}")
            self.assertIsNone(re.search(r"\bvirtual\s", code), f"{rel} 出现虚函数")
            self.assertNotIn("widget/", code, f"{rel} 反向依赖 widget 层")

    def test_04_stateful_component_must_not_swallow_reset(self) -> None:
        for _s, rel, *_ in _identity_components():
            code = _strip_comments((cc.INCLUDE / f"{rel}.hpp").read_text(encoding="utf-8"))
            has_member = re.search(r"\b(?:private|protected)\s*:", code) is not None
            if has_member:
                self.assertRegex(code, r"void\s+reset_transient\s*\(",
                                 f"{rel} 新增了状态成员，必须自行声明 reset_transient 真清理")

    def test_05_bases_live_in_core_only(self) -> None:
        core = cc.INCLUDE / "core"
        self.assertFalse((core / "identity_component.hpp").exists(), "旧单底座未删")
        for name in ("component_identity.hpp", "node_handle_holder.hpp"):
            path = core / name
            self.assertTrue(path.is_file(), f"缺少底座：{name}")
            code = _strip_comments(path.read_text(encoding="utf-8"))
            self.assertNotIn("widget/", code, f"{name} 反向依赖 widget 层")
            self.assertIsNone(re.search(r"\bvirtual\s", code), f"{name} 出现虚函数")
        ident = _strip_comments((core / "component_identity.hpp").read_text(encoding="utf-8"))
        holder = _strip_comments((core / "node_handle_holder.hpp").read_text(encoding="utf-8"))
        # 身份底座纯静态、零状态；句柄/瞬态另立底座
        self.assertIsNone(re.search(r"\bhandle_\b", ident), "身份底座不得持状态")
        self.assertIsNone(re.search(r"\breset_transient\b", ident), "身份底座不得混入瞬态复位")
        self.assertNotIn("TERMCHART_IDENTITY_COMPONENT", ident, "身份底座不得再引入声明宏")
        self.assertIn("::termchart::NodeHandle handle_", holder)
        self.assertRegex(holder, r"NodeHandle\s+handle\(\)\s+const\s+noexcept")
        self.assertRegex(holder, r"void\s+reset_transient\(\)\s+noexcept\s*\{\s*\}")

    def test_06_handle_is_generation_handle(self) -> None:
        code = (cc.INCLUDE / "core" / "node_handle.hpp").read_text(encoding="utf-8")
        self.assertRegex(code, r"std::uint32_t\s+index")
        self.assertRegex(code, r"std::uint32_t\s+version")
        self.assertIn("raw()", code)
        self.assertIn("from_raw(", code)

    def test_07_widget_headers_use_widget_macro(self) -> None:
        for _s, rel, *_ in cc.remaining():
            if cc.component_kind(rel) != "widget":
                continue
            code = _strip_comments((cc.INCLUDE / f"{rel}.hpp").read_text(encoding="utf-8"))
            self.assertIn(WIDGET_MACRO, code, f"{rel} 行为组件未走 widget 宏")

    def test_08_api_docs_list_all_component_classes(self) -> None:
        api = (ROOT / "docs" / "reference" / "api.md").read_text(encoding="utf-8")
        missing = []
        for _s, rel, *_ in cc.remaining():
            code = _strip_comments((cc.INCLUDE / f"{rel}.hpp").read_text(encoding="utf-8"))
            m = re.search(r"^class\s+(\w+)\s+final\b", code, re.M)
            if m is None:
                m = re.search(r"TERMCHART_WIDGET_COMPONENT\(\s*(\w+)\s*,", code)
            if m is None or f"class {m.group(1)} final" not in api:
                missing.append(f"{rel} -> {m.group(1) if m else '?'}")
        self.assertFalse(missing, f"组件类名从 api.md 消失：{missing[:8]}（共 {len(missing)} 个）")


if __name__ == "__main__":
    unittest.main()
