#!/usr/bin/env python3
"""自动生成 termchart C ABI 扩展面（实验性）。

libclang 解析公开伞形头 → 为每个非模板函数/方法/构造/析构生成 C 入口。
能映射类型的生成真实调用；映射不了的返回 TC_ERR_UNSUPPORTED（显式失败）。

映射规则（"能映射"= 全部参数都落到下列类别之一）：
  * 基础类型 / 整数固定宽度类型 / char16_t·char32_t·char8_t·wchar_t
  * 枚举（统一收窄为 int32_t，调用点 static_cast 回原枚举）
  * 基础类型指针
  * const std::string & / std::string / std::string_view / std::filesystem::path（→ const char *）
  * std::span<T>（T 为基础类型）→ 指针 + 长度两参，零拷贝
其余（引用出参、类类型、模板类方法、运算符重载、std:: 容器等）一律显式 UNSUPPORTED。

生成物（禁止手改）：
  libs/capi/include/termchart_capi_generated.h
  libs/capi/src/capi_generated.cpp

用法：python tools/gen_capi.py [--check]

注意：AST 是**目标平台相关**的（同一个 size_t 在 Windows 目标的规范拼写与 Linux
不同），所以生成物要固定在一台机器上产出——当前是 Windows/MinGW + libclang
18.1.1。--check 只在这个平台上可比，跨平台 CI 只编译不比对。
"""
from __future__ import annotations

import argparse
import collections
import pathlib
import re
import sys

try:
    from clang import cindex
except ImportError:
    sys.stderr.write("需要 libclang：pip install libclang\n")
    raise

ROOT = pathlib.Path(__file__).resolve().parent.parent
HEADER = ROOT / "include/termchart/termchart_full.hpp"
if not HEADER.exists():
    HEADER = ROOT / "include/termchart/termchart.hpp"
OUT_H = ROOT / "libs/capi/include/termchart_capi_generated.h"
OUT_CPP = ROOT / "libs/capi/src/capi_generated.cpp"

WANTED = {
    cindex.CursorKind.FUNCTION_DECL: "free",
    cindex.CursorKind.CXX_METHOD: "method",
    cindex.CursorKind.CONSTRUCTOR: "ctor",
    cindex.CursorKind.DESTRUCTOR: "dtor",
}
PRIMITIVES = {
    "bool": "uint8_t", "char": "char", "signed char": "int8_t",
    "unsigned char": "uint8_t", "short": "int16_t", "unsigned short": "uint16_t",
    "int": "int32_t", "unsigned int": "uint32_t", "long": "int64_t",
    "unsigned long": "uint64_t", "long long": "int64_t",
    "unsigned long long": "uint64_t", "float": "float", "double": "double",
    "std::size_t": "size_t", "size_t": "size_t",
    "std::ptrdiff_t": "int64_t", "ptrdiff_t": "int64_t",
    "std::uint8_t": "uint8_t", "std::uint16_t": "uint16_t",
    "std::uint32_t": "uint32_t", "std::uint64_t": "uint64_t",
    "std::int8_t": "int8_t", "std::int16_t": "int16_t",
    "std::int32_t": "int32_t", "std::int64_t": "int64_t",
    "char16_t": "uint16_t", "char32_t": "uint32_t", "char8_t": "uint8_t",
    "wchar_t": "int32_t",
}
# 字符串类：可由 C 的 const char * 构造（空指针按空串处理）
STRINGY = ("std::string", "std::string_view", "std::filesystem::path")
SPAN_RE = re.compile(r"std::span\s*<\s*(.+?)\s*>\s*&?$")
# 这些类型 C 里没有对应拼写（生成的 .h 必须是纯 C），span 展开成指针后
# 在 C++ 侧也无法用 uint32_t* 构造 std::span<const char32_t>，一律判为不可映射。
NOT_IN_C = {"char16_t", "char32_t", "char8_t", "wchar_t"}


def normalize(t: str) -> str:
    t = re.sub(r"\b(const|volatile)\b", "", t)
    t = re.sub(r"\s*&\s*$", "", t)
    return re.sub(r"\s+", " ", t).strip()


def sanitize(name: str) -> str:
    return re.sub(r"[^A-Za-z0-9_]", "_", name) or "anon"


def namespace_of(node) -> str:
    parts = []
    parent = node.semantic_parent
    while parent is not None:
        try:
            is_ns = parent.kind == cindex.CursorKind.NAMESPACE
        except ValueError:
            is_ns = False
        if is_ns and parent.spelling:
            parts.insert(0, parent.spelling)
        parent = parent.semantic_parent
    return "::".join(parts) + "::" if parts else ""


def map_param(t, idx: int, ns: str, classes: set[str]) -> dict | None:
    """把一个 C++ 形参映射成 0..n 个 C 形参 + 调用点表达式。

    分类一律基于**规范类型**（get_canonical）：形参写作 `i64` 这类 typedef 时
    规范类型是 `long long`，写作 `ChartFactory` 时是 `std::function<...>`——
    直接用拼写会把两者误判成枚举。
    """
    canon = t.get_canonical()
    spelling = re.sub(r"\s+", " ", canon.spelling).strip()
    is_ref = spelling.endswith("&")
    body = spelling[:-1].strip() if is_ref else spelling
    norm = normalize(body)

    # 1) 基础类型（引用一律不映射：出参语义无法用 C 的右值表达）
    # 转换目标刻意用**固定宽度的 C 类型**而不是规范拼写：size_t 在 Linux 上规范
    # 拼写是 unsigned long、Windows 上是 unsigned long long，写进生成物会让
    # --check 在两个平台给出不同文本。
    if canon.kind != cindex.TypeKind.POINTER and norm in PRIMITIVES:
        if is_ref:
            return None
        name = f"a{idx}"
        return {"params": [(name, PRIMITIVES[norm])],
                "expr": f"static_cast<{PRIMITIVES[norm]}>({name})"}

    # 2) 字符串类：仅接受按值或 const 引用
    if norm in STRINGY:
        if is_ref and "const" not in body.split("<")[0]:
            return None
        name = f"a{idx}"
        return {"params": [(name, "const char *")],
                "expr": f'{norm}({name} ? {name} : "")'}

    # 3) std::span<基础类型>：展开为 指针 + 长度（零拷贝）
    m = SPAN_RE.match(spelling)
    if m:
        inner = m.group(1).strip()
        elem_const = "const" in inner.split("<")[0]
        elem = normalize(inner)
        if elem in PRIMITIVES and elem not in NOT_IN_C:
            ptr_t = ("const " if elem_const else "") + PRIMITIVES[elem] + " *"
            d, n = f"a{idx}_data", f"a{idx}_size"
            cpp = ("const " if elem_const else "") + elem
            return {"params": [(d, ptr_t), (n, "size_t")],
                    "expr": f"std::span<{cpp}>({d}, {n})"}

    # 4) 基础类型指针
    if canon.kind == cindex.TypeKind.POINTER and not is_ref:
        pointee = canon.get_pointee()
        pspell = re.sub(r"\s+", " ", pointee.get_canonical().spelling).strip()
        pnorm = normalize(pspell)
        if pnorm in PRIMITIVES:
            ctype = ("const " if "const" in pspell else "") + PRIMITIVES[pnorm] + " *"
            name = f"a{idx}"
            # char32_t 之类在规范类型里被折成 unsigned int，静态转换不成立，统一 reinterpret
            return {"params": [(name, ctype)],
                    "expr": f"reinterpret_cast<{body}>({name})"}
        return None

    # 5) 枚举：统一 int32_t，调用点转回原类型（规范名自带完整命名空间）
    if canon.kind in (cindex.TypeKind.ENUM, cindex.TypeKind.ELABORATED):
        if is_ref:
            return None
        name = f"a{idx}"
        return {"params": [(name, "int32_t")],
                "expr": f"static_cast<{body}>({name})"}
    return None


def class_is_abstract(decl, memo: dict) -> bool:
    """含纯虚函数（含从基类继承而未覆写）的类不能 new，构造入口必须走桩。"""
    usr = decl.get_usr()
    if usr in memo:
        return memo[usr]
    memo[usr] = True  # 递归保护
    for ch in decl.get_children():
        try:
            child_kind = ch.kind
        except ValueError:
            continue
        if child_kind == cindex.CursorKind.CXX_METHOD and ch.is_pure_virtual_method():
            memo[usr] = True
            return True
        if child_kind == cindex.CursorKind.CXX_BASE_SPECIFIER:
            base = ch.type.get_declaration()
            if base is not None and class_is_abstract(base, memo):
                memo[usr] = True
                return True
    memo[usr] = False
    return False


def collect():
    index = cindex.Index.create()
    tu = index.parse(str(HEADER), args=[
        "-std=c++20", "-ferror-limit=0", "-I" + str(ROOT / "include"),
        "-DTERMCHART_STATIC",
    ], options=cindex.TranslationUnit.PARSE_DETAILED_PROCESSING_RECORD)
    raw = []
    classes: set[str] = set()
    template_classes: set[str] = set()
    class_decls: dict[str, object] = {}
    for node in tu.cursor.walk_preorder():
        try:
            node_kind = node.kind
        except ValueError:
            # 宿主 libclang 比 pip 的 python 绑定新时，新游标种类没有映射，
            # 取 kind 会抛 ValueError。这些种类（概念、新属性等）与本任务无关，跳过。
            continue
        if node_kind == cindex.CursorKind.CLASS_TEMPLATE and node.spelling:
            template_classes.add(node.spelling)
        if node_kind in (cindex.CursorKind.CLASS_DECL,
                         cindex.CursorKind.STRUCT_DECL) and node.spelling:
            loc = node.location.file
            if loc and "termchart" in str(loc):
                classes.add(node.spelling)
                class_decls.setdefault(node.spelling, node)
        kind = WANTED.get(node_kind)
        if kind is None:
            continue
        loc = node.location.file
        if loc is None or "termchart" not in str(loc):
            continue
        if node.access_specifier in (cindex.AccessSpecifier.PRIVATE,
                                     cindex.AccessSpecifier.PROTECTED):
            continue
        owner = node.semantic_parent
        cls = owner.spelling if owner and kind != "free" else ""
        if cls:
            classes.add(cls)  # 模板类的 CLASS_DECL spelling 可能为空，从方法父节点补
        raw.append({
            "kind": kind, "name": node.spelling or "anon", "cls": cls,
            "ns": namespace_of(node),
            # 成员入口一律用父类类型的完整拼写定位（嵌套类/命名空间都不用再拼）
            "qualified": owner.type.spelling if owner and kind != "free" else "",
            "deleted": bool(node.is_deleted_method()),
            "args": [(a.spelling or "", a.type) for a in node.get_arguments()],
        })

    memo: dict = {}
    abstract_classes = {name for name, decl in class_decls.items()
                        if class_is_abstract(decl, memo)}

    # 句柄 typedef 名一律是 tc_gen_<类>_handle；成员函数若正好叫 handle()，
    # 拼出来的函数名会和 typedef 撞上（C 里函数名与类型名共用一个名字空间），
    # 直接编译错。这类入口统一加 _fn 后缀。
    handle_typedefs = {f"tc_gen_{sanitize(cls)}_handle" for cls in classes}

    seen = collections.Counter()
    items = []
    for it in raw:
        base = sanitize(it["cls"]) if it["cls"] else "auto"
        key = f"tc_gen_{base}_{sanitize(it['name'])}"
        seen[key] += 1
        if seen[key] > 1:
            key += f"_{seen[key]}"
        if key in handle_typedefs:
            key += "_fn"
        # 运算符重载（含 consteval 字面量 UDL）无法用运行时参数调用；
        # 模板类成员的限定名带实例化参数，也不猜；=delete 的入口调用即编译错。
        ok = (not it["name"].startswith("operator")
              and not it["deleted"]
              and it["cls"] not in template_classes
              and not (it["kind"] == "ctor" and it["cls"] in abstract_classes))
        params: list[tuple[str, str]] = []
        call_args: list[str] = []
        for i, (_aname, atype) in enumerate(it["args"]):
            spec = map_param(atype, i, it["ns"], classes)
            if spec is None:
                ok = False
                params.append((f"a{i}", "void *"))
                call_args.append("")
            else:
                params.extend(spec["params"])
                call_args.append(spec["expr"])
        it.update({"key": key, "params": params, "call_args": call_args, "ok": ok})
        items.append(it)
    return items, classes


def render(items, classes):
    hdr = ["/* 自动生成（tools/gen_capi.py），禁止手改。 */",
           "#ifndef TERMCHART_CAPI_GENERATED_H", "#define TERMCHART_CAPI_GENERATED_H",
           "", "#include <stdint.h>", "#include <stddef.h>",
           '#include "termchart_capi.h"', "", "#ifdef __cplusplus",
           'extern "C" {', "#endif", ""]
    for cls in sorted(classes):
        tag = sanitize(cls)
        hdr.append(f"typedef struct tc_gen_{tag}* tc_gen_{tag}_handle;")
    hdr.append("")
    src = ["/* 自动生成（tools/gen_capi.py），禁止手改。 */",
           '#include "termchart_capi_generated.h"',
           "", '#include "termchart/termchart_full.hpp"', "",
           "#include <exception>", "#include <span>", "#include <string>",
           "#include <string_view>", "#include <utility>", ""]
    stats = collections.Counter()
    for it in items:
        sig = [f"{ctype} {name}" for name, ctype in it["params"]]
        if it["kind"] == "ctor":
            sig.append(f"tc_gen_{sanitize(it['cls'])}_handle *out")
        elif it["kind"] in ("method", "dtor"):
            sig.insert(0, f"tc_gen_{sanitize(it['cls'])}_handle self")
        signature = ", ".join(sig) or "void"
        hdr.append(f"tc_status {it['key']}({signature});")
        src.append(f"tc_status {it['key']}({signature}) {{")
        args = ", ".join(it["call_args"])
        if it["ok"] and it["kind"] == "free":
            src.append("  try {")
            src.append(f"    (void){it['ns']}{it['name']}({args});")
            src.append("    return TC_OK;")
            src.append("  } catch (...) { return TC_ERR_RENDER; }")
            stats["implemented"] += 1
        elif it["ok"] and it["kind"] == "ctor":
            src.append("  try {")
            src.append(f"    auto *p = new {it['qualified']}({args});")
            src.append(f"    *out = reinterpret_cast<tc_gen_{sanitize(it['cls'])}_handle>(p);")
            src.append("    return TC_OK;")
            src.append("  } catch (...) { return TC_ERR_RENDER; }")
            stats["implemented"] += 1
        elif it["ok"] and it["kind"] == "method":
            src.append("  try {")
            src.append(f"    (void)reinterpret_cast<{it['qualified']} *>(self)->{it['name']}({args});")
            src.append("    return TC_OK;")
            src.append("  } catch (...) { return TC_ERR_RENDER; }")
            stats["implemented"] += 1
        elif it["ok"] and it["kind"] == "dtor":
            src.append("  try {")
            src.append(f"    delete reinterpret_cast<{it['qualified']} *>(self);")
            src.append("    return TC_OK;")
            src.append("  } catch (...) { return TC_ERR_RENDER; }")
            stats["implemented"] += 1
        else:
            src.append(f"  /* 无法映射：{it['ns']}{it['cls']}::{it['name']} */")
            for pname, _ctype in it["params"]:
                src.append(f"  (void){pname};")
            if it["kind"] == "ctor":
                src.append("  (void)out;")
            elif it["kind"] in ("method", "dtor"):
                src.append("  (void)self;")
            src.append("  return TC_ERR_UNSUPPORTED;")
            stats["stub"] += 1
        src.append("}")
        src.append("")
    hdr += ["", "#ifdef __cplusplus", "}", "#endif", "",
            "#endif /* TERMCHART_CAPI_GENERATED_H */", ""]
    # 未实现的类入口（ctor/method/dtor）在库里已由手写 tc_chart_* 面覆盖，
    # 这里保留桩只为让"每个声明都有入口"可枚举。
    return "\n".join(hdr), "\n".join(src), stats


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--check", action="store_true")
    args = parser.parse_args()
    items, classes = collect()
    h, cpp, stats = render(items, classes)
    total = len(items)
    print(f"functions={total} classes={len(classes)} "
          f"implemented={stats['implemented']} stub={stats['stub']}")
    if args.check:
        return 0 if (OUT_H.read_text(encoding="utf-8") == h
                     and OUT_CPP.read_text(encoding="utf-8") == cpp) else 1
    OUT_H.write_text(h, encoding="utf-8")
    OUT_CPP.write_text(cpp, encoding="utf-8")
    print(f"wrote {OUT_H.relative_to(ROOT)} ({len(h.splitlines())} lines)")
    print(f"wrote {OUT_CPP.relative_to(ROOT)} ({len(cpp.splitlines())} lines)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
