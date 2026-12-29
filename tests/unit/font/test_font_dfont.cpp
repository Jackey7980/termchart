// test_font_dfont.cpp —— Mac dfont 资源叉容器单测：程序内合成容器 + 内嵌 sfnt。

#include <doctest.h>

#include <cstdint>
#include <vector>

#include "src/font/parse/dfont_font.hpp"
#include "src/font/parse/font_loader.hpp"
#include "termchart/core/error.hpp"
#include "unit/font/synthetic_font.hpp"

using termchart::ErrorCode;
using termchart::font::parse::LoadOptions;
using termchart::font::parse::detail::extract_dfont_font;
using termchart::font::parse::detail::load_font;
using termchart::font::parse::detail::looks_like_dfont;

namespace {

using Bytes = std::vector<std::uint8_t>;

void put16(Bytes& b, std::uint32_t v) {
    b.push_back(static_cast<std::uint8_t>((v >> 8) & 0xFF));
    b.push_back(static_cast<std::uint8_t>(v & 0xFF));
}
void put32(Bytes& b, std::uint32_t v) {
    b.push_back(static_cast<std::uint8_t>((v >> 24) & 0xFF));
    b.push_back(static_cast<std::uint8_t>((v >> 16) & 0xFF));
    b.push_back(static_cast<std::uint8_t>((v >> 8) & 0xFF));
    b.push_back(static_cast<std::uint8_t>(v & 0xFF));
}
void put16at(Bytes& b, std::size_t at, std::uint32_t v) {
    b[at] = static_cast<std::uint8_t>((v >> 8) & 0xFF);
    b[at + 1] = static_cast<std::uint8_t>(v & 0xFF);
}
void put32at(Bytes& b, std::size_t at, std::uint32_t v) {
    b[at] = static_cast<std::uint8_t>((v >> 24) & 0xFF);
    b[at + 1] = static_cast<std::uint8_t>((v >> 16) & 0xFF);
    b[at + 2] = static_cast<std::uint8_t>((v >> 8) & 0xFF);
    b[at + 3] = static_cast<std::uint8_t>(v & 0xFF);
}

struct Resource {
    std::uint32_t type = 0x73666E74u;  // 'sfnt'
    std::uint16_t id = 0;
    Bytes bytes;
};

// 合成最小资源叉：header(16) + data 区 + map 区。
Bytes build_dfont(const std::vector<Resource>& resources) {
    Bytes data;
    std::vector<std::uint32_t> relOffsets;
    for (const Resource& r : resources) {
        relOffsets.push_back(static_cast<std::uint32_t>(data.size()));
        put32(data, static_cast<std::uint32_t>(r.bytes.size()));
        data.insert(data.end(), r.bytes.begin(), r.bytes.end());
    }

    Bytes map;
    map.resize(28, 0);
    put16at(map, 24, 28);  // typeListOffset
    const std::size_t typeListRel = 28;
    // 单 type 目录：numTypes-1=0，条目 {type, count-1, refListOffset}
    put16(map, static_cast<std::uint32_t>(resources.size() - 1));
    const std::size_t typeEntryAt = map.size();
    put32(map, resources[0].type);
    put16(map, static_cast<std::uint32_t>(resources.size() - 1));
    put16(map, 10);  // refListOffset（相对 type list 起点；2 + 8）
    const std::size_t refListRel = typeListRel + 10;
    while (map.size() < refListRel) map.push_back(0);
    for (std::size_t i = 0; i < resources.size(); ++i) {
        put16(map, resources[i].id);
        put16(map, 0xFFFF);  // nameOffset：无名字
        map.push_back(0);    // attr
        map.push_back(static_cast<std::uint8_t>((relOffsets[i] >> 16) & 0xFF));
        map.push_back(static_cast<std::uint8_t>((relOffsets[i] >> 8) & 0xFF));
        map.push_back(static_cast<std::uint8_t>(relOffsets[i] & 0xFF));
        put32(map, 0);  // handle
    }
    (void)typeEntryAt;
    put16at(map, 26, static_cast<std::uint32_t>(map.size()));  // nameListOffset

    const std::uint32_t dataOffset = 16;
    const std::uint32_t dataLength = static_cast<std::uint32_t>(data.size());
    const std::uint32_t mapOffset = dataOffset + dataLength;
    const std::uint32_t mapLength = static_cast<std::uint32_t>(map.size());

    Bytes header;
    put32(header, dataOffset);
    put32(header, mapOffset);
    put32(header, dataLength);
    put32(header, mapLength);
    // map 头 16 字节为文件头拷贝
    for (std::size_t i = 0; i < 16; ++i) map[i] = header[i];

    Bytes out = header;
    out.insert(out.end(), data.begin(), data.end());
    out.insert(out.end(), map.begin(), map.end());
    return out;
}

}  // namespace

TEST_CASE("dfont：合成资源叉提取内嵌 sfnt 并分发加载") {
    const Bytes font = termchart::testing::build_font();
    const Bytes dfont = build_dfont({{0x73666E74u, 0, font}});
    REQUIRE(looks_like_dfont(dfont.data(), dfont.size()));

    auto res = extract_dfont_font(dfont.data(), dfont.size(), 0);
    REQUIRE(res.has_value());
    CHECK(*res == font);
    CHECK(!extract_dfont_font(dfont.data(), dfont.size(), 1).has_value());
    CHECK(extract_dfont_font(dfont.data(), dfont.size(), 1).error() == ErrorCode::OutOfRange);

    auto loaded = load_font(dfont.data(), dfont.size(), LoadOptions{});
    REQUIRE(loaded.has_value());
    CHECK(loaded.value().backend->valid());
    CHECK(loaded.value().backend->format_name() == "dfont");
    CHECK(loaded.value().backend->glyph_index('A') == 1);
}

TEST_CASE("dfont：多个资源按 id 升序编号") {
    const Bytes f1 = termchart::testing::build_font();
    Bytes f2 = f1;
    f2.push_back(0);  // 仅用于区分字节流身份
    const Bytes dfont = build_dfont({{0x73666E74u, 7, f1}, {0x73666E74u, 2, f2}});
    REQUIRE(looks_like_dfont(dfont.data(), dfont.size()));
    auto r0 = extract_dfont_font(dfont.data(), dfont.size(), 0);
    auto r1 = extract_dfont_font(dfont.data(), dfont.size(), 1);
    REQUIRE(r0.has_value());
    REQUIRE(r1.has_value());
    CHECK(*r0 == f2);
    CHECK(*r1 == f1);
}

TEST_CASE("dfont：非字体资源与坏结构错误语义") {
    const Bytes font = termchart::testing::build_font();
    // 只有图标资源 → 不算 dfont，提取返回 Unsupported
    Bytes non_font(64, 0);
    put32at(non_font, 0, 16);
    put32at(non_font, 4, 32);
    put32at(non_font, 8, 16);
    put32at(non_font, 12, 24);
    // map 位于 32，typeListOffset=28 超出 24 字节映射 → 不是 dfont
    CHECK(!looks_like_dfont(non_font.data(), non_font.size()));
    CHECK(!extract_dfont_font(non_font.data(), non_font.size(), 0).has_value());

    const Bytes dfont = build_dfont({{0x73666E74u, 3, font}});
    CHECK(!looks_like_dfont(dfont.data(), 8));  // 截断头
    Bytes bad = dfont;
    put32at(bad, 4, static_cast<std::uint32_t>(bad.size() - 2));  // mapOffset 越界
    CHECK(!looks_like_dfont(bad.data(), bad.size()));
    CHECK(extract_dfont_font(bad.data(), bad.size(), 0).error() == ErrorCode::ParseError);
    // 数据区长度被改小：资源长度超出数据区 → ParseError
    Bytes cut = dfont;
    put32at(cut, 8, 8);  // dataLength 缩小
    auto cut_res = extract_dfont_font(cut.data(), cut.size(), 0);
    CHECK_FALSE(cut_res.has_value());
    CHECK(cut_res.error() == ErrorCode::ParseError);
}
