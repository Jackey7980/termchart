#include "cdf_manager.hpp"

#include "default_cdf.hpp"

namespace termchart::media::encoder::av1 {

void write_symbol(RangeEncoder& enc, const std::uint16_t* cdf, int n, int symbol) {
    enc.write_cdf(cdf, n, symbol);
}

void write_bool_adaptive(RangeEncoder& enc, const std::uint16_t* cdf, int bit) {
    auto& shadow = enc.cdf_shadow(cdf, 2);
    enc.write_bool(bit, shadow[0]);
    update_cdf(shadow.data(), 2, static_cast<unsigned>(bit != 0));
}

unsigned read_symbol(RangeDecoder& dec, const std::uint16_t* cdf, int n) {
    if (n <= 1) return 0;
    return dec.decode_symbol(cdf, n);
}

void update_cdf(std::uint16_t* cdf, int n, unsigned symbol) {
    if (symbol >= static_cast<unsigned>(n)) return;
    const unsigned count = cdf[n];
    const unsigned rate = 4 + (count >> 4) + (n > 3 ? 1u : 0u);
    unsigned i = 0;
    for (; i < symbol; ++i) cdf[i] += static_cast<std::uint16_t>((32768 - cdf[i]) >> rate);
    for (; i < static_cast<unsigned>(n); ++i) cdf[i] -= static_cast<std::uint16_t>(cdf[i] >> rate);
    if (count < 32) cdf[n] = static_cast<std::uint16_t>(count + 1);
}

void write_symbol_adaptive(RangeEncoder& enc, const std::uint16_t* cdf, int n, int symbol) {
    auto& shadow = enc.cdf_shadow(cdf, n);
    write_symbol(enc, shadow.data(), n, symbol);
    update_cdf(shadow.data(), n, static_cast<unsigned>(symbol));
}

unsigned read_symbol_adaptive(RangeDecoder& dec, std::uint16_t* cdf, int n) {
    const unsigned symbol = read_symbol(dec, cdf, n);
    update_cdf(cdf, n, symbol);
    return symbol;
}

}  // namespace termchart::media::encoder::av1
