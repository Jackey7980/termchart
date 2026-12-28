#!/usr/bin/env python3
"""component_catalog.py —— 组件目录的唯一真源（只读数据）

数据来自：
  * devtools/catalog/*.json  —— 原始登记名（施工表）
  * devtools/component_plan.json —— 位置审查后的处置决策（删/搬/改名/降级/留）

本模块只提供数据与查询，不生成任何文件。gen_components.py（验证器）与
gen_contract_cards.py（契约卡）都从这里读，避免两份名单分叉。
"""
from __future__ import annotations

import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
CATALOG = ROOT / "devtools" / "catalog"
INCLUDE = ROOT / "include" / "termchart"
PLAN_PATH = ROOT / "devtools" / "component_plan.json"

# 节 → (原目录, 概念标记, 默认 tier, 默认 role)
GROUPS = {
    "S11.1": ("widget/core", "C-01 C-03 C-12", "A", "Generic"),
    "S11.2": ("widget/layout", "C-09", "A", "Generic"),
    "S11.3": ("widget/state", "C-02", "A", "Generic"),
    "S11.4": ("widget/binding", "C-02 C-07", "A", "Generic"),
    "S11.5": ("widget/text", "C-10 C-11", "B", "TextBox"),
    "S11.6": ("widget/theme", "C-06 C-09", "A", "Generic"),
    "S11.7": ("widget/a11y", "C-12", "A", "Generic"),
    "S11.8": ("widget/form", "C-01 C-02 C-12", "B", "Button"),
    "S11.9": ("widget/overlay", "C-03 C-12", "A", "Generic"),
    "S11.10": ("widget/data", "C-01 C-11", "A", "Generic"),
    "S11.11": ("widget/media", "C-11", "C", "Generic"),
    "S11.12": ("widget/canvas", "C-11", "C", "Generic"),
    "S11.13": ("widget/input", "C-03 C-07", "B", "TextBox"),
    "S11.14": ("widget/devtools", "C-12", "A", "Generic"),
    "S12.1": ("app/runtime", "C-07", "A", "Generic"),
    "S12.2": ("app/command", "C-07", "A", "Generic"),
    "S12.3": ("app/doc", "C-11", "A", "Generic"),
    "S12.4": ("app/window", "C-03 C-12", "A", "Generic"),
    "S12.5": ("app/i18n", "C-11 C-12", "A", "Generic"),
    "S12.6": ("app/diag", "C-12", "A", "Generic"),
    "S12.7": ("app/config", "C-02", "A", "Generic"),
    "S12.8": ("app/test", "C-12", "A", "Generic"),
    "S12.9": ("app/security", "C-08", "A", "Generic"),
    "S12.10": ("app/session", "C-02 C-11", "A", "Generic"),
    "S12.11": ("app/telemetry", "C-12", "A", "Generic"),
    "S13.1": ("backend/host", "C-08", "A", "Generic"),
    "S13.2": ("backend/adapter/ansi", "C-08 C-09", "C", "Generic"),
    "S13.3": ("backend/adapter/tk", "C-08 C-09", "C", "Generic"),
    "S13.4": ("backend/adapter/web", "C-08 C-09", "C", "Generic"),
    "S13.5": ("backend/adapter/png", "C-08 C-11", "C", "Generic"),
    "S13.6": ("backend/adapter/headless", "C-08", "A", "Generic"),
    "S13.7": ("backend/adapter/ansi", "C-08 C-09", "C", "Generic"),
    "S13.8": ("backend/web", "C-08", "A", "Generic"),
    "S14.1": ("plugin", "C-07", "A", "Generic"),
    "S14.2": ("util/polymorph", "C-07", "A", "Generic"),
}

FILLED_MARK = "手工填实"


def plan() -> dict:
    return json.loads(PLAN_PATH.read_text(encoding="utf-8"))


def relocated(old_rel: str, p: dict) -> str:
    """给定一个原相对路径（相对 include/termchart，无 .hpp），返回处置后的路径。"""
    deleted = {(d + "/" + n) for d, ns in p["delete"].items() for n in ns}
    demoted = {(d + "/" + n) for d, ns in p["demote"].items() for n in ns}
    if old_rel in deleted or old_rel in demoted:
        return ""
    if old_rel in p["rename"]:
        return p["rename"][old_rel]
    for key, names in p["move"].items():
        old, new = key.split(">")
        if old_rel in {old + "/" + n for n in names}:
            return new + "/" + old_rel.rsplit("/", 1)[-1]
    for d, names in p["demote"].items():
        if old_rel in {d + "/" + n for n in names}:
            return ""  # 降级为普通类，不再是组件
    return old_rel


def remaining() -> list[tuple[str, str, str, str, str]]:
    """返回该留下的真组件：(节, 新相对路径, 概念, tier, role)。"""
    p = plan()
    out: list[tuple[str, str, str, str, str]] = []
    for section in sorted(GROUPS):
        catalog = CATALOG / f"{section}.json"
        if not catalog.is_file():
            continue
        subdir, concepts, tier, role = GROUPS[section]
        for name in json.loads(catalog.read_text(encoding="utf-8"))["names"]:
            if name in {"component", "element"}:
                continue
            old_rel = f"{subdir}/{name}"
            new_rel = relocated(old_rel, p)
            if not new_rel:
                continue
            # 手写头（由生成器保留的既有真源）不进组件清单。
            path = INCLUDE / f"{new_rel}.hpp"
            if path.is_file():
                text = path.read_text(encoding="utf-8", errors="replace")
                if ("手工填实" not in text[:400] and "行为层" not in text[:400]
                        and "TERMCHART_WIDGET_COMPONENT" not in text
                        and "ComponentIdentity<" not in text):
                    continue
            out.append((section, new_rel, concepts, tier, role))
    return out


WIDGET_MACRO = "TERMCHART_WIDGET_COMPONENT("
IDENTITY_BASE = "ComponentIdentity<"
HANDLE_BASE = "NodeHandleHolder<"


def component_kind(rel: str) -> str:
    """按落盘头形态分类：widget（行为组件）/ identity（低层身份组件）/ manual / unknown。"""
    text = (INCLUDE / f"{rel}.hpp").read_text(encoding="utf-8")
    if WIDGET_MACRO in text:
        return "widget"
    if IDENTITY_BASE in text and HANDLE_BASE in text:
        return "identity"
    if "registered_name()" in text:
        return "manual"
    return "unknown"


def read_identity(rel: str) -> dict[str, str]:
    """从落盘头反读身份字段（name / concept / tier / role），不另立第二份身份表。

    兼容三类形态：widget 行为宏、低层身份组件（显式类 + 双 CRTP 底座）、手写函数
    （历史遗留）。读不出时返回空字段，由调用方 fail-loud。
    """
    text = (INCLUDE / f"{rel}.hpp").read_text(encoding="utf-8")
    if WIDGET_MACRO in text:
        m = re.search(
            r'TERMCHART_WIDGET_COMPONENT\(\s*\w+\s*,\s*"([^"]+)"\s*,\s*(\w+)\s*,'
            r"\s*(\w+)\s*,\s*'(\w)'", text)
        if m:
            cm = re.search(r"// @concept ([^\n]+)", text)
            concept = " ".join(cm.group(1).split()) if cm else ""
            return {"kind": "widget", "name": m.group(1), "concept": concept,
                    "tier": m.group(4), "role": m.group(2)}
    if IDENTITY_BASE in text and HANDLE_BASE in text:
        name = re.search(r'static constexpr const char\* kName = "([^"]+)";', text)
        concept = re.search(r'static constexpr const char\* kConcept = "([^"]*)";', text)
        tier = re.search(r"static constexpr char kTier = '(\w)';", text)
        role = re.search(r'static constexpr const char\* kRole = "([^"]*)";', text)
        if not (name and concept and tier and role):
            return {"kind": "unknown", "name": "", "concept": "", "tier": "", "role": ""}
        return {"kind": "identity", "name": name.group(1), "concept": concept.group(1),
                "tier": tier.group(1), "role": role.group(1)}
    name = re.search(r'registered_name\(\)[^{]*\{\s*return "([^"]+)"', text)
    concept = re.search(r'concept_tag\(\)[^{]*\{\s*return "([^"]*)"', text)
    tier = re.search(r"tier\(\)[^{]*\{\s*return '(\w)'", text)
    role = re.search(r'role\(\)[^{]*\{\s*return "([^"]*)"', text)
    return {
        "kind": "manual" if name else "unknown",
        "name": name.group(1) if name else "",
        "concept": concept.group(1) if concept else "",
        "tier": tier.group(1) if tier else "",
        "role": role.group(1) if role else "",
    }
