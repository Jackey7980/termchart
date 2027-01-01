// test_table_edit_transform.cpp —— L06 字体写侧：表级编辑（P6）
#include <doctest.h>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

#include "src/font/parse/sfnt_reader.hpp"
#include "termchart/core/error.hpp"
#include "termchart/font/transform/font_validate.hpp"
#include "termchart/font/transform/sfnt_writer.hpp"
#include "termchart/font/transform/table_edit.hpp"
#include "unit/font/p6_fixture.hpp"
#include "unit/font/synthetic_font.hpp"

namespace {

using termchart::ErrorCode;
using termchart::font::transform::find_table;
using termchart::font::transform::font_tag;
using termchart::font::transform::load_face;
using termchart::font::transform::remove_table;
using termchart::font::transform::rename_family;
using termchart::font::transform::replace_table;
using termchart::font::transform::save_face;
using termchart::font::transform::SfntFace;
using termchart::font::transform::validate_font;
using termchart::testing::build_font;
using termchart::testing::build_font_full;
using termchart::testing::tag4;

std::uint16_t be16(const std::vector<std::uint8_t>& v, std::size_t at) {
    return static_cast<std::uint16_t>((v[at] << 8) | v[at + 1]);
}

/// name 表记录视图（只做测试断言用的最小解析）。
struct NameRec {
    std::uint16_t platform = 0;
    std::uint16_t encoding = 0;
    std::uint16_t lang = 0;
    std::uint16_t id = 0;
    std::vector<std::uint8_t> bytes{};
};

std::vector<NameRec> parse_name(const std::vector<std::uint8_t>& data) {
    REQUIRE(data.size() >= 6);
    REQUIRE(be16(data, 0) == 0);  // format 0
    const std::uint16_t count = be16(data, 2);
    const std::uint16_t string_off = be16(data, 4);
    std::vector<NameRec> out;
    for (std::uint16_t i = 0; i < count; ++i) {
        const std::size_t rec = 6 + 12u * i;
        NameRec r;
        r.platform = be16(data, rec);
        r.encoding = be16(data, rec + 2);
        r.lang = be16(data, rec + 4);
        r.id = be16(data, rec + 6);
        const std::uint16_t len = be16(data, rec + 8);
        const std::uint16_t off = be16(data, rec + 10);
        REQUIRE(static_cast<std::size_t>(string_off) + off + len <= data.size());
        r.bytes.assign(data.begin() + string_off + off,
                       data.begin() + string_off + off + len);
        out.push_back(std::move(r));
    }
    return out;
}

const NameRec* find_record(const std::vector<NameRec>& records, std::uint16_t platform,
                           std::uint16_t encoding, std::uint16_t id) {
    const auto it = std::find_if(records.begin(), records.end(),
                                 [&](const NameRec& r) {
                                     return r.platform == platform &&
                                            r.encoding == encoding && r.id == id;
                                 });
    return it == records.end() ? nullptr : &*it;
}

}  // namespace

TEST_CASE("font/table_edit: load/save 往返与 find/replace/remove") {
    const auto bytes = build_font_full();
    auto face = load_face(bytes.data(), bytes.size());
    REQUIRE(face.has_value());
    CHECK(face->flavor == 0x00010000u);
    CHECK(face->tables.size() == 10);  // build_font_full：7 基础表 + name/OS/2/post
    CHECK(find_table(*face, font_tag("cmap")) != nullptr);
    CHECK(find_table(*face, font_tag("kern")) == nullptr);

    // replace：替换 maxp（内容变化，tag 不变）。
    std::vector<std::uint8_t> new_maxp = find_table(*face, font_tag("maxp"))->data;
    new_maxp.resize(new_maxp.size() + 4, 0xAB);
    REQUIRE(replace_table(*face, font_tag("maxp"), new_maxp) == ErrorCode::Ok);
    // replace 追加：kern 不存在 → 追加。
    std::vector<std::uint8_t> kern{0x00, 0x00, 0x00, 0x01};
    REQUIRE(replace_table(*face, font_tag("kern"), kern) == ErrorCode::Ok);
    // remove：删掉刚加的 kern。
    REQUIRE(remove_table(*face, font_tag("kern")) == ErrorCode::Ok);
    // save → 重新加载 → maxp 长度生效。
    auto saved = save_face(*face);
    REQUIRE(saved.has_value());
    auto reloaded = load_face(saved->data(), saved->size());
    REQUIRE(reloaded.has_value());
    const auto* maxp = find_table(*reloaded, font_tag("maxp"));
    REQUIRE(maxp != nullptr);
    CHECK(maxp->data.size() == new_maxp.size());
    const auto validation = validate_font(saved->data(), saved->size());
    CHECK_FALSE(validation.has_errors());

    // 负例。
    CHECK(replace_table(*face, 0, {0x01}) == ErrorCode::InvalidArgument);
    CHECK(replace_table(*face, font_tag("hhea"), {}) == ErrorCode::InvalidArgument);
    CHECK(remove_table(*face, font_tag("DSIG")) == ErrorCode::InvalidArgument);
}

TEST_CASE("font/table_edit: rename_family 替换家族相关记录并保留其余记录") {
    const auto bytes = build_font_full();
    auto face = load_face(bytes.data(), bytes.size());
    REQUIRE(face.has_value());
    // build_font 没有 name 表 → rename_family 新建最小 name 表。
    REQUIRE(rename_family(*face, "Noto Test") == ErrorCode::Ok);
    auto saved = save_face(*face);
    REQUIRE(saved.has_value());
    const auto validation = validate_font(saved->data(), saved->size());
    CHECK_FALSE(validation.has_errors());
    auto reloaded = load_face(saved->data(), saved->size());
    REQUIRE(reloaded.has_value());
    const auto* name = find_table(*reloaded, font_tag("name"));
    REQUIRE(name != nullptr);
    const auto records = parse_name(name->data);
    // Windows (3,1) 与 Mac (1,0) 各一组 nameID 1/4/6。
    const NameRec* win_family = find_record(records, 3, 1, 1);
    REQUIRE(win_family != nullptr);
    // UTF-16BE："Noto Test" → N o t o ␣ T e s t，每字节前导 0x00。
    const std::vector<std::uint8_t> expect_win = {0x00, 'N', 0x00, 'o', 0x00, 't', 0x00, 'o',
                                                  0x00, ' ', 0x00, 'T', 0x00, 'e', 0x00, 's',
                                                  0x00, 't'};
    CHECK(win_family->bytes == expect_win);
    const NameRec* mac_family = find_record(records, 1, 0, 1);
    REQUIRE(mac_family != nullptr);
    CHECK(mac_family->bytes == std::vector<std::uint8_t>{'N', 'o', 't', 'o', ' ', 'T', 'e', 's', 't'});
    const NameRec* win_ps = find_record(records, 3, 1, 6);
    REQUIRE(win_ps != nullptr);
    // ps 名 = sanitize(family) + "-" + sanitize(subfamily 缺省 Regular)。
    CHECK(win_ps->bytes ==
          std::vector<std::uint8_t>{0x00, 'N', 0x00, 'o', 0x00, 't', 0x00, 'o', 0x00, '-',
                                    0x00, 'T', 0x00, 'e', 0x00, 's', 0x00, 't', 0x00, '-',
                                    0x00, 'R', 0x00, 'e', 0x00, 'g', 0x00, 'u', 0x00, 'l',
                                    0x00, 'a', 0x00, 'r'});
}

TEST_CASE("font/table_edit: rename_family 保留非家族记录并重算 full/PostScript") {
    const auto bytes = build_font_full();
    auto face = load_face(bytes.data(), bytes.size());
    REQUIRE(face.has_value());
    // 先手工造一份带 nameID 2（subfamily）与 nameID 9（designer）的 name 表。
    std::vector<std::uint8_t> name;
    const auto put_u16v = [&name](std::uint16_t v) {
        name.push_back(static_cast<std::uint8_t>(v >> 8));
        name.push_back(static_cast<std::uint8_t>(v & 0xFF));
    };
    const std::vector<std::uint8_t> subfamily_utf16 = {0x00, 'B', 0x00, 'o', 0x00, 'l', 0x00, 'd'};
    const std::vector<std::uint8_t> designer_ascii = {'D', 'e', 's', 'i', 'g', 'n', 'e', 'r'};
    put_u16v(0);                       // format
    put_u16v(2);                       // count
    put_u16v(static_cast<std::uint16_t>(6 + 24));  // stringOffset
    put_u16v(3); put_u16v(1); put_u16v(0x0409); put_u16v(2);
    put_u16v(static_cast<std::uint16_t>(subfamily_utf16.size())); put_u16v(0);
    put_u16v(1); put_u16v(0); put_u16v(0); put_u16v(9);
    put_u16v(static_cast<std::uint16_t>(designer_ascii.size())); put_u16v(static_cast<std::uint16_t>(subfamily_utf16.size()));
    name.insert(name.end(), subfamily_utf16.begin(), subfamily_utf16.end());
    name.insert(name.end(), designer_ascii.begin(), designer_ascii.end());
    REQUIRE(replace_table(*face, font_tag("name"), name) == ErrorCode::Ok);

    REQUIRE(rename_family(*face, "Renamed") == ErrorCode::Ok);
    auto saved = save_face(*face);
    REQUIRE(saved.has_value());
    auto reloaded = load_face(saved->data(), saved->size());
    REQUIRE(reloaded.has_value());
    const auto* name_out = find_table(*reloaded, font_tag("name"));
    REQUIRE(name_out != nullptr);
    const auto records = parse_name(name_out->data);
    // subfamily 记录保留（Bold）。
    const NameRec* sub = find_record(records, 3, 1, 2);
    REQUIRE(sub != nullptr);
    CHECK(sub->bytes == subfamily_utf16);
    // designer 记录保留（原样 ASCII）。
    const NameRec* designer = find_record(records, 1, 0, 9);
    REQUIRE(designer != nullptr);
    CHECK(designer->bytes == designer_ascii);
    // full name = family + " " + subfamily；PostScript 名安全化。
    const NameRec* win_full = find_record(records, 3, 1, 4);
    REQUIRE(win_full != nullptr);
    const std::vector<std::uint8_t> expect_full = {0x00, 'R', 0x00, 'e', 0x00, 'n', 0x00, 'a',
                                                   0x00, 'm', 0x00, 'e', 0x00, 'd', 0x00, ' ',
                                                   0x00, 'B', 0x00, 'o', 0x00, 'l', 0x00, 'd'};
    CHECK(win_full->bytes == expect_full);
    const NameRec* win_ps = find_record(records, 3, 1, 6);
    REQUIRE(win_ps != nullptr);
    CHECK(win_ps->bytes ==
          std::vector<std::uint8_t>{0x00, 'R', 0x00, 'e', 0x00, 'n', 0x00, 'a', 0x00, 'm',
                                    0x00, 'e', 0x00, 'd', 0x00, '-', 0x00, 'B', 0x00, 'o',
                                    0x00, 'l', 0x00, 'd'});
}

TEST_CASE("font/table_edit: 负例——空家族名 / 非法 UTF-8 / 坏 name 表") {
    const auto bytes = build_font_full();
    auto face = load_face(bytes.data(), bytes.size());
    REQUIRE(face.has_value());
    CHECK(rename_family(*face, "") == ErrorCode::InvalidArgument);
    std::string bad_utf8;
    bad_utf8.push_back(static_cast<char>(0xFF));
    CHECK(rename_family(*face, bad_utf8) == ErrorCode::InvalidArgument);

    // 坏 name 表：格式非 0。
    std::vector<std::uint8_t> bad_name{0x00, 0x01, 0x00, 0x00, 0x00, 0x06};
    REQUIRE(replace_table(*face, font_tag("name"), bad_name) == ErrorCode::Ok);
    CHECK(rename_family(*face, "X") == ErrorCode::ParseError);
    // 坏 name 表：记录数声明越界。
    std::vector<std::uint8_t> truncated{0x00, 0x00, 0x00, 0x63, 0x00, 0x06};
    REQUIRE(replace_table(*face, font_tag("name"), truncated) == ErrorCode::Ok);
    CHECK(rename_family(*face, "X") == ErrorCode::ParseError);
}
