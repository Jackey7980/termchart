#!/usr/bin/env python3
"""从生成好的 C ABI 头派生三种语言桥的绑定（单一真源，禁止手改产物）。

输入：libs/capi/include/termchart_capi_generated.h（由 tools/gen_capi.py 产出）
输出：
  bindings/python/termchart_capi/_capi_generated.py   ctypes 原型（3018 个）
  bindings/rust/termchart-sys/src/generated.rs        extern "C" 声明
  bindings/java/Generated.java                        3018 个 native 方法
  bindings/java/src/termchart_generated_jni.cpp       JNI 转发实现

为什么不在每个桥里各写一遍：那正是"每个桥自己手写一遍"——1462 个桩会漏、
会漂移、会各写各的错误码语义。三桥统一从同一个 C 头派生，C ABI 是唯一真源，
新增声明只需重跑 gen_capi.py + gen_bindings.py，三个桥同时补齐。

注意：不解析手写面 termchart_capi.h（已由 gen_python_capi.py / 手写 sys 层 /
Termchart.java 各自覆盖）。本脚本只负责全覆盖生成面 tc_gen_*，它天然包含手
写面之外的全部公开声明。

用法：python tools/gen_bindings.py [--check]
"""
from __future__ import annotations

import argparse
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
HEADER = ROOT / "libs/capi/include/termchart_capi_generated.h"
OUTS = [
    ROOT / "bindings/python/termchart_capi/_capi_generated.py",
    ROOT / "bindings/rust/termchart-sys/src/generated.rs",
    ROOT / "bindings/java/Generated.java",
    ROOT / "bindings/java/src/termchart_generated_jni.cpp",
]

PY_SCALAR = {
    "uint8_t": "ctypes.c_uint8", "int8_t": "ctypes.c_int8",
    "uint16_t": "ctypes.c_uint16", "int16_t": "ctypes.c_int16",
    "uint32_t": "ctypes.c_uint32", "int32_t": "ctypes.c_int32",
    "uint64_t": "ctypes.c_uint64", "int64_t": "ctypes.c_int64",
    "size_t": "ctypes.c_size_t", "float": "ctypes.c_float",
    "double": "ctypes.c_double", "char": "ctypes.c_char",
    "bool": "ctypes.c_uint8", "int": "ctypes.c_int",
    "unsigned int": "ctypes.c_uint", "long": "ctypes.c_long",
    "unsigned long": "ctypes.c_ulong", "long long": "ctypes.c_longlong",
    "unsigned long long": "ctypes.c_ulonglong",
}
RS_SCALAR = {
    "uint8_t": "u8", "int8_t": "i8", "uint16_t": "u16", "int16_t": "i16",
    "uint32_t": "u32", "int32_t": "i32", "uint64_t": "u64", "int64_t": "i64",
    "size_t": "usize", "float": "f32", "double": "f64", "char": "c_char",
    "bool": "u8", "int": "c_int", "unsigned int": "u32",
    "long": "i64", "unsigned long": "u64",
    "long long": "i64", "unsigned long long": "u64",
}
# Java 侧：句柄/指针用 long 传地址，定宽整数按宽度收窄/扩宽，const char* 用 String。
JAVA_KIND = {
    "uint8_t": "int", "int8_t": "int", "uint16_t": "int", "int16_t": "int",
    "uint32_t": "int", "int32_t": "int", "float": "float", "double": "double",
    "char": "int", "bool": "int", "int": "int", "unsigned int": "int",
    "uint64_t": "long", "int64_t": "long", "size_t": "long",
    "long": "long", "unsigned long": "long",
    "long long": "long", "unsigned long long": "long",
}
JNI_CAST = {
    "uint8_t": "uint8_t", "int8_t": "int8_t", "uint16_t": "uint16_t",
    "int16_t": "int16_t", "uint32_t": "uint32_t", "int32_t": "int32_t",
    "uint64_t": "uint64_t", "int64_t": "int64_t", "size_t": "size_t",
    "float": "float", "double": "double", "char": "char", "bool": "bool",
    "int": "int", "unsigned int": "unsigned int", "long": "long",
    "unsigned long": "unsigned long", "long long": "long long",
    "unsigned long long": "unsigned long long",
}


def parse_header(text: str) -> list[tuple[str, list[tuple[str, str]]]]:
    out: list[tuple[str, list[tuple[str, str]]]] = []
    for m in re.finditer(r"^tc_status\s+(tc_gen_\w+)\s*\(([^;]*)\);", text, re.M):
        name = m.group(1)
        raw = m.group(2).strip()
        params: list[tuple[str, str]] = []
        if raw and raw != "void":
            for i, part in enumerate(raw.split(",")):
                # "*out" 这种写法要先在 * 两侧插入空格，否则参数名会被当成
                # 类型的一部分（tc_gen_X_handle*out），JNI 强转就全错。
                part = re.sub(r"\s*\*\s*", " * ", re.sub(r"\s+", " ", part.strip()))
                pm = re.match(r"^(.*?)\s+([A-Za-z_]\w*)$", part)
                typ = pm.group(1).strip() if pm else part
                pname = pm.group(2) if pm else f"p{i}"
                typ = re.sub(r"\s*\*\s*", "*", typ)
                params.append((typ, pname))
        out.append((name, params))
    return out


def split_ptr(typ: str) -> tuple[str, bool]:
    return (typ[:-1], True) if typ.endswith("*") else (typ, False)


def is_handle(typ: str) -> bool:
    return typ.startswith("tc_gen_") and typ.endswith("_handle")


def py_type(typ: str) -> str:
    base, ptr = split_ptr(typ)
    if ptr:
        if base == "const char":
            return "ctypes.c_char_p"
        if base == "char":
            return "ctypes.c_char_p"
        if is_handle(base) or base == "void":
            return "ctypes.c_void_p"
        if base in PY_SCALAR:
            return f"ctypes.POINTER({PY_SCALAR[base]})"
        return "ctypes.c_void_p"
    if is_handle(base):
        return "ctypes.c_void_p"
    return PY_SCALAR.get(base, "ctypes.c_void_p")


def rs_type(typ: str) -> str:
    base, ptr = split_ptr(typ)
    if ptr:
        if base == "const char":
            return "*const c_char"
        if base == "char":
            return "*mut c_char"
        if is_handle(base) or base == "void":
            return "*mut c_void"
        if base in RS_SCALAR:
            return f"*const {RS_SCALAR[base]}"
        return "*mut c_void"
    if is_handle(base):
        return "*mut c_void"
    return RS_SCALAR.get(base, "*mut c_void")


def java_type(typ: str) -> str:
    base, ptr = split_ptr(typ)
    if ptr:
        return "String" if base == "const char" else "long"
    return JAVA_KIND.get(base, "long")


def jni_cast(typ: str, pname: str, tmp: str) -> str:
    base, ptr = split_ptr(typ)
    if ptr:
        if base == "const char":
            return tmp
        if is_handle(base):
            return f"({base}*)(uintptr_t){pname}"
        if base == "void":
            return f"(void*)(uintptr_t){pname}"
        return f"({'const ' if base.startswith('const ') else ''}{JNI_CAST.get(base[6:] if base.startswith('const ') else base, 'void')}*)(uintptr_t){pname}"
    if is_handle(base):
        # handle 本身就是指针值（typedef struct X* X_handle），不是指针的指针。
        return f"({base})(uintptr_t){pname}"
    return f"({JNI_CAST.get(base, 'uint64_t')}){pname}"


def jni_type(typ: str) -> str:
    jt = java_type(typ)
    return {
        "String": "jstring", "int": "jint", "long": "jlong",
        "float": "jfloat", "double": "jdouble",
    }[jt]


RS_KEYWORDS = {
    "self", "Self", "type", "match", "fn", "let", "ref", "in", "where", "mut",
    "move", "box", "as", "break", "const", "continue", "crate", "else", "enum",
    "extern", "false", "for", "if", "impl", "loop", "mod", "pub", "return",
    "static", "struct", "super", "trait", "true", "unsafe", "use", "while",
    "async", "await", "dyn", "try", "union", "abstract", "become", "do",
    "final", "macro", "override", "priv", "typeof", "unsized", "virtual", "yield",
}
JAVA_KEYWORDS = {
    "abstract", "assert", "boolean", "break", "byte", "case", "catch", "char",
    "class", "const", "continue", "default", "do", "double", "else", "enum",
    "extends", "final", "finally", "float", "for", "goto", "if", "implements",
    "import", "instanceof", "int", "interface", "long", "native", "new", "package",
    "private", "protected", "public", "return", "short", "static", "strictfp",
    "super", "switch", "synchronized", "this", "throw", "throws", "transient",
    "try", "void", "volatile", "while", "true", "false", "null",
}


def rs_name(name: str) -> str:
    return name + "_" if name in RS_KEYWORDS else name


def java_name(name: str) -> str:
    return name + "_" if name in JAVA_KEYWORDS else name


def jni_mangle(name: str) -> str:
    return "Java_termchart_Generated_" + name.replace("_", "_1")


def emit_python(items) -> str:
    lines = [
        '"""Generated by tools/gen_bindings.py -- do not edit."""',
        "from __future__ import annotations",
        "import ctypes",
        "",
        "# 全覆盖生成面：签名与 libs/capi/include/termchart_capi_generated.h 一一对应。",
        "_SIGNATURES = (",
    ]
    for name, params in items:
        args = ", ".join(py_type(t) for t, _ in params)
        if len(params) == 1:
            args += ","  # 单元素括号不是 tuple，ctypes 会拒绝
        lines.append(f'    ("{name}", ({args}), ctypes.c_int),')
    lines += [
        ")",
        "",
        "__all__ = tuple(n for n, _, _ in _SIGNATURES)",
        "",
        "",
        "def bind(lib):",
        '    """把全部 tc_gen_* 入口绑到已加载的 termchart_capi 库上。"""',
        "    for name, argtypes, restype in _SIGNATURES:",
        "        f = getattr(lib, name)",
        "        f.argtypes = argtypes",
        "        f.restype = restype",
        "        globals()[name] = f",
        "",
    ]
    return "\n".join(lines)


def emit_rust(items) -> str:
    lines = [
        "// Generated by tools/gen_bindings.py -- do not edit.",
        "// 全覆盖生成面 tc_gen_*：与 termchart_capi_generated.h 一一对应。",
        "// 桩函数返回 TC_ERR_UNSUPPORTED，不静默降级。",
        "// include! 到 termchart-sys/src/lib.rs，复用其 tc_status / c_char / c_void 导入。",
        "",
        "extern \"C\" {",
    ]
    for name, params in items:
        args = ", ".join(f"{rs_name(pn)}: {rs_type(t)}" for t, pn in params)
        lines.append(f"    pub fn {name}({args}) -> tc_status;")
    lines += ["}", ""]
    return "\n".join(lines)


def emit_java(items) -> str:
    lines = [
        "package termchart;",
        "",
        "/** Generated by tools/gen_bindings.py -- do not edit. */",
        "/**",
        " * 全覆盖 C 入口面 tc_gen_*（由 C ABI 头自动派生）。",
        " * 返回 0 = TC_OK，7 = TC_ERR_UNSUPPORTED（该声明无法用 C ABI 表达）。",
        " */",
        "public final class Generated {",
        "    private Generated() {}",
        "",
    ]
    for name, params in items:
        args = ", ".join(f"{java_type(t)} {java_name(pn)}" for t, pn in params)
        lines.append(f"    public static native int {name}({args});")
    lines += ["}", ""]
    return "\n".join(lines)


def emit_jni(items) -> str:
    lines = [
        "// Generated by tools/gen_bindings.py -- do not edit.",
        '// 全覆盖生成面 tc_gen_* 的 JNI 转发：jlong 承载指针，String 承载 const char*。',
        "#include <jni.h>",
        "",
        "#include <cstdint>",
        "",
        '#include "termchart_capi_generated.h"',
        "",
        "extern \"C\" {",
    ]
    for name, params in items:
        params = [(t, java_name(pn)) for t, pn in params]
        jargs = ", ".join(
            ["JNIEnv* env", "jclass"] +
            [f"{jni_type(t)} {pn}" for t, pn in params]
        )
        lines.append(f"JNIEXPORT jint JNICALL {jni_mangle(name)}({jargs}) {{")
        tmps: list[tuple[str, str]] = []
        cargs = []
        for t, pn in params:
            base, ptr = split_ptr(t)
            if ptr and base == "const char":
                tmp = f"_{pn}_chars"
                lines.append(f"    const char* {tmp} = env->GetStringUTFChars({pn}, nullptr);")
                lines.append(f"    if ({tmp} == nullptr) return 7; /* TC_ERR_NOMEM */")
                tmps.append((pn, tmp))
                cargs.append(tmp)
            else:
                cargs.append(jni_cast(t, pn, ""))
        call = f"tc_gen_{name[7:]}({', '.join(cargs)})" if name.startswith("tc_gen_") else f"{name}({', '.join(cargs)})"
        lines.append(f"    jint _r = (jint){call};")
        for pn, tmp in reversed(tmps):
            lines.append(f"    env->ReleaseStringUTFChars({pn}, {tmp});")
        lines.append("    return _r;")
        lines.append("}")
        lines.append("")
    lines += ["}  // extern \"C\"", ""]
    return "\n".join(lines)


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--check", action="store_true")
    args = ap.parse_args()
    text = HEADER.read_text(encoding="utf-8")
    items = parse_header(text)
    if not items:
        print(f"没有从 {HEADER} 解析到任何 tc_gen_* 声明", file=sys.stderr)
        return 1
    products = [
        (OUTS[0], emit_python(items)),
        (OUTS[1], emit_rust(items)),
        (OUTS[2], emit_java(items)),
        (OUTS[3], emit_jni(items)),
    ]
    for path, content in products:
        if args.check:
            if not path.exists() or path.read_text(encoding="utf-8") != content:
                print(f"过期：{path.relative_to(ROOT)}", file=sys.stderr)
                return 1
        else:
            path.parent.mkdir(parents=True, exist_ok=True)
            path.write_text(content, encoding="utf-8", newline="\n")
    print(f"bindings={len(items)} python/rust/java/jni 四份绑定已就绪")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
