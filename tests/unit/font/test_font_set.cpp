// test_font_set.cpp —— 覆盖优先字体链
//
// 断言的重点不是"能存进去"，而是三条会静默出错的语义：
//   * 无效字体不入链（否则 resolve 会拿到空字体）；
//   * 同一 identity 不重复入链（否则缓存键含重复项、指纹每次都变）；
//   * resolve 按链序取**第一个**覆盖者（顺序即优先级，不做字体打分）。
#include <doctest.h>

#include <cstdint>
#include <vector>

#include "termchart/font/font_face.hpp"
#include "termchart/font/font_set.hpp"
#include "unit/font/synthetic_font.hpp"

namespace {

using termchart::font::FontFace;
using termchart::font::FontSet;
using termchart::testing::build_font;

FontFace make_face() {
    const std::vector<std::uint8_t> bytes = build_font();
    auto face = FontFace::from_memory(bytes.data(), bytes.size());
    REQUIRE(face.has_value());
    return std::move(*face);
}

}  // namespace

TEST_CASE("font/set: 空链的查询全部安全且返回空") {
    FontSet set;
    CHECK(set.empty());
    CHECK(set.size() == 0);
    CHECK_FALSE(set.primary().valid());
    CHECK(set.resolve(U'A') == nullptr);
    CHECK(set.resolve_or_primary(U'A') == nullptr);
    CHECK(set.at(3).identity() == 0);  // 越界取到静态空字体，不崩
}

TEST_CASE("font/set: 无效字体与重复字体都被忽略") {
    FontSet set;
    set.add_fallback(FontFace{});  // 空字体
    CHECK(set.empty());

    const FontFace face = make_face();
    set.set_primary(face);
    CHECK(set.size() == 1);
    set.add_fallback(face);        // 同一 identity（拷贝共享 impl）
    CHECK(set.size() == 1);

    set.add_fallback(FontFace{});
    CHECK(set.size() == 1);
}

TEST_CASE("font/set: 覆盖解析按链序取第一个命中") {
    FontSet set;
    const FontFace primary = make_face();
    const FontFace fallback = make_face();  // 独立加载 → 不同 identity、同样覆盖 'A'
    set.set_primary(primary);
    set.add_fallback(fallback);
    REQUIRE(set.size() == 2);

    const FontFace* hit = set.resolve(U'A');
    REQUIRE(hit != nullptr);
    CHECK(hit->identity() == primary.identity());
    CHECK(hit == &set.at(0));

    // 'Z' 两个字体都没有 → resolve 空，resolve_or_primary 退回主字体画 .notdef
    CHECK(set.resolve(U'Z') == nullptr);
    const FontFace* fallback_hit = set.resolve_or_primary(U'Z');
    REQUIRE(fallback_hit != nullptr);
    CHECK(fallback_hit->identity() == primary.identity());
}

TEST_CASE("font/set: 指纹随链变化，换主字体时去重同 identity 的后备") {
    FontSet set;
    const FontFace first = make_face();
    const FontFace second = make_face();

    set.set_primary(first);
    const std::uint64_t single = set.fingerprint();
    CHECK(single == set.fingerprint());  // 不变则稳定

    set.add_fallback(second);
    const std::uint64_t chained = set.fingerprint();
    CHECK(chained != single);            // 链变了 → 缓存键必须变

    // second 升为主字体：原后备里的 second 是同一 identity，应被去掉而不是重复。
    set.set_primary(second);
    CHECK(set.size() == 1);
    CHECK(set.primary().identity() == second.identity());
    CHECK(set.fingerprint() != chained);

    set.clear();
    CHECK(set.empty());
    CHECK(set.fingerprint() == FontSet{}.fingerprint());
}
