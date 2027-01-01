#include "range_coder.hpp"

#include <bit>
#include <cstdio>
#include <cstdlib>

namespace termchart::media::encoder::av1 {
namespace {

// 就地把 1 加到 pos 处的字节，并向更低的地址传播进位（libaom propagate_carry_bwd）。
void propagate_carry_bwd(std::vector<std::uint8_t>& buf, std::size_t pos) {
    while (true) {
        const unsigned sum = static_cast<unsigned>(buf[pos]) + 1u;
        buf[pos] = static_cast<std::uint8_t>(sum & 0xFFu);
        if ((sum >> 8) == 0 || pos == 0) return;
        --pos;
    }
}

}  // namespace

void RangeEncoder::normalize(std::uint64_t low, unsigned rng) {
    // rng 归一化到 [32768, 65535] 所需的左移位数
    const int d = 16 - static_cast<int>(std::bit_width(rng));
    int s = cnt_ + d;
    // libaom 只在 low 无法再容纳下一个符号（最多 15 位）时才刷字节：
    // s >= 40 意味着 low 里已攒够 5 个整字节，再留 1 字节给进位。
    if (s >= 40) {
        const unsigned num_bytes_ready = static_cast<unsigned>((s >> 3) + 1);
        const int c = cnt_ + 24 - static_cast<int>(num_bytes_ready << 3);
        std::uint64_t output = low >> c;
        low &= (std::uint64_t{1} << c) - 1;
        const std::uint64_t carry_mask = std::uint64_t{1} << (num_bytes_ready << 3);
        const std::uint64_t carry = output & carry_mask;
        output &= carry_mask - 1;
        const std::size_t offs = buf_.size();
        for (unsigned i = num_bytes_ready; i-- > 0;)
            buf_.push_back(static_cast<std::uint8_t>((output >> (i * 8)) & 0xFFu));
        if (carry != 0 && offs > 0) propagate_carry_bwd(buf_, offs - 1);
        s = (s & 7) - 8;
    }
    // d 为负说明传入的 rng 超过 16 位：右移归一化，避免负移位 UB
    if (d >= 0) {
        low_ = low << d;
        rng_ = rng << d;
    } else {
        low_ = low >> (-d);
        rng_ = rng >> (-d);
    }
    cnt_ = s;
}

std::vector<std::uint16_t>& RangeDecoder::cdf_shadow(const std::uint16_t* cdf, int n) {
    CdfShadowStore& store = shadow_store();
    auto it = store.find(cdf);
    if (it == store.end())
        it = store.emplace(cdf, std::vector<std::uint16_t>(cdf, cdf + n)).first;
    return it->second;
}

std::vector<std::uint16_t>& RangeDecoder::cdf_shadow_bool(const std::uint16_t* cdf) {
    CdfShadowStore& store = shadow_store();
    auto it = store.find(cdf);
    if (it == store.end())
        it = store.emplace(cdf, std::vector<std::uint16_t>(cdf, cdf + 2)).first;
    return it->second;
}

std::vector<std::uint16_t>& RangeEncoder::cdf_shadow(const std::uint16_t* cdf, int n) {
    CdfShadowStore& store = shadow_store();
    auto it = store.find(cdf);
    if (it == store.end())
        // 调用方 n = dav1d n_symbols + 1；CDF 布局是 n-1 个切分点 + cdf[n-1] count。
        it = store.emplace(cdf, std::vector<std::uint16_t>(cdf, cdf + n)).first;
    return it->second;
}

std::vector<std::uint16_t>& RangeEncoder::cdf_shadow_bool(const std::uint16_t* cdf) {
    CdfShadowStore& store = shadow_store();
    auto it = store.find(cdf);
    if (it == store.end())
        it = store.emplace(cdf, std::vector<std::uint16_t>(cdf, cdf + 2)).first;
    return it->second;
}

namespace {
inline bool esym_on() {
    static const bool on = std::getenv("TERMCHART_AV1_SYM") != nullptr;
    return on;
}
inline int esym_next() { static int i = 0; return i++; }
}  // namespace

void RangeEncoder::write_cdf(const std::uint16_t* cdf, int n, int symbol) {
    if (finished_ || n <= 1) return;
    if (symbol < 0) symbol = 0;
    if (symbol >= n) symbol = n - 1;

    const unsigned r = rng_;
    // 解码端 remaining = n_symbols - val，而 n_symbols 是「符号数 - 1」，
    // 所以传进来含表尾的符号数 n 必须先退 1；不退化会让每档多留 4 个
    // 区间单位，段底相对整段位移，码点落在边界附近时解成相邻符号。
    const unsigned N = static_cast<unsigned>(n - 1);
    const unsigned s = static_cast<unsigned>(symbol);  // 上面已把 symbol 夹到 [0, n)
    const unsigned r8 = r >> 8;
    // 与 libaom od_ec_encode_q15 / dav1d 解码循环完全对齐：第 i 档上界 u、下界 v，
    // v = range_split(r, cdf[i], N - i)，首符号上界就是 r，末符号下界为 0。
    // 注意 low 必须加上 (r - u) 而不是 v：dav1d 的 msac 以 0xFF 取反填充，
    // 其 dif 是"反码点"，符号 0 落在高位；编码端因此要用镜像位置对齐。
    const unsigned u =
        s == 0 ? r : range_split(r8, cdf[s - 1], N - s + 1);
    const unsigned v = s < N ? range_split(r8, cdf[s], N - s) : 0u;
    normalize(low_ + (r - u), u - v);
    if (esym_on())  /* TC_ESYM */
        // 这里必须打 cdf[0]/cdf[1]，不能打 cdf[s-1]/cdf[s]：后者是当前符号的上下
        // 切点，和解码端 msac 桩打的「整行头两项」不是同一个量，逐行对拍时每个
        // 非零符号都会显示成假分叉（早期几轮对拍一直"错位"就是这个原因）。
        std::fprintf(stderr, "SYM id=%d i=%d n=%u s=%u c0=%u c1=%u rng=%u low=%llu\n", trace_id_, trace_i_++,
                     static_cast<unsigned>(N), s, static_cast<unsigned>(cdf[0]),
                     static_cast<unsigned>(N >= 1 ? cdf[1] : 0), rng_,
                     static_cast<unsigned long long>(low_));
}

void RangeEncoder::write_bool(int bit, unsigned f_one) {
    const unsigned v = ((rng_ >> 8) * (f_one >> 6) >> 1) + 4u;  // bit == 1 的区间长度
    if (finished_ || v == 0 || v >= rng_) return;
    normalize(low_ + (bit != 0 ? rng_ - v : 0u), bit != 0 ? v : rng_ - v);
    if (esym_on())  /* TC_ESYM */
        std::fprintf(stderr, "SYMB id=%d i=%d n=1 s=%d f=%u rng=%u low=%llu\n", trace_id_, trace_i_++,
                     bit, f_one, rng_, static_cast<unsigned long long>(low_));
}

std::string RangeEncoder::finish() {
    if (finished_) return result_;

    // 与 libaom od_ec_enc_done 完全一致：s = 10 + cnt 是还需要写出的位数，
    // e 的第 14 位置 1 作为终止位，剩余位全 0，正好满足 decodeframe.c 里
    // check_trailing_bits_after_symbol_coder 的「1 后全 0」校验。
    //
    // 取整必须按 2^15 粒度（掩码 0x7FFF）而不是 2^14：若按 0x3FFF 取整，
    // low 的 bit14 恰好为 1 时 |0x4000 不产生抬升，e 会落到 low 之下最多
    // 16383，码点掉出当前区间，解码端就会解成相邻符号（NEWMV 的 1 个 q3
    // 偏差即由此而来）。2^15 粒度保证 e >= low，且终止位 14 不被污染。
    // 收尾取整：rng >= 0x8000 保证 low 之上总有完整的 0x4000 对齐半区，
    // 取 low + 0x3FFF、清掉低 14 位、再置 bit14 作终止位，得到
    // e ∈ [low, low + 0x7FFF] ⊂ [low, low + rng)，且 e 低于 bit14 的位全 0。
    // s = 10 + cnt 是剩余要写出的位数（含 1 位终止位），与解码端 refill 的
    // cnt 起点 -15 配对。
    int c = cnt_;
    int s = 10 + c;
    const std::uint64_t m = 0x3FFF;
    std::uint64_t e = ((low_ + m) & ~m) | (m + 1);
    if (s > 0) {
        std::uint64_t n = (std::uint64_t{1} << (c + 16)) - 1;
        do {
            const std::uint16_t val = static_cast<std::uint16_t>(e >> (c + 16));
            const std::size_t offs = buf_.size();
            buf_.push_back(static_cast<std::uint8_t>(val & 0xFFu));
            if ((val & 0x100u) != 0 && offs > 0) propagate_carry_bwd(buf_, offs - 1);
            e &= n;
            s -= 8;
            c -= 8;
            n >>= 8;
        } while (s > 0);
    }

    // 极短码流（s <= 0）时 libaom 也会写一个 0 字节承载终止位；空串会让
    // 单块 tile 的调用方误判为编码失败。
    if (buf_.empty()) buf_.push_back(0);
    result_.reserve(buf_.size());
    for (auto b : buf_) result_.push_back(static_cast<char>(b));
    finished_ = true;
    return result_;
}

bool RangeDecoder::init(const std::uint8_t* data, std::size_t size) {
    data_ = data;
    size_ = size;
    pos_ = 0;
    dif_ = 0;
    rng_ = 0x8000;
    cnt_ = -15;
    refill();
    return true;
}

void RangeDecoder::refill() {
    int c = 64 - cnt_ - 24;
    while (c >= 0) {
        if (pos_ >= size_) {
            // 越界后按「无限补 1」处理，与真实解码器一致。
            if (c + 8 <= 64) dif_ |= (std::uint64_t{1} << (c + 8)) - 1;
            break;
        }
        dif_ |= static_cast<std::uint64_t>(data_[pos_++] ^ 0xFF) << c;
        c -= 8;
    }
    cnt_ = 64 - c - 24;
}

void RangeDecoder::normalize(std::uint64_t dif, unsigned rng) {
    const int d = 16 - static_cast<int>(std::bit_width(rng));
    const int cnt_before = cnt_;
    dif_ = dif << d;
    rng_ = rng << d;
    cnt_ = cnt_before - d;
    // 用无符号比较：cnt 为负时不应触发补充。
    if (static_cast<unsigned>(cnt_before) < static_cast<unsigned>(d)) refill();
}

unsigned RangeDecoder::decode_symbol(const std::uint16_t* cdf, int n) {
    // n 个符号只需 n - 1 个分界：cdf[0..n-2] 依次对应从上往下第 1..n-1 档，
    // 末符号的区间直接落到 0，不再读 cdf[n-1]。
    const unsigned c = static_cast<unsigned>(dif_ >> 48);
    const unsigned r_hi8 = rng_ >> 8;
    unsigned upper = rng_;
    for (int i = 0; i + 1 < n; ++i) {
        const unsigned v = range_split(r_hi8, cdf[i], static_cast<unsigned>(n - 1 - i));
        if (c >= v) {
            normalize(dif_ - (static_cast<std::uint64_t>(v) << 48), upper - v);
            return static_cast<unsigned>(i);
        }
        upper = v;
    }
    normalize(dif_, upper);
    return static_cast<unsigned>(n - 1);
}

int RangeDecoder::decode_bool(unsigned f_one) {
    const unsigned c = static_cast<unsigned>(dif_ >> 48);
    const unsigned v = ((rng_ >> 8) * (f_one >> 6) >> 1) + 4u;
    if (c >= v) {
        normalize(dif_ - (static_cast<std::uint64_t>(v) << 48), rng_ - v);
        return 0;
    }
    normalize(dif_, v);
    return 1;
}

}  // namespace termchart::media::encoder::av1
