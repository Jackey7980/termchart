import io, os, struct, sys, hashlib
sys.path.insert(0, r"C:\temp\pydeps")
import brotli
from fontTools.fontBuilder import FontBuilder
from fontTools.pens.ttGlyphPen import TTGlyphPen
from fontTools.ttLib import TTFont
from fontTools.ttLib.woff2 import WOFF2FlavorData
from fontTools.ttLib.tables import ttProgram

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = os.environ.get("WOFF2_FIXTURE_OUT", os.path.join(ROOT, "tests", "fixtures", "woff2"))
os.makedirs(OUT, exist_ok=True)

def glyph_from(pen_fn):
    pen = TTGlyphPen({"A": None})
    pen_fn(pen)
    return pen.glyph()

def make_font(with_big=False):
    glyphs = {}
    glyphs[".notdef"] = glyph_from(lambda p: None)
    glyphs["space"] = glyph_from(lambda p: None)

    def draw_A(p):
        p.moveTo((50, 0)); p.lineTo((450, 0)); p.lineTo((450, 700)); p.lineTo((50, 700)); p.closePath()
        p.moveTo((250, 200)); p.qCurveTo((350, 350), (250, 500), (150, 350)); p.closePath()
    gA = glyph_from(draw_A)
    gA.flags[0] |= 0x40  # OVERLAP_SIMPLE
    glyphs["A"] = gA

    def draw_B(p):
        p.moveTo((0, 0)); p.lineTo((300, 1000)); p.lineTo((1000, 1300))
        p.lineTo((-1500, 300)); p.lineTo((-2500, 3000)); p.lineTo((0, -1200)); p.closePath()
    gB = glyph_from(draw_B)
    prog = ttProgram.Program()
    prog.fromBytecode(bytes([0xB0, 0x01, 0x01, 0xB0, 0x02]))
    gB.program = prog
    glyphs["B"] = gB

    def draw_Aacute(p):
        p.addComponent("A", (1, 0, 0, 1, 0, 0))
        p.addComponent("A", (0.5, 0, 0, 0.5, 300, 350))
    glyphs["Aacute"] = glyph_from(draw_Aacute)

    glyph_order = [".notdef", "space", "A", "B", "Aacute"]
    metrics = {
        ".notdef": (500, 0), "space": (250, 0), "A": (600, 50),
        "B": (700, -2500), "Aacute": (700, 50),
    }
    if with_big:
        def draw_big(p):
            pts = 36000
            p.moveTo((0, 0))
            for i in range(1, pts):
                if i % 2:
                    p.lineTo((1200, -1200))
                else:
                    p.lineTo((0, 0))
            p.closePath()
        glyphs["big"] = glyph_from(draw_big)
        glyph_order.append("big")
        metrics["big"] = (700, 0)

    fb = FontBuilder(1000, isTTF=True)
    fb.setupGlyphOrder(glyph_order)
    fb.setupCharacterMap({0x20: "space", 0x41: "A", 0x42: "B", 0xC1: "Aacute"})
    fb.setupGlyf(glyphs)
    fb.setupHorizontalMetrics(metrics)
    fb.setupHorizontalHeader(ascent=800, descent=-200)
    fb.setupNameTable({"familyName": "Woff2Test", "styleName": "Regular"})
    fb.setupOS2()
    fb.setupPost()
    fb.setupMaxp()
    return fb.font

def save_font(font, woff2_tables=None, flavor=None):
    buf = io.BytesIO()
    if flavor == "woff2":
        font.flavor = "woff2"
        font.flavorData = WOFF2FlavorData(transformedTables=woff2_tables)
    font.save(buf)
    return buf.getvalue()

def enc_u128(n):
    if n == 0:
        return b"\x00"
    out = []
    while n:
        out.append(n & 0x7F)
        n >>= 7
    out.reverse()
    for i in range(len(out) - 1):
        out[i] |= 0x80
    return bytes(out)

def enc_255u16(v):
    if v < 253:
        return bytes([v])
    if v < 506:
        return bytes([255, v - 253])
    if v < 762:
        return bytes([254, v - 506])
    return bytes([253]) + struct.pack(">H", v)

KNOWN_TAGS = [
    "cmap","head","hhea","hmtx","maxp","name","OS/2","post","cvt ","fpgm",
    "glyf","loca","prep","CFF ","VORG","EBDT","EBLC","gasp","hdmx","kern",
    "LTSH","PCLT","VDMX","vhea","vmtx","BASE","GDEF","GPOS","GSUB","EBSC",
    "JSTF","MATH","CBDT","CBLC","COLR","CPAL","SVG ","sbix","acnt","avar",
    "bdat","bloc","bsln","cvar","fdsc","feat","fmtx","fvar","gvar","hsty",
    "just","lcar","mort","morx","opbd","prop","trak","Zapf","Silf","Glat",
    "Gloc","Feat","Sill",
]
KNOWN_INDEX = {t: i for i, t in enumerate(KNOWN_TAGS)}

def parse_sfnt_tables(sfnt):
    num_tables = struct.unpack(">H", sfnt[4:6])[0]
    tables = {}
    for i in range(num_tables):
        rec = sfnt[12 + 16 * i: 12 + 16 * (i + 1)]
        tag = rec[0:4].decode("latin1")
        offset, length = struct.unpack(">II", rec[8:16])
        tables[tag] = sfnt[offset:offset + length]
    return tables

def build_woff2_collection(ttf_list):
    table_maps = [parse_sfnt_tables(t) for t in ttf_list]
    all_tags = []
    for tm in table_maps:
        for tag in tm:
            if tag not in all_tags:
                all_tags.append(tag)
    # glyf 后紧跟 loca（集合要求 loca 紧邻 glyf）
    ordered = (["glyf", "loca"] if "glyf" in all_tags else []) + \
              [t for t in all_tags if t not in ("glyf", "loca")]
    tag_to_idx = {t: i for i, t in enumerate(ordered)}
    stream_parts = []
    dir_parts = []
    for tag in ordered:
        data = None
        length = 0
        for tm in table_maps:
            if tag in tm:
                data = tm[tag]
                length = len(tm[tag])
                break
        stream_parts.append(data)
        idx = KNOWN_INDEX.get(tag, 63)
        ver = 3 if tag in ("glyf", "loca") else 0
        if idx < 63:
            dir_parts.append(bytes([(ver << 6) | idx]))
        else:
            dir_parts.append(bytes([(ver << 6) | 63]) + tag.encode("latin1"))
        dir_parts.append(enc_u128(length))
    coll_dir = struct.pack(">I", 0x00010000)
    coll_dir += enc_255u16(len(table_maps))
    for tm in table_maps:
        # 字体里引用的表索引（按 ordered 顺序）
        used = [tag_to_idx[t] for t in ordered if t in tm]
        coll_dir += enc_255u16(len(used))
        coll_dir += struct.pack(">I", 0x00010000)
        for u in used:
            coll_dir += enc_255u16(u)
    stream = b"".join(stream_parts)
    compressed = brotli.compress(stream, quality=11)
    num_tables = len(ordered)
    total_sfnt = 12 + 16 * num_tables + sum((len(s) + 3) & ~3 for s in stream_parts)
    header = b"wOF2" + b"ttcf" + struct.pack(
        ">IHHIIHHIIIII",
        len(b"") if False else 0,  # placeholder replaced below
        num_tables, 0, total_sfnt, len(compressed), 1, 0, 0, 0, 0, 0, 0)
    # rebuild header cleanly
    header = b"wOF2" + b"ttcf"
    header += struct.pack(">I", 0)  # length placeholder
    header += struct.pack(">HH", num_tables, 0)
    header += struct.pack(">I", total_sfnt)
    header += struct.pack(">I", len(compressed))
    header += struct.pack(">HH", 1, 0)
    header += struct.pack(">IIIII", 0, 0, 0, 0, 0)
    body = b"".join(dir_parts) + coll_dir + compressed
    total_len = 48 + len(body)
    header = header[:8] + struct.pack(">I", total_len) + header[12:]
    return header + body

def make_malformed_woff2(glyf_stream, orig_glyf_len, loca_orig_len):
    comp = brotli.compress(glyf_stream, quality=5)
    dir_parts = [
        bytes([0x0A]) + enc_u128(orig_glyf_len) + enc_u128(len(glyf_stream)),
        bytes([0x0B]) + enc_u128(loca_orig_len) + enc_u128(0),
    ]
    body = b"".join(dir_parts) + comp
    header = b"wOF2" + struct.pack(">I", 0x00010000)
    header += struct.pack(">I", 0)
    header += struct.pack(">HH", 2, 0)
    header += struct.pack(">I", 0)
    header += struct.pack(">I", len(comp))
    header += struct.pack(">HH", 1, 0)
    header += struct.pack(">IIIII", 0, 0, 0, 0, 0)
    total_len = 48 + len(body)
    return header[:8] + struct.pack(">I", total_len) + header[12:] + body

def malformed_glyf_triplet():
    body = struct.pack(">h", 1)
    np = b"\x01"
    fl = b"\x7c"       # triplet 124 requires 4 coordinate bytes
    gs = b"\x00"       # only 1 byte -> truncated triplet
    bbox = b"\x00" * 4
    fields = struct.pack(">HHHH", 0, 0, 1, 0)
    fields += struct.pack(">IIIIIII", len(body), len(np), len(fl), len(gs), 0, len(bbox), 0)
    stream = fields + body + np + fl + gs + bbox
    return make_malformed_woff2(stream, len(stream), 4)

def malformed_glyf_np255():
    body = struct.pack(">h", 1)
    np = b"\xfd\x00"   # 255UInt16=253 requires 2 following bytes, only 1 present
    bbox = b"\x00" * 4
    fields = struct.pack(">HHHH", 0, 0, 1, 0)
    fields += struct.pack(">IIIIIII", len(body), len(np), 0, 0, 0, len(bbox), 0)
    stream = fields + body + np + bbox
    return make_malformed_woff2(stream, len(stream), 4)

def fmt_array(name, data):
    lines = [f"inline constexpr std::uint8_t {name}[] = {{"]
    for i in range(0, len(data), 16):
        chunk = data[i:i + 16]
        lines.append("    " + ", ".join(f"0x{b:02X}" for b in chunk) + ",")
    lines.append("};")
    return "\n".join(lines) + f"\ninline constexpr std::size_t {name}Size = {len(data)};\n"

def main():
    fixtures = {}

    f = make_font()
    ttf_default = save_font(f)
    print("default ttf", len(ttf_default), "loca fmt", f["head"].indexToLocFormat,
          "numHMetrics", f["hhea"].numberOfHMetrics,
          "metrics", f["hmtx"].metrics)
    open(os.path.join(OUT, "default.ttf"), "wb").write(ttf_default)

    for name, tables in [("default", {"glyf", "loca"}),
                         ("hmtx", {"glyf", "loca", "hmtx"}),
                         ("plain", set())]:
        ff = make_font()
        data = save_font(ff, tables, "woff2")
        open(os.path.join(OUT, name + ".woff2"), "wb").write(data)
        fixtures[name] = data
        print(name, len(data), "hmtx metrics after", ff["hmtx"].metrics,
              "numHMetrics", ff["hhea"].numberOfHMetrics)

    fb = make_font(with_big=True)
    ttf_big = save_font(fb)
    print("big ttf", len(ttf_big), "loca fmt", fb["head"].indexToLocFormat)
    open(os.path.join(OUT, "longloca.ttf"), "wb").write(ttf_big)
    fbig = make_font(with_big=True)
    data = save_font(fbig, {"glyf", "loca", "hmtx"}, "woff2")
    open(os.path.join(OUT, "longloca.woff2"), "wb").write(data)
    fixtures["longloca"] = data
    print("longloca", len(data))

    fa = make_font()
    fbb = make_font()
    ta = save_font(fa)
    tb = save_font(fbb)
    open(os.path.join(OUT, "collection_src0.ttf"), "wb").write(ta)
    open(os.path.join(OUT, "collection_src1.ttf"), "wb").write(tb)
    coll = build_woff2_collection([ta, tb])
    open(os.path.join(OUT, "collection.woff2"), "wb").write(coll)
    fixtures["collection"] = coll
    print("collection", len(coll))

    mt = malformed_glyf_triplet()
    fixtures["malformedtriplet"] = mt
    open(os.path.join(OUT, "malformed_triplet.woff2"), "wb").write(mt)
    print("malformedtriplet", len(mt))

    mn = malformed_glyf_np255()
    fixtures["malformednp"] = mn
    open(os.path.join(OUT, "malformed_np255.woff2"), "wb").write(mn)
    print("malformednp", len(mn))

    # write header
    hdr = ["// 自动生成：fontTools 生成的 WOFF2 测试夹具（由 gen_woff2_fixtures.py 产出，勿手改）",
           "#ifndef TERMCHART_TESTS_UNIT_FONT_WOFF2_FIXTURES_HPP",
           "#define TERMCHART_TESTS_UNIT_FONT_WOFF2_FIXTURES_HPP",
           "", "#include <cstddef>", "#include <cstdint>", "",
           "namespace termchart::test::woff2_fixtures {", ""]
    for name in ["default", "hmtx", "plain", "longloca", "collection",
                 "malformedtriplet", "malformednp"]:
        hdr.append(fmt_array("k" + name.capitalize(), fixtures[name]))
    hdr += ["}  // namespace termchart::test::woff2_fixtures", "",
            "#endif  // TERMCHART_TESTS_UNIT_FONT_WOFF2_FIXTURES_HPP", ""]
    # "plain" capitalize -> Plain
    hpath = os.path.join(ROOT, "tests", "unit", "font", "woff2_fixtures.hpp")
    open(hpath, "w", encoding="utf-8", newline="\n").write("\n".join(hdr))
    print("wrote", hpath, os.path.getsize(hpath))

if __name__ == "__main__":
    main()
