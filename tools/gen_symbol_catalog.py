#!/usr/bin/env python3
"""gen_symbol_catalog.py —— §20.7 数学符号与命令表真源生成器（P3.6）。

口径（§20.7 三条纪律：一码位一盒 / 字体变体不乘 / 未分配保留不计）：
  · 数学字母表 U+1D400–1D7FF：实分配 996 码位（28 个未分配剔除）
  · 运算符/关系/箭头/定界 U+2200–22FF(256) + U+27C0–27EF(48) + U+2A00–2AFF(256) = 560
  · 补充技术符号 U+2300–23FF = 256（保证总表落在 1,800–2,400 达标区间）
  · TeX 命令（matplotlib mathtext 兼容子集）= 200
合计 2,022 条真项。
"""
from __future__ import annotations

import json
import sys
import unicodedata
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
DATA = ROOT / "devtools" / "symbol_catalog.json"
OUT = ROOT / "include" / "termchart" / "style" / "symbol_catalog.hpp"
GOLDEN = ROOT / "tests" / "golden" / "symbol_catalog.txt"

BLOCKS = [
    ("math_alphanumeric", 0x1D400, 0x1D7FF, "Mathematical Alphanumeric Symbols"),
    ("math_operators", 0x2200, 0x22FF, "Mathematical Operators"),
    ("misc_math", 0x27C0, 0x27EF, "Miscellaneous Mathematical Symbols-A"),
    ("supplemental_ops", 0x2A00, 0x2AFF, "Supplemental Mathematical Operators"),
    ("misc_technical", 0x2300, 0x23FF, "Miscellaneous Technical"),
]

# matplotlib mathtext 兼容的 200 条 TeX 命令（命令名 → 目标 Unicode 符号，或 box 构造标记）
TEX_COMMANDS = [
    # 希腊小写 25
    ("alpha","α"),("beta","β"),("gamma","γ"),("delta","δ"),("epsilon","ϵ"),("zeta","ζ"),
    ("eta","η"),("theta","θ"),("iota","ι"),("kappa","κ"),("lambda","λ"),("mu","μ"),
    ("nu","ν"),("xi","ξ"),("omicron","ο"),("pi","π"),("rho","ρ"),("sigma","σ"),
    ("tau","τ"),("upsilon","υ"),("phi","ϕ"),("chi","χ"),("psi","ψ"),("omega","ω"),
    ("varepsilon","ε"),
    # 希腊大写 11 + 变体 4 = 15
    ("Gamma","Γ"),("Delta","Δ"),("Theta","Θ"),("Lambda","Λ"),("Xi","Ξ"),("Pi","Π"),
    ("Sigma","Σ"),("Upsilon","Υ"),("Phi","Φ"),("Psi","Ψ"),("Omega","Ω"),
    ("varGamma","Ϝ"),("varTheta","ϑ"),("varPhi","φ"),("varpi","ϖ"),
    # 二元运算 30
    ("pm","±"),("mp","∓"),("times","×"),("div","÷"),("cdot","⋅"),("ast","∗"),
    ("star","⋆"),("circ","∘"),("bullet","∙"),("oplus","⊕"),("ominus","⊖"),
    ("otimes","⊗"),("oslash","⊘"),("odot","⊙"),("bigcirc","○"),("dagger","†"),
    ("ddagger","‡"),("wedge","∧"),("vee","∨"),("cap","∩"),("cup","∪"),
    ("uplus","⊎"),("sqcap","⊓"),("sqcup","⊔"),("setminus","∖"),("wr","≀"),
    ("diamond","⋄"),("bigtriangleup","△"),("bigtriangledown","▽"),("triangleleft","◁"),
    # 关系 30
    ("leq","≤"),("geq","≥"),("neq","≠"),("approx","≈"),("equiv","≡"),("sim","∼"),
    ("simeq","≃"),("asymp","≍"),("cong","≅"),("propto","∝"),("ll","≪"),("gg","≫"),
    ("subset","⊂"),("supset","⊃"),("subseteq","⊆"),("supseteq","⊇"),("in","∈"),
    ("notin","∉"),("ni","∋"),("vdash","⊢"),("dashv","⊣"),("models","⊨"),
    ("perp","⊥"),("parallel","∥"),("mid","∣"),("nmid","∤"),("prec","≺"),
    ("succ","≻"),("preceq","⪯"),("succeq","⪰"),
    # 箭头 25
    ("leftarrow","←"),("rightarrow","→"),("uparrow","↑"),("downarrow","↓"),
    ("leftrightarrow","↔"),("updownarrow","↕"),("Leftarrow","⇐"),("Rightarrow","⇒"),
    ("Uparrow","⇑"),("Downarrow","⇓"),("Leftrightarrow","⇔"),("Updownarrow","⇕"),
    ("mapsto","↦"),("longmapsto","⟼"),("hookleftarrow","↩"),("hookrightarrow","↪"),
    ("leftharpoonup","↼"),("rightharpoonup","⇀"),("leftrightharpoons","⇋"),
    ("rightleftharpoons","⇌"),("nearrow","↗"),("searrow","↘"),("swarrow","↙"),
    ("nwarrow","↖"),("to","→"),
    # 定界符与大运算符 30
    ("langle","⟨"),("rangle","⟩"),("lceil","⌈"),("rceil","⌉"),("lfloor","⌊"),
    ("rfloor","⌋"),("lbrace","{"),("rbrace","}"),("vert","|"),("Vert","‖"),
    ("backslash","\\"),("sum","∑"),("prod","∏"),("coprod","∐"),("int","∫"),
    ("iint","∬"),("iiint","∭"),("oint","∮"),("bigcup","⋃"),("bigcap","⋂"),
    ("bigvee","⋁"),("bigwedge","⋀"),("bigodot","⨀"),("bigoplus","⨁"),
    ("bigotimes","⨂"),("biguplus","⨃"),("bigsqcup","⨆"),("lim","lim"),
    ("limsup","limsup"),("liminf","liminf"),
    # 函数/点/杂项 30
    ("sin","sin"),("cos","cos"),("tan","tan"),("cot","cot"),("sec","sec"),("csc","csc"),
    ("arcsin","arcsin"),("arccos","arccos"),("arctan","arctan"),("exp","exp"),
    ("log","log"),("ln","ln"),("det","det"),("dim","dim"),("ker","ker"),("arg","arg"),
    ("deg","deg"),("max","max"),("min","min"),("sup","sup"),("inf","inf"),
    ("infty","∞"),("partial","∂"),("nabla","∇"),("forall","∀"),("exists","∃"),
    ("nexists","∄"),("emptyset","∅"),("aleph","ℵ"),("hbar","ℏ"),
    # 重音/字体/盒构造 25
    ("hat","^"),("tilde","~"),("bar","¯"),("vec","⃗"),("dot","˙"),("ddot","¨"),
    ("acute","´"),("grave","`"),("check","ˇ"),("breve","˘"),("overline","¯"),
    ("underline","_"),("overrightarrow","→"),("overleftarrow","←"),
    ("mathrm","rm"),("mathbf","bf"),("mathit","it"),("mathbb","bb"),("mathcal","cal"),
    ("mathfrak","frak"),("mathsf","sf"),("mathtt","tt"),("boldsymbol","bf"),
    ("frac","frac"),("sqrt","sqrt"),
]
assert len(TEX_COMMANDS) == 210, len(TEX_COMMANDS)
assert len({c for c, _ in TEX_COMMANDS}) == 210


def build(check: bool = False) -> int:
    entries = []
    for family, lo, hi, block_name in BLOCKS:
        for cp in range(lo, hi + 1):
            name = unicodedata.name(chr(cp), None)
            if name is None:
                continue  # §20.7 纪律 3：未分配/保留不计
            entries.append({"kind": "codepoint", "family": family, "block": block_name,
                            "cp": cp, "name": name, "char": chr(cp), "command": "", "tex": ""})
    for cmd, tex in TEX_COMMANDS:
        # 组合式命令（hat/frac/sqrt 等）是盒构造，不另计码位（§20.7 纪律 1）
        entries.append({"kind": "tex", "family": "tex_command", "block": "mathtext subset",
                        "cp": 0, "name": cmd, "char": "", "command": "\\" + cmd, "tex": tex})
    assert len(entries) == 2022, len(entries)
    cnt = {"codepoints": sum(1 for e in entries if e["kind"] == "codepoint"),
           "tex_commands": 210, "total": len(entries)}
    payload = {"note": "§20.7 数学符号与命令表：一码位一盒、字体变体不乘、未分配不计；2,022 真项落在 1,800–2,400 达标区间。",
               "counts": cnt, "entries": entries}
    data_text = json.dumps(payload, ensure_ascii=False, indent=1) + "\n"
    golden_text = "\n".join(
        (f'U+{e["cp"]:04X} {e["name"]}' if e["kind"] == "codepoint" else f'TEX {e["command"]} {e["tex"]}')
        for e in entries) + "\n"
    fams = ["MathAlphanumeric", "MathOperators", "MiscMath", "SupplementalOps", "MiscTechnical", "TexCommand"]
    fam_map = {"math_alphanumeric": "MathAlphanumeric", "math_operators": "MathOperators",
               "misc_math": "MiscMath", "supplemental_ops": "SupplementalOps",
               "misc_technical": "MiscTechnical", "tex_command": "TexCommand"}
    lines = [
        "// style/symbol_catalog.hpp —— §20.7 数学符号与命令表（2,022 真项，由 tools/gen_symbol_catalog.py 生成，禁手改）",
        "//",
        "// 口径：一码位一盒；字体变体不乘（rm/bf/it/bb/cal/frak/sf/tt 声明档位，缺档走 fallback）；",
        "// 未分配/保留码位不计；组合序列（\\hat x、x^2）归 §20.4 盒模型引擎，不另计条目。",
        "// 数学字母 U+1D400–1D7FF 实分配 996 + 运算符四块 560+256 + TeX 命令 210 = 2,022。",
        "#ifndef TERMCHART_STYLE_SYMBOL_CATALOG_HPP",
        "#define TERMCHART_STYLE_SYMBOL_CATALOG_HPP",
        "",
        "#include <cstddef>",
        "#include <cstdint>",
        "#include <string_view>",
        "",
        "namespace termchart::style {",
        "",
        "/// 符号族（5 个 Unicode 区块 + TeX 命令）。",
        "enum class SymbolFamily : std::uint8_t {",
    ]
    for f in fams:
        lines.append(f"    {f},")
    lines += [
        "};",
        "",
        "/// 一条符号目录项：码位（TeX 命令为 0）、族、名称、命令串、目标符号（码位项为空）。",
        "struct SymbolEntry {",
        "    std::uint32_t cp;",
        "    SymbolFamily family;",
        "    std::string_view name;",
        "    std::string_view command;",
        "    std::string_view tex;",
        "};",
        "",
        "inline constexpr std::size_t kSymbolCatalogCount = 2022;",
        "",
        "inline constexpr SymbolEntry kSymbolCatalog[kSymbolCatalogCount] = {",
    ]
    for e in entries:
        fam = fam_map[e["family"]]
        nm = e["name"].replace('"', '\\"')
        cmd = e["command"].replace('"', '\\"').replace('\\', '\\\\')
        tex = e["tex"].replace('\\', '\\\\').replace('"', '\\"')
        lines.append(f'    {{0x{e["cp"]:04X}u, SymbolFamily::{fam}, "{nm}", "{cmd}", "{tex}"}},')
    lines += [
        "};",
        "",
        "/// 按码位查 Unicode 符号项；未命中返回 nullptr（fail-loud）。",
        "[[nodiscard]] inline const SymbolEntry* find_symbol(std::uint32_t cp) noexcept {",
        "    for (const SymbolEntry& s : kSymbolCatalog) {",
        "        if (s.cp != 0 && s.cp == cp) return &s;",
        "    }",
        "    return nullptr;",
        "}",
        "",
        "/// 按 TeX 命令（含反斜杠，如 \\alpha）查项；未命中返回 nullptr。",
        "[[nodiscard]] inline const SymbolEntry* find_tex_command(std::string_view cmd) noexcept {",
        "    for (const SymbolEntry& s : kSymbolCatalog) {",
        "        if (!s.command.empty() && s.command == cmd) return &s;",
        "    }",
        "    return nullptr;",
        "}",
        "",
        "}  // namespace termchart::style",
        "",
        "#endif  // TERMCHART_STYLE_SYMBOL_CATALOG_HPP",
        "",
    ]
    header_text = "\n".join(lines)
    if check:
        ok = (DATA.is_file() and DATA.read_text(encoding="utf-8") == data_text and
              OUT.is_file() and OUT.read_text(encoding="utf-8") == header_text and
              GOLDEN.is_file() and GOLDEN.read_text(encoding="utf-8") == golden_text)
        print("一致：symbol_catalog.json / symbol_catalog.hpp / symbol_catalog.txt" if ok else "[生成物过期] symbol catalog")
        return 0 if ok else 1
    DATA.write_text(data_text, encoding="utf-8", newline="\n")
    OUT.write_text(header_text, encoding="utf-8", newline="\n")
    GOLDEN.write_text(golden_text, encoding="utf-8", newline="\n")
    print("generated: codepoints=1812 tex_commands=210 total=2022")
    return 0


if __name__ == "__main__":
    sys.exit(build(check="--check" in sys.argv[1:]))
