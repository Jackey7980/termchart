#include "cdf_manager.hpp"

#include <cstdio>
#include <cstdlib>

#include "default_cdf.hpp"

namespace termchart::media::encoder::av1 {

void write_symbol(RangeEncoder& enc, const std::uint16_t* cdf, int n, int symbol) {
    enc.write_cdf(cdf, n, symbol);
}

void write_bool_adaptive(RangeEncoder& enc, const std::uint16_t* cdf, int bit) {
    // 帧头声明 disable_cdf_update=1 时解码端不演进，写端必须同步写静态概率。
    if (!enc.cdf_update_enabled()) {
        enc.write_bool(bit, cdf[0]);
        return;
    }
    auto& shadow = enc.cdf_shadow_bool(cdf);
    enc.write_bool(bit, shadow[0]);
    // dav1d msac.c 的布尔 CDF 特化：count 在 cdf[1]，不是 cdf[2]。
    const unsigned count = shadow[1];
    const int rate = 4 + static_cast<int>(count >> 4);
    if (bit)
        shadow[0] = static_cast<std::uint16_t>(shadow[0] + ((32768 - shadow[0]) >> rate));
    else
        shadow[0] = static_cast<std::uint16_t>(shadow[0] - (shadow[0] >> rate));
    shadow[1] = static_cast<std::uint16_t>(count + (count < 32));
}

unsigned read_symbol(RangeDecoder& dec, const std::uint16_t* cdf, int n) {
    if (n <= 1) return 0;
    return dec.decode_symbol(cdf, n);
}

void update_cdf(std::uint16_t* cdf, int n, unsigned symbol) {
    // n 是 dav1d 的 n_symbols（切分点数），合法符号为 0..n（共 n+1 个）。
    // 最大符号必须放行，否则 hi_tok 的 part==3 等最大符号不会更新 CDF。
    if (symbol > static_cast<unsigned>(n)) return;
    const unsigned count = cdf[n];
    // dav1d msac.c: rate = 4 + (count >> 4) + (n_symbols > 2)。
    const unsigned rate = 4 + (count >> 4) + (n > 2 ? 1u : 0u);
    unsigned i = 0;
    for (; i < symbol; ++i) cdf[i] += static_cast<std::uint16_t>((32768 - cdf[i]) >> rate);
    for (; i < static_cast<unsigned>(n); ++i) cdf[i] -= static_cast<std::uint16_t>(cdf[i] >> rate);
    if (count < 32) cdf[n] = static_cast<std::uint16_t>(count + 1);
}

void write_symbol_adaptive(RangeEncoder& enc, const std::uint16_t* cdf, int n, int symbol) {
    if (!enc.cdf_update_enabled()) {
        write_symbol(enc, cdf, n, symbol);
        return;
    }
    auto& shadow = enc.cdf_shadow(cdf, n);
    write_symbol(enc, shadow.data(), n, symbol);
    // 传进来的 n = dav1d n_symbols + 1，count 在 cdf[n-1]。
    update_cdf(shadow.data(), n - 1, static_cast<unsigned>(symbol));
}

unsigned read_symbol_adaptive(RangeDecoder& dec, const std::uint16_t* cdf, int n) {
    if (!dec.cdf_update_enabled()) return read_symbol(dec, cdf, n);
    auto& shadow = dec.cdf_shadow(cdf, n);
    const unsigned symbol = read_symbol(dec, shadow.data(), n);
    update_cdf(shadow.data(), n - 1, symbol);
    return symbol;
}

unsigned read_bool_adaptive(RangeDecoder& dec, const std::uint16_t* cdf) {
    if (!dec.cdf_update_enabled()) return static_cast<unsigned>(dec.decode_bool(cdf[0]));
    auto& shadow = dec.cdf_shadow_bool(cdf);
    const unsigned bit = static_cast<unsigned>(dec.decode_bool(shadow[0]));
    const unsigned count = shadow[1];
    const int rate = 4 + static_cast<int>(count >> 4);
    if (bit)
        shadow[0] = static_cast<std::uint16_t>(shadow[0] + ((32768 - shadow[0]) >> rate));
    else
        shadow[0] = static_cast<std::uint16_t>(shadow[0] - (shadow[0] >> rate));
    shadow[1] = static_cast<std::uint16_t>(count + (count < 32));
    return bit;
}

}  // namespace termchart::media::encoder::av1
