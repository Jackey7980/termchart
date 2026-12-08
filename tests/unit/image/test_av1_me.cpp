// AV1 整数运动搜索单测。
#include <array>
#include <cstdint>

#include <doctest.h>

#include "src/media/encoder/av1/rdo/rdo.hpp"

namespace av1 = termchart::media::encoder::av1;

TEST_CASE("av1 me: 8x8 整数运动搜索找到平移向量") {
    constexpr int kRefW = 32, kRefH = 32;
    std::array<std::uint8_t, kRefW * kRefH> ref{};
    for (int y = 0; y < kRefH; ++y)
        for (int x = 0; x < kRefW; ++x)
            ref[static_cast<std::size_t>(y) * static_cast<std::size_t>(kRefW) +
                static_cast<std::size_t>(x)] =
                static_cast<std::uint8_t>((x * 7 + y * 13) & 255);

    std::array<std::uint8_t, 64> cur{};
    const int bx = 10, by = 6;
    for (int y = 0; y < 8; ++y)
        for (int x = 0; x < 8; ++x)
            cur[static_cast<std::size_t>(y) * 8 + static_cast<std::size_t>(x)] =
                ref[static_cast<std::size_t>(by + y) * static_cast<std::size_t>(kRefW) +
                    static_cast<std::size_t>(bx) + static_cast<std::size_t>(x)];

    // ref 视图从 (8,8) 开始，当前块真实来自 (10,6)，MV = (+2, -2)。
    const std::uint8_t* view = ref.data() + 8 * kRefW + 8;
    const auto best = av1::av1_me_search_8x8(cur.data(), 8, view, kRefW,
                                             8, 8, kRefW, kRefH, 4);
    CHECK(best.found);
    CHECK(best.mv_x == 2);
    CHECK(best.mv_y == -2);
    CHECK(best.sad == 0);
}
