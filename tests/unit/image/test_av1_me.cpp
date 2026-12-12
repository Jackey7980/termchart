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

    // 搜索基点取参考帧的 (8,8)：函数约定传整帧首地址 + 绝对坐标
    // （ref_left/ref_top 是帧内坐标，inter_encoder 也这样调用），
    // 不能传已偏移到 (8,8) 的视图再传 8/8，那会重复偏移一次。
    // 当前块真实来自 (10,6)，故 MV = (+2, -2)。
    const auto best = av1::av1_me_search_8x8(cur.data(), 8, ref.data(), kRefW,
                                             8, 8, kRefW, kRefH, 4);
    CHECK(best.found);
    CHECK(best.mv_x == 2);
    CHECK(best.mv_y == -2);
    CHECK(best.sad == 0);
}
