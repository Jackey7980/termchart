// range_coder.hpp —— AV1 二进制区间编码 / 解码核心（15 位概率，规范分区规则）
//
// 分界值统一按规范计算：
//   split = ((range >> 8) * (cdf >> 6) >> 1) + 4 * remaining
// remaining 是「当前分界之上还剩的符号数」，保证每个符号至少分到 4 个区间单位。
//
// 编码端是 libaom `od_ec_enc` 的逐位等价移植：low 记录区间**下界**（从底部量），
// rng 归一化到 [32768, 65535]，cnt 记录 low 中的有效位数（初值 -9）。
// s = cnt + d >= 40 时刷出 (s>>3)+1 个整字节并就地向前传播进位；收尾按
// e = ((low + 0x3FFF) & ~0x3FFF) | 0x4000 输出「1 后全 0」的终止位模式。
// 这两条是 AV1 规范 5.3.3/5.3.4 与 decodeframe.c 的
// check_trailing_bits_after_symbol_coder 共同要求的，不能凭区间包含关系近似。
// 解码端用 64 位窗口保存「到区间顶部的距离」，流耗尽后按补零处理。
#ifndef TERMCHART_SRC_IMAGE_CODEC_AV1_ENTROPY_RANGE_CODER_HPP
#define TERMCHART_SRC_IMAGE_CODEC_AV1_ENTROPY_RANGE_CODER_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace termchart::media::encoder::av1 {

// 规范分界值：r_hi8 是当前 range 的高 8 位，cdf 是 Q15 逆累积值。
inline unsigned range_split(unsigned r_hi8, unsigned cdf, unsigned remaining) {
    return (r_hi8 * (cdf >> 6) >> 1) + 4u * remaining;
}

// 自适应 CDF 的可变影副本表，键是默认静态表的地址。
// AV1 的 CDF 在帧间按 primary_ref_frame 继承（关键帧复位），因此这张表必须
// 跨 tile / 跨帧延续，不能每个 tile 新建。
using CdfShadowStore =
    std::unordered_map<const std::uint16_t*, std::vector<std::uint16_t>>;

class RangeEncoder {
public:
    // 复用外部影副本表以延续跨帧自适应状态；传 nullptr 回到内置表（单帧自测）。
    void attach_cdf_shadow(CdfShadowStore* store) noexcept { external_shadow_ = store; }
    // 帧头的 disable_cdf_update=1 时（reduced_still_picture_header 探针路径），
    // 解码端不演进 CDF，写端也必须写静态表，否则同一张表在 tile 内被用第二次就分歧。
    void set_cdf_update(bool on) noexcept { cdf_update_ = on; }
    bool cdf_update_enabled() const noexcept { return cdf_update_; }
    // 多符号写入；cdf 为 Q15 逆累积表（cdf[0..n-2] 递减，cdf[n-1] 视为 0）。
    void write_cdf(const std::uint16_t* cdf, int n, int symbol);

    // 布尔符号：f_one 是 bit == 1 的概率（Q15，1..32767）。
    void write_bool(int bit, unsigned f_one);

    // 该编码器内某个 CDF 表的可变影副本。调用方传入的 n = dav1d n_symbols + 1，
    // 表内 n-1 个切分点 + 第 n 项 count，共复制 n 项。每帧新建即自动复位。
    std::vector<std::uint16_t>& cdf_shadow(const std::uint16_t* cdf, int n);

    // 布尔 CDF 只有两项 [f_one, count]（dav1d 的 update_cdf 特化），
    // 不能复用 cdf_shadow(cdf, 2)——那会多读一项并把邻近表首值当 count。
    std::vector<std::uint16_t>& cdf_shadow_bool(const std::uint16_t* cdf);

    // 刷出剩余区间，返回完整字节流；重复调用返回同一结果。
    std::string finish();

    unsigned range() const noexcept { return rng_; }

    // 调试：区分同一进程内多条独立编码流水（LEAF 实写 / RDO 度量），
    // 只用于 trace 输出，不参与任何编码决策。
    void set_trace_tag(const char* t) noexcept { trace_tag_ = t; }
    const char* trace_tag() const noexcept { return trace_tag_; }

    // 调试用状态快照（不改语义）：low 的原始值与有效位计数。
    std::uint64_t trace_low() const noexcept { return low_; }
    int trace_cnt() const noexcept { return cnt_; }

private:
    CdfShadowStore& shadow_store() noexcept {
        return external_shadow_ ? *external_shadow_ : cdf_shadow_;
    }

    void normalize(std::uint64_t low, unsigned rng);

    int trace_id_ = [] { static int n = 0; return ++n; }();
    int trace_i_ = 0;
    std::vector<std::uint8_t> buf_;  // 已固化的整字节（进位就地回传）
    std::uint64_t low_ = 0;
    unsigned rng_ = 0x8000;
    int cnt_ = -9;  // low 中的有效位数，初值 -9（跨过零位后即一个字节 + 一个进位位）
    bool finished_ = false;
    bool cdf_update_ = true;
    const char* trace_tag_ = "me";
    std::string result_;
    CdfShadowStore cdf_shadow_;
    CdfShadowStore* external_shadow_ = nullptr;
};

class RangeDecoder {
public:
    bool init(const std::uint8_t* data, std::size_t size);

    // 多符号解码；cdf 为 Q15 逆累积表（cdf[0..n-1] 递减，cdf[n-1] == 0）。
    unsigned decode_symbol(const std::uint16_t* cdf, int n);

    // 布尔解码；f_one 是 bit == 1 的概率（Q15）。
    int decode_bool(unsigned f_one);

    // 调试用：与 dav1d msac 的 PREAD 打点同口径（c 为窗口高 16 位、r 为当前 range）。
    unsigned trace_c() const noexcept {
        return static_cast<unsigned>(dif_ >> 48);
    }
    unsigned trace_range() const noexcept { return rng_; }

    // 与编码端对称的自适应影副本：默认静态表是只读的（可以是 constexpr），
    // 解码演进必须落在影副本上，否则会改写只读段。键仍是原表地址。
    void attach_cdf_shadow(CdfShadowStore* store) noexcept { external_shadow_ = store; }
    void set_cdf_update(bool on) noexcept { cdf_update_ = on; }
    bool cdf_update_enabled() const noexcept { return cdf_update_; }
    std::vector<std::uint16_t>& cdf_shadow(const std::uint16_t* cdf, int n);
    std::vector<std::uint16_t>& cdf_shadow_bool(const std::uint16_t* cdf);

private:
    void refill();
    void normalize(std::uint64_t dif, unsigned rng);
    CdfShadowStore& shadow_store() noexcept {
        return external_shadow_ ? *external_shadow_ : cdf_shadow_;
    }

    const std::uint8_t* data_ = nullptr;
    std::size_t size_ = 0;
    std::size_t pos_ = 0;
    std::uint64_t dif_ = 0;  // 64 位码字窗口
    unsigned rng_ = 0x8000;
    int cnt_ = -15;  // 窗口内已确定但尚未消费的位数
    bool cdf_update_ = true;
    CdfShadowStore cdf_shadow_;
    CdfShadowStore* external_shadow_ = nullptr;
};

}  // namespace termchart::media::encoder::av1

#endif  // TERMCHART_SRC_IMAGE_CODEC_AV1_ENTROPY_RANGE_CODER_HPP
