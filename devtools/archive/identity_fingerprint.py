#!/usr/bin/env python3
"""低层身份组件结构指纹：核实 236 个非 widget 组件是否真同构，输出例外清单。

用法：
    python tools/identity_fingerprint.py            # 比对工作树
    python tools/identity_fingerprint.py HEAD       # 比对 git 历史原版
输出：
    - 字段取值分布（handle 类型 / reset_transient 体 / 额外成员 / include 集合 / DAG 层）
    - 归一化类块指纹分组
    - 例外清单（与基准指纹不同的文件 + 差异字段）
"""
from __future__ import annotations

import collections
import json
import re
import subprocess
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
import component_catalog as cc  # noqa: E402

REF = sys.argv[1] if len(sys.argv) > 1 else None


def read_source(rel: str) -> str:
    if REF:
        return subprocess.run(
            ["git", "show", f"{REF}:include/termchart/{rel}.hpp"],
            capture_output=True, text=True, encoding="utf-8", check=True,
        ).stdout
    return (Path("include/termchart") / f"{rel}.hpp").read_text(encoding="utf-8")


# 归一化：把类名/命名空间/字符串字面量/数字/字符替换成占位符
def norm(text: str, cls: str, ns: str) -> str:
    t = text.replace(ns, "<NS>").replace(cls, "<Cls>")
    t = re.sub(r'"(?:[^"\\]|\\.)*"', '"<STR>"', t)
    t = re.sub(r"'(?:[^'\\]|\\.)'", "'<CHR>'", t)
    t = re.sub(r"\b\d+\b", "<NUM>", t)
    return t


def extract(text: str, cls: str, ns: str) -> dict:
    cls_m = re.search(r"class (\w+) final \{\npublic:\n(?P<members>.*?)\nprivate:\n(?P<priv>.*?)\n\};", text, re.S)
    if not cls_m:
        return {"parse": False}
    members = cls_m.group("members")
    priv = cls_m.group("priv").strip()
    d = {"parse": True}
    d["class_name"] = cls
    d["namespace"] = ns
    d["layer"] = "/".join(ns.split("::")[2:]) if len(ns.split("::")) > 2 else ns
    d["members_count"] = len(re.findall(r"^\s{4}\S", members, re.M))
    d["members_norm"] = norm(members, cls, ns)
    d["priv_norm"] = norm(priv, cls, ns)
    # 6 个函数签名提取
    d["has_ctor"] = bool(re.search(r"explicit constexpr \w+\(::termchart::NodeHandle \w+\) noexcept : handle_\(\w+\) \{\}", members))
    d["handle_ret"] = (re.search(r"\[\[nodiscard\]\] constexpr ([\w:]+) handle\(\) const noexcept \{ return handle_; \}", members) or [None, None])[1]
    d["reset_body"] = (re.search(r"void reset_transient\(\) noexcept \{\s*(.*?)\s*\}", members, re.S) or [None, None])[1]
    d["registered_name"] = (re.search(r'registered_name\(\) noexcept \{ return ("[^"]*"); \}', members) or [None, None])[1]
    d["concept_tag"] = (re.search(r'concept_tag\(\) noexcept \{ return ("[^"]*"); \}', members) or [None, None])[1]
    d["tier"] = (re.search(r"tier\(\) noexcept \{ return ('[^']*'); \}", members) or [None, None])[1]
    d["role"] = (re.search(r'role\(\) noexcept \{ return ("[^"]*"); \}', members) or [None, None])[1]
    # 额外能力探测
    d["has_extra_member"] = not re.fullmatch(r"::termchart::NodeHandle handle_;", priv)
    d["priv"] = priv
    d["has_build"] = bool(re.search(r"\bbuild\s*\(", text))
    d["has_desc"] = bool(re.search(r"\bdesc\b|\bdescribe\b", text))
    d["has_static_table"] = bool(re.search(r"static\s+const\s+\w+\s+\w+\[", text))
    d["includes"] = tuple(sorted(re.findall(r"#include ([^\n]+)", text)))
    d["concept_comment"] = (re.search(r"// @concept ([^\n]+)", text) or [None, None])[1]
    return d


def main() -> int:
    rem = [r for r in cc.remaining() if not r[1].startswith("widget/")]
    print(f"身份组件总数: {len(rem)}")
    rows = []
    for section, rel, concept, tier, role in rem:
        text = read_source(rel)
        ns_m = re.search(r"namespace ([\w:]+) \{", text)
        cls_m = re.search(r"class (\w+) final", text)
        ns = ns_m.group(1) if ns_m else "?"
        cls = cls_m.group(1) if cls_m else "?"
        d = extract(text, cls, ns)
        d["rel"] = rel
        d["expected"] = {"concept": concept, "tier": tier, "role": role}
        rows.append(d)

    bad = [r for r in rows if not r.get("parse")]
    print(f"解析失败: {len(bad)}", [r["rel"] for r in bad][:10])

    # 字段分布
    for field in ("handle_ret", "reset_body", "members_count", "has_extra_member", "has_build", "has_desc", "has_static_table"):
        c = collections.Counter(str(r.get(field)) for r in rows)
        print(f"{field}: {dict(c)}")
    c = collections.Counter(str(len(r["includes"])) for r in rows)
    print("include 数量分布:", dict(c))

    # 归一化类块分组
    groups = collections.Counter(r["members_norm"] for r in rows if r.get("parse"))
    print(f"归一化类块指纹组数: {len(groups)}")
    base_tpl = groups.most_common(1)[0][0] if groups else None
    print("主指纹组文件数:", groups.most_common(1)[0][1] if groups else 0)

    exceptions = [r for r in rows if r.get("parse") and r["members_norm"] != base_tpl]
    print(f"\n例外清单（与原版主模板不同）: {len(exceptions)}")
    for r in exceptions[:30]:
        print("  ", r["rel"], "ns=", r["namespace"], "members=", r["members_count"])

    # 身份自洽性：文件内 concept_tag 与 @concept 是否一致（可多值）
    tag_mismatch = []
    for r in rows:
        if not r.get("parse"):
            continue
        comment = set((r["concept_comment"] or "").split())
        ctag = (r["concept_tag"] or '""').strip('"')
        if ctag and ctag not in comment:
            tag_mismatch.append((r["rel"], r["concept_comment"], r["concept_tag"]))
    print(f"\nconcept_tag 与 @concept 不一致: {len(tag_mismatch)}")
    for x in tag_mismatch[:10]:
        print("  ", x)

    # 期望身份与实际返回是否一致
    mismatch = []
    for r in rows:
        if not r.get("parse"):
            continue
        exp = r["expected"]
        gotten = {"concept": (r["concept_tag"] or '""').strip('"'), "tier": (r["tier"] or "''").strip("'"), "role": (r["role"] or '""').strip('"')}
        for k, v in gotten.items():
            if v and k in exp and v not in str(exp.get(k, "")).split():
                mismatch.append((r["rel"], k, exp[k], v))
    print(f"期望身份与实际返回不一致: {len(mismatch)}")
    for x in mismatch[:10]:
        print("  ", x)

    return 0


if __name__ == "__main__":
    raise SystemExit(main())
