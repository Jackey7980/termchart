// font_fuzz_seeds.hpp —— 字体层 fuzz 共享种子（tests/fuzz 私有，不进库）
//
// 种子全部由程序合成，不读磁盘：
//   * 合法 TTF（空字形/简单字形/复合字形/点匹配/可变字体）来自 tests/unit/font 夹具；
//   * WOFF / WOFF2（变换版 glyf/loca）/ OTF-CFF 由公开写侧 API 现场写出，覆盖容器嗅探
//     与变换版 WOFF2 解码；
//   * BDF / PCF 手写最小夹具；Type1 给一个可进入嗅探分支的前缀骨架；
//   * 每个合法种子再派生结构感知变异（截断到头部/目录/中点、关键偏移位翻转、尾部追加），
//     这是真实 bug 的高发区（坏 loca / 坏表目录 / 截断尾表）。
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "termchart/font/transform/font_convert.hpp"
#include "termchart/font/transform/ttx.hpp"
#include "termchart/font/transform/woff_writer.hpp"
#include "unit/font/p6_fixture.hpp"
#include "unit/font/synthetic_font.hpp"

namespace fuzz_font {

inline void le16(std::vector<std::uint8_t>& v, std::uint16_t x) {
    v.push_back(static_cast<std::uint8_t>(x));
    v.push_back(static_cast<std::uint8_t>(x >> 8));
}

inline void le32(std::vector<std::uint8_t>& v, std::uint32_t x) {
    v.push_back(static_cast<std::uint8_t>(x));
    v.push_back(static_cast<std::uint8_t>(x >> 8));
    v.push_back(static_cast<std::uint8_t>(x >> 16));
    v.push_back(static_cast<std::uint8_t>(x >> 24));
}

inline void pcf_toc(std::vector<std::uint8_t>& v, std::uint32_t type, std::uint32_t size,
                    std::uint32_t offset) {
    le32(v, type);
    le32(v, 0);
    le32(v, size);
    le32(v, offset);
}

inline void pcf_metric(std::vector<std::uint8_t>& v, std::int16_t lsb, std::int16_t width,
                       std::int16_t ascent) {
    le16(v, static_cast<std::uint16_t>(lsb));
    le16(v, 0);
    le16(v, static_cast<std::uint16_t>(width));
    le16(v, static_cast<std::uint16_t>(ascent));
    le16(v, 0);
    le16(v, 0);
}

// 最小合法 PCF（3 表：METRICS/BITMAPS/ENCODINGS），与 tests/unit/font/test_font_pcf.cpp 同构。
inline std::vector<std::uint8_t> build_minimal_pcf() {
    std::vector<std::uint8_t> out;
    out.insert(out.end(), {0x01, 'f', 'c', 'p'});
    le32(out, 3);
    const std::uint32_t m_off = 8 + 48;
    const std::uint32_t b_off = m_off + 32;
    const std::uint32_t e_off = b_off + 52;
    pcf_toc(out, 1u << 2, 32, m_off);
    pcf_toc(out, 1u << 3, 52, b_off);
    pcf_toc(out, 1u << 5, 18, e_off);
    le32(out, 0);
    le32(out, 2);
    pcf_metric(out, 0, 8, 8);
    pcf_metric(out, 0, 4, 8);
    le32(out, 0);
    le32(out, 2);
    le32(out, 0);
    le32(out, 8);
    le32(out, 16);
    le32(out, 16);
    le32(out, 16);
    le32(out, 16);
    le32(out, 16);
    out.push_back(0x80);
    for (int i = 0; i < 7; ++i) out.push_back(0);
    for (int i = 0; i < 8; ++i) out.push_back(0);
    le32(out, 0);
    le16(out, 65);
    le16(out, 66);
    le16(out, 0);
    le16(out, 0);
    le16(out, 0);
    le16(out, 0);
    le16(out, 1);
    return out;
}

inline const char* minimal_bdf() {
    return "STARTFONT 2.1\n"
           "FONT -fuzz-bdf\n"
           "SIZE 16 75 75\n"
           "FONTBOUNDINGBOX 8 16 0 -2\n"
           "STARTPROPERTIES 2\n"
           "FONT_ASCENT 14\n"
           "FONT_DESCENT 2\n"
           "ENDPROPERTIES\n"
           "CHARS 1\n"
           "STARTCHAR A\n"
           "ENCODING 65\n"
           "SWIDTH 500 0\n"
           "DWIDTH 8 0\n"
           "BBX 8 2 0 0\n"
           "BITMAP\n"
           "80\n"
           "80\n"
           "ENDCHAR\n"
           "ENDFONT\n";
}

inline std::vector<std::uint8_t> bytes_of(const char* text) {
    const std::string s(text);
    return std::vector<std::uint8_t>(s.begin(), s.end());
}

// 结构感知变异：合法种子 + 截断（头/目录/半程/去尾） + 关键偏移位翻转 + 尾部追加。
inline void push_mutated(std::vector<std::string>& out, const std::vector<std::uint8_t>& base) {
    if (base.empty()) {
        return;
    }
    out.emplace_back(base.begin(), base.end());
    if (base.size() > 24) {
        out.emplace_back(base.begin(), base.begin() + 12);
        out.emplace_back(base.begin(),
                         base.begin() + static_cast<std::ptrdiff_t>(base.size() / 2));
        out.emplace_back(base.begin(), base.end() - 4);
    }
    for (const std::size_t pos : {std::size_t{0}, std::size_t{4}, std::size_t{8},
                                  base.size() / 4, base.size() / 2, base.size() - 1}) {
        if (pos >= base.size()) {
            continue;
        }
        std::string mut(base.begin(), base.end());
        mut[pos] = static_cast<char>(static_cast<unsigned char>(mut[pos]) ^ 0x5Au);
        out.push_back(std::move(mut));
    }
    std::string tail(base.begin(), base.end());
    tail.append("fuzz");
    out.push_back(std::move(tail));
}

// 合法字体字节 + 派生容器的变异种子集合（供解析/写侧 fuzz 共用）。
inline std::vector<std::string> valid_font_seeds() {
    namespace tf = termchart::font::transform;
    std::vector<std::string> out;
    std::vector<std::vector<std::uint8_t>> bases;
    bases.push_back(termchart::testing::build_font());
    bases.push_back(termchart::testing::build_font_full());
    bases.push_back(termchart::testing::build_variable_font());
    bases.push_back(termchart::testing::build_variable_font_full());
    bases.push_back(termchart::testing::build_composite_vf());
    bases.push_back(termchart::testing::build_merge_font_b());
    bases.push_back(termchart::testing::build_point_match_font());
    const auto ttf = termchart::testing::build_font_full();
    if (const auto w = tf::to_woff(ttf.data(), ttf.size()); w.has_value()) {
        bases.push_back(*w);
    }
    if (const auto w2 = tf::to_woff2(ttf.data(), ttf.size()); w2.has_value()) {
        bases.push_back(*w2);
    }
    tf::ConvertRequest creq;
    creq.target = tf::OutlineFormat::Cff;
    if (const auto cff = tf::convert_font(ttf.data(), ttf.size(), creq); cff.has_value()) {
        bases.push_back(*cff);
    }
    for (const auto& b : bases) {
        push_mutated(out, b);
    }
    push_mutated(out, bytes_of(minimal_bdf()));
    push_mutated(out, build_minimal_pcf());
    // Type 1 嗅探前缀骨架（完整 PFA/PFB 加密夹具在单测；这里轻量覆盖嗅探分支）。
    push_mutated(out, bytes_of("%!PS-AdobeFont-1.0: Fuzz 1.0\n"
                               "/FontType 1 def\n/FontName /Fuzz def\n"
                               "/FontMatrix [0.001 0 0 0.001 0 0] def\n"));
    return out;
}

// TTX XML 种子：由合成字体 dump 出合法 XML，再派生截断/错闭合/坏 hex 等结构变异。
inline std::vector<std::string> ttx_xml_seeds() {
    namespace tf = termchart::font::transform;
    std::vector<std::string> out;
    const std::vector<std::vector<std::uint8_t>> fonts = {
        termchart::testing::build_font_full(),
        termchart::testing::build_merge_font_b(),
        termchart::testing::build_point_match_font(),
    };
    for (const auto& font : fonts) {
        const auto xml = tf::dump_ttx(font.data(), font.size());
        if (!xml.has_value()) {
            continue;
        }
        const std::string& s = *xml;
        out.push_back(s);
        if (s.size() > 40) {
            out.push_back(s.substr(0, s.size() / 3));
            out.push_back(s.substr(0, s.size() / 2));
            out.push_back(s.substr(0, s.size() - 8));
        }
        for (const std::size_t pos : {std::size_t{0}, s.size() / 4, s.size() / 2}) {
            if (pos < s.size()) {
                std::string mut = s;
                mut[pos] = static_cast<char>(static_cast<unsigned char>(mut[pos]) ^ 0x17u);
                out.push_back(std::move(mut));
            }
        }
    }
    out.emplace_back("<?xml version=\"1.0\"?><ttFont sfntVersion=\"0x00010000\"></ttFont>");
    out.emplace_back(
        "<?xml version=\"1.0\"?><ttFont sfntVersion=\"0x00010000\">"
        "<raw tag=\"glyf\"><hexdata>00 01 02 03</hexdata></raw></ttFont>");
    out.emplace_back("<ttFont sfntVersion=\"0x00010000\"><glyf><glyph id=\"0\"/></glyf></ttFont>");
    out.emplace_back("");
    out.emplace_back("not xml");
    return out;
}

}  // namespace fuzz_font
