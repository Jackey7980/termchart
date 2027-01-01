// p6_fixture.hpp —— P6 字体写侧测试夹具：通用 sfnt 打包、可变字体、复合字形与合并源。
//
// 与 synthetic_font.hpp 同思路：程序合成、字节确定、零外部依赖。
// 几何约定：
//   * 基础 3 字形（build_font）：'A' = 方形 (200,0)-(400,200)，' ' = 空轮廓；
//   * 可变字体：wght 100..900 默认 400，avar 恒等，gvar 对 'A' 施加 x 增量
//     （前两点 +100），HVAR 对 'A' 步进 +200（其余 0）；
//   * 复合字体（4 字形）：glyph 3 = 引用 glyph 1 的复合字形，偏移 (50, 10)；
//   * 合并源 B：'B' = 三角形 (0,0)-(300,0)-(150,300)，glyph 2 = 引用 glyph 1
//     的复合字形，偏移 (30, 20)，cmap 'B'→1 / 'C'→2。
#pragma once

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <utility>
#include <vector>

#include "unit/font/synthetic_font.hpp"

namespace termchart::testing {

inline std::uint16_t rd16(const std::vector<std::uint8_t>& v, std::size_t at) {
    return static_cast<std::uint16_t>((v[at] << 8) | v[at + 1]);
}

inline std::uint32_t rd32(const std::vector<std::uint8_t>& v, std::size_t at) {
    return (static_cast<std::uint32_t>(v[at]) << 24) |
           (static_cast<std::uint32_t>(v[at + 1]) << 16) |
           (static_cast<std::uint32_t>(v[at + 2]) << 8) | static_cast<std::uint32_t>(v[at + 3]);
}

inline constexpr std::uint32_t tag4(char a, char b, char c, char d) {
    return (static_cast<std::uint32_t>(a) << 24) | (static_cast<std::uint32_t>(b) << 16) |
           (static_cast<std::uint32_t>(c) << 8) | static_cast<std::uint32_t>(d);
}

/// 通用 sfnt 打包（目录 + 表体 4 字节对齐）。
inline std::vector<std::uint8_t> pack_font(
    std::vector<std::pair<std::uint32_t, std::vector<std::uint8_t>>> tables,
    std::uint32_t flavor = 0x00010000u) {
    std::sort(tables.begin(), tables.end(),
              [](const auto& a, const auto& b) { return a.first < b.first; });
    std::vector<std::uint8_t> out;
    put_u32(out, flavor);
    put_u16(out, static_cast<std::uint16_t>(tables.size()));
    put_u16(out, 0);
    put_u16(out, 0);
    put_u16(out, 0);
    std::uint32_t offset = 12 + 16 * static_cast<std::uint32_t>(tables.size());
    for (const auto& [tag, bytes] : tables) {
        put_u32(out, tag);
        put_u32(out, 0);
        put_u32(out, offset);
        put_u32(out, static_cast<std::uint32_t>(bytes.size()));
        offset += (static_cast<std::uint32_t>(bytes.size()) + 3) & ~3u;
    }
    for (const auto& [tag, bytes] : tables) {
        (void)tag;
        out.insert(out.end(), bytes.begin(), bytes.end());
        while (out.size() & 3u) out.push_back(0);
    }
    return out;
}

/// 拆出 sfnt 的全部表（tag → 字节）。
inline std::vector<std::pair<std::uint32_t, std::vector<std::uint8_t>>> unpack_font(
    const std::vector<std::uint8_t>& base) {
    const std::uint16_t n = rd16(base, 4);
    std::vector<std::pair<std::uint32_t, std::vector<std::uint8_t>>> tables;
    for (std::uint16_t i = 0; i < n; ++i) {
        const std::size_t e = 12u + 16u * static_cast<std::size_t>(i);
        const std::uint32_t off = rd32(base, e + 8);
        const std::uint32_t len = rd32(base, e + 12);
        tables.emplace_back(rd32(base, e),
                            std::vector<std::uint8_t>(base.begin() + off,
                                                      base.begin() + off + len));
    }
    return tables;
}

/// fvar：单轴 wght 100..900 默认 400。
inline std::vector<std::uint8_t> build_fvar() {
    std::vector<std::uint8_t> t;
    put_u16(t, 1); put_u16(t, 0);          // major / minor
    put_u16(t, 16); put_u16(t, 0);         // axesOffset / reserved
    put_u16(t, 1); put_u16(t, 20);         // axisCount / axisSize
    put_u16(t, 0); put_u16(t, 0);          // instanceCount / instanceSize
    put_u32(t, tag4('w', 'g', 'h', 't'));
    put_u32(t, 100u << 16);                // min
    put_u32(t, 400u << 16);                // default
    put_u32(t, 900u << 16);                // max
    put_u16(t, 0); put_u16(t, 0);          // flags / nameID
    return t;
}

/// avar：恒等映射（-1→-1、0→0、1→1）。
inline std::vector<std::uint8_t> build_avar() {
    std::vector<std::uint8_t> t;
    put_u16(t, 1); put_u16(t, 0); put_u16(t, 0);
    put_u16(t, 1);  // axisCount
    put_u16(t, 3);  // positionMapCount
    put_i16(t, -16384); put_i16(t, -16384);
    put_i16(t, 0); put_i16(t, 0);
    put_i16(t, 16384); put_i16(t, 16384);
    return t;
}

/// gvar：与 test_font_variable 的已验证布局一致（共享点号 + 两个 tuple，第二个
/// tuple 全零），仅 glyphCount 参数化（3 或 4，含复合字形时其余字形空数据）。
inline std::vector<std::uint8_t> build_gvar(std::uint16_t glyph_count) {
    // 共享点号 + 两个 tuple：第二个 tuple 全零，锁定"游标被 delta 解析前移后
    // 又被重复计入 tuple 起点"的回归行为。
    std::vector<std::uint8_t> serial;
    serial.push_back(4);        // shared point count = 4
    serial.push_back(0x03);     // one run of 4 uint8 point deltas
    serial.push_back(0); serial.push_back(1); serial.push_back(1); serial.push_back(1);
    serial.push_back(0x43);     // 4 int16 X deltas
    for (int i = 0; i < 4; ++i) put_i16(serial, i < 2 ? 100 : 0);
    serial.push_back(0x43);     // 4 int16 Y deltas
    for (int i = 0; i < 4; ++i) put_i16(serial, 0);
    serial.push_back(0x83);     // tuple1: 4 zero X deltas
    serial.push_back(0x83);     // tuple1: 4 zero Y deltas

    std::vector<std::uint8_t> glyph;
    put_u16(glyph, 0x8002);                  // SHARED_POINT_NUMBERS + 2 tuples
    put_u16(glyph, 16);                      // dataOffset = 4 + 2 * header(6)
    put_u16(glyph, 18); put_u16(glyph, 0x8000); put_i16(glyph, 16384);
    put_u16(glyph, 2);  put_u16(glyph, 0x8000); put_i16(glyph, 16384);
    glyph.insert(glyph.end(), serial.begin(), serial.end());

    std::vector<std::uint8_t> t;
    put_u16(t, 1); put_u16(t, 0);
    put_u16(t, 1); put_u16(t, 0);            // axisCount / sharedTupleCount
    put_u32(t, 0);                           // sharedTuplesOffset
    put_u16(t, glyph_count); put_u16(t, 0);  // glyphCount / short offsets
    put_u32(t, 20 + 2u * (glyph_count + 1)); // glyphVariationDataArrayOffset
    // 短偏移（按 2 字节单位）：glyph 0 空、glyph 1 有数据、其余空。
    const std::uint16_t len_half = static_cast<std::uint16_t>(glyph.size() / 2);
    for (std::uint16_t g = 0; g < glyph_count + 1; ++g) {
        put_u16(t, g < 2 ? 0 : len_half);
    }
    t.insert(t.end(), glyph.begin(), glyph.end());
    return t;
}

/// HVAR：与 test_font_variable 的已验证布局一致（单 region 单 item，delta 200
/// 应用到全部字形——DeltaSetIndexMap 条目全 0）。
inline std::vector<std::uint8_t> build_hvar(std::uint16_t glyph_count) {
    std::vector<std::uint8_t> store;
    put_u16(store, 1); put_u32(store, 12); put_u16(store, 1); put_u32(store, 22);
    // VariationRegionList @12
    put_u16(store, 1); put_u16(store, 1);
    put_i16(store, 0); put_i16(store, 16384); put_i16(store, 16384);
    // ItemVariationData @22
    put_u16(store, 1); put_u16(store, 1); put_u16(store, 1); put_u16(store, 0);
    put_i16(store, 200);

    const std::uint32_t map_off = 12 + static_cast<std::uint32_t>(store.size());
    std::vector<std::uint8_t> t;
    put_u16(t, 1); put_u16(t, 0); put_u32(t, 12); put_u32(t, map_off);
    t.insert(t.end(), store.begin(), store.end());
    t.push_back(0);                // DeltaSetIndexMap format 0
    t.push_back(0);                // entryFormat: innerBits=0, entrySize=1
    put_u16(t, glyph_count);
    for (std::uint16_t g = 0; g < glyph_count; ++g) {
        t.push_back(0);            // entry = (outer 0, inner 0) → delta 200
    }
    return t;
}

/// 基础可变字体：build_font() + fvar/avar/gvar/HVAR（3 字形）。
inline std::vector<std::uint8_t> build_variable_font() {
    auto tables = unpack_font(build_font());
    tables.emplace_back(tag4('f', 'v', 'a', 'r'), build_fvar());
    tables.emplace_back(tag4('a', 'v', 'a', 'r'), build_avar());
    tables.emplace_back(tag4('g', 'v', 'a', 'r'), build_gvar(3));
    tables.emplace_back(tag4('H', 'V', 'A', 'R'), build_hvar(3));
    return pack_font(std::move(tables));
}

/// 补齐 name/OS/2/post 的完整字体（validate_font 可通过）。
inline std::vector<std::uint8_t> build_font_full() {
    auto tables = unpack_font(build_font());
    // name：format 0，0 条记录，stringOffset = 6（与 transform_fixture 一致）。
    std::vector<std::uint8_t> name;
    put_u16(name, 0);
    put_u16(name, 0);
    put_u16(name, 6);
    tables.emplace_back(tag4('n', 'a', 'm', 'e'), name);
    // OS/2：version 0，最小长度 78 字节。
    tables.emplace_back(tag4('O', 'S', '/', '2'), std::vector<std::uint8_t>(78, 0));
    // post：version 3.0，长度 32 字节。
    std::vector<std::uint8_t> post(32, 0);
    post[0] = 0; post[1] = 3; post[2] = 0; post[3] = 0;
    tables.emplace_back(tag4('p', 'o', 's', 't'), post);
    return pack_font(std::move(tables));
}

/// 可变字体（name/OS/2/post 齐套，validate_font 可通过）：build_font_full + 变体表。
inline std::vector<std::uint8_t> build_variable_font_full() {
    auto tables = unpack_font(build_font_full());
    tables.emplace_back(tag4('f', 'v', 'a', 'r'), build_fvar());
    tables.emplace_back(tag4('a', 'v', 'a', 'r'), build_avar());
    tables.emplace_back(tag4('g', 'v', 'a', 'r'), build_gvar(3));
    tables.emplace_back(tag4('H', 'V', 'A', 'R'), build_hvar(3));
    return pack_font(std::move(tables));
}

/// 4 字形可变字体：glyph 3 = 复合字形（引用 glyph 1，偏移 (50, 10)），
/// 变体表覆盖 4 字形（glyph 3 无 gvar 增量，HVAR 对 glyph 3 步进 +0）。
inline std::vector<std::uint8_t> build_composite_vf() {
    // glyf：glyph 0 notdef 空 / glyph 1 'A' 方形 / glyph 2 ' ' 空 / glyph 3 复合。
    std::vector<std::uint8_t> glyf;
    // glyph 0：空
    put_i16(glyf, 0);
    put_i16(glyf, 0); put_i16(glyf, 0); put_i16(glyf, 0); put_i16(glyf, 0);
    // glyph 1：方形（同 build_font 的 'A'）
    put_i16(glyf, 1);
    put_i16(glyf, 200); put_i16(glyf, 0); put_i16(glyf, 400); put_i16(glyf, 200);
    put_u16(glyf, 3);   // endPtsOfContours[0]
    put_u16(glyf, 0);   // instructionLength
    for (int i = 0; i < 4; ++i) glyf.push_back(0x01);
    const std::int16_t xs[4] = {200, 200, 0, -200};
    const std::int16_t ys[4] = {0, 0, 200, 0};
    for (int i = 0; i < 4; ++i) put_i16(glyf, xs[i]);
    for (int i = 0; i < 4; ++i) put_i16(glyf, ys[i]);
    // glyph 2：空
    put_i16(glyf, 0);
    put_i16(glyf, 0); put_i16(glyf, 0); put_i16(glyf, 0); put_i16(glyf, 0);
    // glyph 3：复合 —— 引用 glyph 1，ARGS_ARE_XY_VALUES，字节参数 (50, 10)。
    put_i16(glyf, -1);
    put_i16(glyf, 250); put_i16(glyf, 10); put_i16(glyf, 450); put_i16(glyf, 210);
    put_u16(glyf, 0x0002);  // flags：ARGS_ARE_XY_VALUES（字节参数）
    put_u16(glyf, 1);       // child glyph index
    glyf.push_back(50);
    glyf.push_back(10);
    while ((glyf.size() & 3u) != 0) glyf.push_back(0);

    std::vector<std::uint8_t> loca;  // 长格式（长度用显式字节量，不含对齐填充）
    const std::uint32_t o0 = 0;
    const std::uint32_t o1 = 10;
    const std::uint32_t o2 = 44;  // 方形字形 34 字节：10 头 + 2 endPts + 2 instrLen + 4 flags + 8x + 8y
    const std::uint32_t o3 = o2 + 10;
    const std::uint32_t o4 = o3 + 16;  // 复合字形：10 头 + 4 旗标/子字形 + 2 字节参数
    put_u32(loca, o0); put_u32(loca, o1); put_u32(loca, o2);
    put_u32(loca, o3); put_u32(loca, o4);

    std::vector<std::uint8_t> head(54, 0);
    head[0] = 0; head[1] = 1; head[2] = 0; head[3] = 0;
    head[12] = 0x5F; head[13] = 0x0F; head[14] = 0x3C; head[15] = 0xF5;
    head[18] = 0x03; head[19] = 0xE8;  // unitsPerEm = 1000
    head[50] = 0; head[51] = 1;        // indexToLocFormat = long

    std::vector<std::uint8_t> hhea(36, 0);
    hhea[0] = 0; hhea[1] = 1; hhea[2] = 0; hhea[3] = 0;
    hhea[4] = 0x03; hhea[5] = 0x20;   // ascender = 800
    hhea[6] = 0xFF; hhea[7] = 0x38;   // descender = -200
    hhea[34] = 0; hhea[35] = 4;       // numberOfHMetrics = 4

    std::vector<std::uint8_t> hmtx;
    put_u16(hmtx, 500); put_i16(hmtx, 0);   // .notdef
    put_u16(hmtx, 600); put_i16(hmtx, 0);   // 'A'
    put_u16(hmtx, 250); put_i16(hmtx, 0);   // ' '
    put_u16(hmtx, 700); put_i16(hmtx, 0);   // composite

    std::vector<std::uint8_t> maxp;
    put_u32(maxp, 0x00010000);  // version 1.0（复合字形需要 v1.0 布局）
    put_u16(maxp, 4);
    put_u16(maxp, 4);   // maxPoints
    put_u16(maxp, 1);   // maxContours
    put_u16(maxp, 4);   // maxCompositePoints
    put_u16(maxp, 1);   // maxCompositeContours
    put_u16(maxp, 1);   // maxZones
    for (int i = 0; i < 6; ++i) put_u16(maxp, 0);
    put_u16(maxp, 0);
    put_u16(maxp, 0);
    put_u16(maxp, 0);

    // cmap：'A'→1，' '→2（沿用 build_font 的 format 4 结构）。
    std::vector<std::uint8_t> sub4;
    put_u16(sub4, 4);
    put_u16(sub4, 40);
    put_u16(sub4, 0);
    put_u16(sub4, 6);
    put_u16(sub4, 12);
    put_u16(sub4, 2);
    put_u16(sub4, 0);
    put_u16(sub4, 0x20);
    put_u16(sub4, 0x41);
    put_u16(sub4, 0xFFFF);
    put_u16(sub4, 0);
    put_u16(sub4, 0x20);
    put_u16(sub4, 0x41);
    put_u16(sub4, 0xFFFF);
    put_i16(sub4, static_cast<std::int16_t>(2 - 0x20));
    put_i16(sub4, static_cast<std::int16_t>(1 - 0x41));
    put_i16(sub4, 1);
    put_u16(sub4, 0); put_u16(sub4, 0); put_u16(sub4, 0);
    std::vector<std::uint8_t> cmap;
    put_u16(cmap, 0);
    put_u16(cmap, 1);
    put_u16(cmap, 3);
    put_u16(cmap, 1);
    put_u32(cmap, 12);
    cmap.insert(cmap.end(), sub4.begin(), sub4.end());

    std::vector<std::pair<std::uint32_t, std::vector<std::uint8_t>>> tables = {
        {tag4('c', 'm', 'a', 'p'), cmap}, {tag4('g', 'l', 'y', 'f'), glyf},
        {tag4('h', 'e', 'a', 'd'), head}, {tag4('h', 'h', 'e', 'a'), hhea},
        {tag4('h', 'm', 't', 'x'), hmtx}, {tag4('l', 'o', 'c', 'a'), loca},
        {tag4('m', 'a', 'x', 'p'), maxp},
        {tag4('f', 'v', 'a', 'r'), build_fvar()},
        {tag4('a', 'v', 'a', 'r'), build_avar()},
        {tag4('g', 'v', 'a', 'r'), build_gvar(4)},
        {tag4('H', 'V', 'A', 'R'), build_hvar(4)},
    };
    return pack_font(std::move(tables));
}

/// 合并源 B：'B' = 三角形，glyph 2 = 复合字形（引用 glyph 1，偏移 (30, 20)），
/// cmap 'B'→1 / 'C'→2。UPEM 与 build_font 一致（1000）。
inline std::vector<std::uint8_t> build_merge_font_b() {
    std::vector<std::uint8_t> glyf;
    // glyph 0：空
    put_i16(glyf, 0);
    put_i16(glyf, 0); put_i16(glyf, 0); put_i16(glyf, 0); put_i16(glyf, 0);
    // glyph 1：三角形 3 个 on 点
    put_i16(glyf, 1);
    put_i16(glyf, 0); put_i16(glyf, 0); put_i16(glyf, 300); put_i16(glyf, 300);
    put_u16(glyf, 2);   // endPtsOfContours[0] = 2
    put_u16(glyf, 0);   // instructionLength
    for (int i = 0; i < 3; ++i) glyf.push_back(0x01);
    const std::int16_t xs[3] = {0, 300, -150};
    const std::int16_t ys[3] = {0, 0, 300};
    for (int i = 0; i < 3; ++i) put_i16(glyf, xs[i]);
    for (int i = 0; i < 3; ++i) put_i16(glyf, ys[i]);
    // glyph 2：复合 —— 引用 glyph 1，偏移 (30, 20)
    put_i16(glyf, -1);
    put_i16(glyf, 30); put_i16(glyf, 20); put_i16(glyf, 330); put_i16(glyf, 320);
    put_u16(glyf, 0x0002);
    put_u16(glyf, 1);
    glyf.push_back(30);
    glyf.push_back(20);
    while ((glyf.size() & 3u) != 0) glyf.push_back(0);

    std::vector<std::uint8_t> loca;  // 长格式（长度用显式字节量，不含对齐填充）
    const std::uint32_t g1_len = 10 + 2 + 2 + 3 + 3 * 2 + 3 * 2;  // 29
    const std::uint32_t g1_end = 10 + g1_len;
    const std::uint32_t g2_end = g1_end + 16;  // 复合字形 16 字节
    put_u32(loca, 0);
    put_u32(loca, 10);
    put_u32(loca, g1_end);
    put_u32(loca, g2_end);

    std::vector<std::uint8_t> head(54, 0);
    head[0] = 0; head[1] = 1; head[2] = 0; head[3] = 0;
    head[12] = 0x5F; head[13] = 0x0F; head[14] = 0x3C; head[15] = 0xF5;
    head[18] = 0x03; head[19] = 0xE8;
    head[50] = 0; head[51] = 1;

    std::vector<std::uint8_t> hhea(36, 0);
    hhea[0] = 0; hhea[1] = 1; hhea[2] = 0; hhea[3] = 0;
    hhea[4] = 0x03; hhea[5] = 0x20;
    hhea[6] = 0xFF; hhea[7] = 0x38;
    hhea[34] = 0; hhea[35] = 3;

    std::vector<std::uint8_t> hmtx;
    put_u16(hmtx, 500); put_i16(hmtx, 0);
    put_u16(hmtx, 400); put_i16(hmtx, 0);
    put_u16(hmtx, 400); put_i16(hmtx, 30);

    std::vector<std::uint8_t> maxp;
    put_u32(maxp, 0x00010000);
    put_u16(maxp, 3);
    put_u16(maxp, 3);
    put_u16(maxp, 1);
    put_u16(maxp, 3);
    put_u16(maxp, 1);
    put_u16(maxp, 1);
    for (int i = 0; i < 9; ++i) put_u16(maxp, 0);

    // cmap format 4：'B'(0x42)→1、'C'(0x43)→2、0xFFFF 哨兵段。
    std::vector<std::uint8_t> sub4;
    put_u16(sub4, 4);
    put_u16(sub4, 40);
    put_u16(sub4, 0);
    put_u16(sub4, 6);   // segCountX2 = 3 段
    put_u16(sub4, 12);
    put_u16(sub4, 2);
    put_u16(sub4, 0);
    put_u16(sub4, 0x42);   // end[0]
    put_u16(sub4, 0x43);   // end[1]
    put_u16(sub4, 0xFFFF); // end[2]
    put_u16(sub4, 0);
    put_u16(sub4, 0x42);   // start[0]
    put_u16(sub4, 0x43);   // start[1]
    put_u16(sub4, 0xFFFF);
    put_i16(sub4, static_cast<std::int16_t>(1 - 0x42));
    put_i16(sub4, static_cast<std::int16_t>(2 - 0x43));
    put_i16(sub4, 1);
    put_u16(sub4, 0); put_u16(sub4, 0); put_u16(sub4, 0);
    std::vector<std::uint8_t> cmap;
    put_u16(cmap, 0);
    put_u16(cmap, 1);
    put_u16(cmap, 3);
    put_u16(cmap, 1);
    put_u32(cmap, 12);
    cmap.insert(cmap.end(), sub4.begin(), sub4.end());

    std::vector<std::pair<std::uint32_t, std::vector<std::uint8_t>>> tables = {
        {tag4('c', 'm', 'a', 'p'), cmap}, {tag4('g', 'l', 'y', 'f'), glyf},
        {tag4('h', 'e', 'a', 'd'), head}, {tag4('h', 'h', 'e', 'a'), hhea},
        {tag4('h', 'm', 't', 'x'), hmtx}, {tag4('l', 'o', 'c', 'a'), loca},
        {tag4('m', 'a', 'x', 'p'), maxp},
    };
    return pack_font(std::move(tables));
}

/// 复合字形点匹配夹具（3 字形）：glyph 1 方形原始点 (200,0)(400,0)(400,200)(200,200)；
/// glyph 2 = 复合：分量1 引用 glyph 1、XY 偏移 (0,0)；分量2 引用 glyph 1、
/// ARGS_ARE_XY_VALUES=0（字节点号：父点 arg1=2(400,200)、子点 arg2=0(200,0)）→
/// 期望平移 (200,200)，方形落于 (400,200)-(600,400)（字体单位）。
inline std::vector<std::uint8_t> build_point_match_font() {
    std::vector<std::uint8_t> glyf;
    // glyph 0：空头
    put_i16(glyf, 0);
    put_i16(glyf, 0); put_i16(glyf, 0); put_i16(glyf, 0); put_i16(glyf, 0);
    // glyph 1：方形（同 build_font 'A'）
    put_i16(glyf, 1);
    put_i16(glyf, 200); put_i16(glyf, 0); put_i16(glyf, 400); put_i16(glyf, 200);
    put_u16(glyf, 3);
    put_u16(glyf, 0);
    for (int i = 0; i < 4; ++i) glyf.push_back(0x01);
    const std::int16_t xs[4] = {200, 200, 0, -200};
    const std::int16_t ys[4] = {0, 0, 200, 0};
    for (int i = 0; i < 4; ++i) put_i16(glyf, xs[i]);
    for (int i = 0; i < 4; ++i) put_i16(glyf, ys[i]);
    // glyph 2：复合
    put_i16(glyf, -1);
    put_i16(glyf, 200); put_i16(glyf, 0); put_i16(glyf, 600); put_i16(glyf, 400);
    // 分量 1：ARGS_ARE_XY_VALUES | ARG_1_AND_2_ARE_WORDS | MORE_COMPONENTS，偏移 (0,0)。
    put_u16(glyf, 0x0023);
    put_u16(glyf, 1);
    put_i16(glyf, 0);
    put_i16(glyf, 0);
    // 分量 2：无旗标（字节点号，点匹配），arg1=2、arg2=0。
    put_u16(glyf, 0x0000);
    put_u16(glyf, 1);
    glyf.push_back(2);
    glyf.push_back(0);

    std::vector<std::uint8_t> loca;
    put_u32(loca, 0);
    put_u32(loca, 10);
    put_u32(loca, 44);
    put_u32(loca, 68);

    std::vector<std::uint8_t> head(54, 0);
    head[0] = 0; head[1] = 1; head[2] = 0; head[3] = 0;
    head[12] = 0x5F; head[13] = 0x0F; head[14] = 0x3C; head[15] = 0xF5;
    head[18] = 0x03; head[19] = 0xE8;
    head[50] = 0; head[51] = 1;  // 长 loca

    std::vector<std::uint8_t> hhea(36, 0);
    hhea[0] = 0; hhea[1] = 1; hhea[2] = 0; hhea[3] = 0;
    hhea[4] = 0x03; hhea[5] = 0x20;
    hhea[6] = 0xFF; hhea[7] = 0x38;
    hhea[34] = 0; hhea[35] = 3;

    std::vector<std::uint8_t> hmtx;
    put_u16(hmtx, 500); put_i16(hmtx, 0);
    put_u16(hmtx, 600); put_i16(hmtx, 0);
    put_u16(hmtx, 600); put_i16(hmtx, 0);

    std::vector<std::uint8_t> maxp;
    put_u32(maxp, 0x00005000);
    put_u16(maxp, 3);

    // cmap format 4：'A'(0x41)→1、'B'(0x42)→2、哨兵。
    std::vector<std::uint8_t> sub4;
    put_u16(sub4, 4);
    put_u16(sub4, 40);
    put_u16(sub4, 0);
    put_u16(sub4, 6);
    put_u16(sub4, 12);
    put_u16(sub4, 2);
    put_u16(sub4, 0);
    put_u16(sub4, 0x41);
    put_u16(sub4, 0x42);
    put_u16(sub4, 0xFFFF);
    put_u16(sub4, 0);
    put_u16(sub4, 0x41);
    put_u16(sub4, 0x42);
    put_u16(sub4, 0xFFFF);
    put_i16(sub4, static_cast<std::int16_t>(1 - 0x41));
    put_i16(sub4, static_cast<std::int16_t>(2 - 0x42));
    put_i16(sub4, 1);
    put_u16(sub4, 0); put_u16(sub4, 0); put_u16(sub4, 0);
    std::vector<std::uint8_t> cmap;
    put_u16(cmap, 0);
    put_u16(cmap, 1);
    put_u16(cmap, 3);
    put_u16(cmap, 1);
    put_u32(cmap, 12);
    cmap.insert(cmap.end(), sub4.begin(), sub4.end());

    std::vector<std::pair<std::uint32_t, std::vector<std::uint8_t>>> tables = {
        {tag4('c', 'm', 'a', 'p'), cmap}, {tag4('g', 'l', 'y', 'f'), glyf},
        {tag4('h', 'e', 'a', 'd'), head}, {tag4('h', 'h', 'e', 'a'), hhea},
        {tag4('h', 'm', 't', 'x'), hmtx}, {tag4('l', 'o', 'c', 'a'), loca},
        {tag4('m', 'a', 'x', 'p'), maxp},
    };
    return pack_font(std::move(tables));
}

/// CFF2 可变字体夹具（与 test_font_cff2.cpp 同构，复用合成 TTF 的 cmap/head/
/// hhea/hmtx/maxp，仅把轮廓换成 CFF2 + fvar(wght 100..900 默认 400)）：
/// 'A' 的 CharString 用 blend [200, 100, 1] → x = 200 + scalar*100；
/// wght=900（scalar=1）时轮廓外接框 x∈[300,500]，默认 400 时 x∈[200,400]。
inline void cff2_number16(std::vector<std::uint8_t>& out, std::int16_t v) {
    out.push_back(28);
    put_i16(out, v);
}

inline void cff2_dict_int(std::vector<std::uint8_t>& out, std::uint32_t v) {
    out.push_back(29);
    put_u32(out, v);
}

inline void cff2_append_index(std::vector<std::uint8_t>& out,
                              const std::vector<std::vector<std::uint8_t>>& items) {
    put_u32(out, static_cast<std::uint32_t>(items.size()));
    if (items.empty()) {
        return;
    }
    out.push_back(1);  // offSize
    std::uint32_t offset = 1;
    for (const auto& item : items) {
        out.push_back(static_cast<std::uint8_t>(offset));
        offset += static_cast<std::uint32_t>(item.size());
    }
    out.push_back(static_cast<std::uint8_t>(offset));
    for (const auto& item : items) {
        out.insert(out.end(), item.begin(), item.end());
    }
}

inline std::vector<std::uint8_t> cff2_varstore() {
    std::vector<std::uint8_t> store;
    put_u16(store, 1); put_u32(store, 12); put_u16(store, 1); put_u32(store, 22);
    put_u16(store, 1); put_u16(store, 1);
    put_i16(store, 0); put_i16(store, 16384); put_i16(store, 16384);
    put_u16(store, 1); put_u16(store, 1); put_u16(store, 1); put_u16(store, 0);
    put_i16(store, 200);
    std::vector<std::uint8_t> out;
    put_u16(out, static_cast<std::uint16_t>(store.size()));
    out.insert(out.end(), store.begin(), store.end());
    return out;
}

inline std::vector<std::uint8_t> cff2_charstring() {
    std::vector<std::uint8_t> cs;
    // blend: [200, 100, 1] -> 200 + scalar * 100
    cff2_number16(cs, 200);
    cff2_number16(cs, 100);
    cff2_number16(cs, 1);
    cs.push_back(16);  // blend
    cff2_number16(cs, 0);
    cs.push_back(21);  // rmoveto
    const std::int16_t lines[8] = {200, 0, 0, 200, -200, 0, 0, -200};
    for (std::int16_t v : lines) {
        cff2_number16(cs, v);
    }
    cs.push_back(5);   // rlineto
    cs.push_back(14);  // endchar
    return cs;
}

inline std::vector<std::uint8_t> cff2_table() {
    std::vector<std::uint8_t> top;
    cff2_dict_int(top, 0);  // CharStrings offset patch
    top.push_back(17);
    cff2_dict_int(top, 0);  // FDArray offset patch
    top.push_back(12); top.push_back(36);
    cff2_dict_int(top, 0);  // VarStore offset patch
    top.push_back(24);

    std::vector<std::uint8_t> cff;
    cff.push_back(2); cff.push_back(0); cff.push_back(5);
    put_u16(cff, static_cast<std::uint16_t>(top.size()));
    cff.insert(cff.end(), top.begin(), top.end());
    cff2_append_index(cff, {});  // empty GlobalSubrINDEX
    const std::vector<std::uint8_t> cs = cff2_charstring();
    const std::size_t cs_off = cff.size();
    cff2_append_index(cff, {{}, {cs}, {}});
    std::vector<std::uint8_t> fd_dict;
    cff2_dict_int(fd_dict, 0); cff2_dict_int(fd_dict, 0); fd_dict.push_back(18);
    const std::size_t fd_off = cff.size();
    cff2_append_index(cff, {{fd_dict}});
    const std::size_t var_off = cff.size();
    const std::vector<std::uint8_t> var_store = cff2_varstore();
    cff.insert(cff.end(), var_store.begin(), var_store.end());

    auto patch = [&](std::size_t at, std::uint32_t value) {
        for (std::size_t i = 0; i < 4; ++i) {
            cff[at + i] = static_cast<std::uint8_t>(value >> (8 * (3 - i)));
        }
    };
    patch(5 + 1, static_cast<std::uint32_t>(cs_off));
    patch(5 + 7, static_cast<std::uint32_t>(fd_off));
    patch(5 + 14, static_cast<std::uint32_t>(var_off));
    return cff;
}

inline std::vector<std::uint8_t> build_cff2_variable_font() {
    auto tables = unpack_font(build_font());
    tables.erase(std::remove_if(tables.begin(), tables.end(),
                                [](const auto& e) {
                                    return e.first == tag4('g', 'l', 'y', 'f') ||
                                           e.first == tag4('l', 'o', 'c', 'a');
                                }),
                 tables.end());
    tables.emplace_back(tag4('f', 'v', 'a', 'r'), build_fvar());
    tables.emplace_back(tag4('C', 'F', 'F', '2'), cff2_table());
    return pack_font(std::move(tables), 0x4F54544Fu);  // 'OTTO'
}

}  // namespace termchart::testing
