#include "tile_group.hpp"

#include <algorithm>
#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

#include "../../bitstream/bit_writer.hpp"
#include "../entropy/cdf_manager.hpp"
#include "../entropy/coef_cdf_classes.hpp"
#include "../entropy/coef_cdf_data.hpp"
#include "../entropy/default_cdf.hpp"
#include "../entropy/scan_tables.hpp"
#include "../entropy/range_coder.hpp"
#include "../predict/inter_predict.hpp"
#include "../predict/intra_predict.hpp"
#include "../predict/wedge_mask_8x8.hpp"
#include "../transform/idct_exact.hpp"
#include "../transform/quant.hpp"
#include "../transform/transform_2d.hpp"
#include "partition_tree.hpp"

#include "termchart/media/encoder/gpa/bit_ops.hpp"

namespace termchart::media::encoder::av1 {
namespace {

constexpr int kEquiprobable = 16384;

// 临时对拍 trace：TERMCHART_AV1_TRACE=1 时打印每步写符号后的 range。
#define ETRACE(...)                                        \
    do {                                                   \
        if (std::getenv("TERMCHART_AV1_TRACE")) { \
            std::fprintf(stderr, __VA_ARGS__);             \
            std::fputc('\n', stderr);                  \
        }                                                  \
    } while (false)

int clip_pixel(int v) { return termchart::media::encoder::gpa::clip_pixel(v); }

// 与解码端 read_golomb 互逆：value = x - 1，先写 (位数-1) 个 0 再写 1，
// 随后写 x 的低 (位数-1) 位。
void write_golomb(RangeEncoder& enc, int value) {
    const unsigned d = static_cast<unsigned>(value) + 1u;
    int len = 0;
    while ((1u << len) <= d) ++len;
    for (int i = 1; i < len; ++i) enc.write_bool(0, kEquiprobable);
    enc.write_bool(1, kEquiprobable);
    for (int i = len - 2; i >= 0; --i)
        enc.write_bool((d >> i) & 1u, kEquiprobable);
}

struct CoefficientEncoder {
    RangeEncoder& enc;
    // dav1d 的 levels 每项是一个打包字节：低 6 位 = 幅值（高 token 截到 15），
    // bit6 = 非零标记，bit7 = 高 token 标记（token<3 时是 tok*0x41）。
    // 上下文按**字节和**计算（不是把每项截到 3 再求和），必须按同一口径存。
    // 格子边长按最大变换尺寸 32x32（64x64 也只编左上 32x32）+ 上下左右各 2
    // 格余量算，即 36x36；取 68 是为了坐标系换算留足空档，越界读邻居时不会
    // 落进下一行。8x8 时的行距仍是 12，与老的 12x12 布局逐字节相同。
    std::array<std::uint8_t, 68 * 68> levels{};
    // 本 tile 的 base_q_idx 决定选用哪一套系数 CDF（qcat 四档），再按变换尺寸
    // 分类与平场取行；具体哪个尺寸进哪个分类由调用方指定。
    CoefCdfClass coef = coef_class(coef_qcat(100), 1, 2, 0);
    // 块维度的 log2：3 = 8x8（亮度），2 = 4x4（4:2:0 下的色度）。
    // 扫描索引 rc 到二维坐标的换算依赖它，色度和亮度的 neighbors 上下文
    // 都按本平面自己的网格算，不能混用。
    int log2dim = 3;
    int dim_mask() const { return (1 << log2dim) - 1; }

    // 邻格坐标换算的行距必须跟着本块的边长走。老版本把 12 写死，8x8 恰好
    // 是 8+4 才碰巧对；换 16x16（边长 16）还按 12 算，第 11 行开始的邻居
    // 会折回到别的行上，low_ctx 读到的是另一片系数——码流从第 100 多个
    // 符号起和解码端分叉。
    std::size_t at(int x, int y) const {
        return static_cast<std::size_t>((y + 2) * lv_stride() + (x + 2));
    }
    int lv_stride() const { return dim_mask() + 5; }
    std::uint8_t level(int x, int y) const { return levels[at(x, y)]; }
    // 上下文求和用：uint8_t 相加先提升成 int，赋给 unsigned 就是 -Wsign-conversion
    // 的合法抱怨，这里显式提一次型。
    unsigned level_u(int x, int y) const { return static_cast<unsigned>(level(x, y)); }
    void set_level(int rc, int magnitude) {
        levels[at(rc >> log2dim, rc & dim_mask())] = pack_level(magnitude);
    }
    static std::uint8_t pack_level(int magnitude) {
        if (magnitude <= 0) return 0;
        if (magnitude < 3)
            return static_cast<std::uint8_t>(magnitude * 0x41);  // 0x41 / 0x82
        return static_cast<std::uint8_t>(192 | std::min(magnitude, 15));
    }

    unsigned low_ctx(int rc) const {
        // dav1d get_lo_ctx（TX_CLASS_2D）：右/下/右下 + 右2/下2 五个邻居的字节和，
        // 归一为 offset + (mag > 512 ? 4 : (mag + 64) >> 7)；DC 固定 ctx 0。
        if (rc == 0) return 0u;
        const int x = rc >> log2dim, y = rc & dim_mask();
        const unsigned mag = level_u(x, y + 1) + level_u(x + 1, y) +
                             level_u(x + 1, y + 1) + level_u(x, y + 2) +
                             level_u(x + 2, y);
        const unsigned ctx = mag > 512 ? 4u : ((mag + 64) >> 7);
        return kLoCtxOffsetSquare[std::min(y, 4)][std::min(x, 4)] + ctx;
    }

    unsigned high_ctx(int rc) const {
        const int x = rc >> log2dim, y = rc & dim_mask();
        // 高位 token 上下文取三个邻居的字节和，再整体取低 6 位（dav1d 是
        // `mag = L1+L2+L3; mag &= 63`，不是逐项先 &63 再求和）。
        const unsigned mag =
            (level_u(x + 1, y) + level_u(x, y + 1) + level_u(x + 1, y + 1)) & 63u;
        const unsigned ctx = mag > 12 ? 6u : ((mag + 1) >> 1);
        // dav1d recon_tmpl.c：AC 走
        //   ctx = (y > (tx_class == TX_CLASS_2D) ? 14 : 7) + (mag > 12 ? 6 : (mag + 1) >> 1)
        // 但 DC 是单独一段（`dc_tok` 分支）：ctx = mag > 12 ? 6 : (mag+1)>>1，
        // **不加** 7/14 段偏移，直接索引 hi_cdf[ctx]。DC 必须原样返回 0..6。
        if (rc == 0) return ctx;
        return ctx + (((x | y) < 2) ? 7u : 14u);
    }

    unsigned eob_high_ctx(int rc) const {
        if (rc == 0) return 0;
        const int x = rc >> log2dim, y = rc & dim_mask();
        return ((x | y) < 2) ? 7u : 14u;
    }

    // 等概位：dav1d 的 decode_bool_equi 就是 f = 16384 的布尔解码，
    // 区间长度 v = (rng >> 8) * 128 + 4，和 write_bool(bit, 16384) 完全同一条式子。
    void write_bool_equi(int bit) { enc.write_bool(bit, 16384u); }

    void write_high(unsigned ctx, int magnitude) {
        const std::uint16_t* cdf = coef.br_tok[ctx];
        ETRACE("HICDF ctx=%u mag=%d cdf=%u,%u,%u", ctx, magnitude, cdf[0], cdf[1], cdf[2]);
        for (int shift = 3; shift <= 12; shift += 3) {
            const int part = std::max(std::min(magnitude - shift, 3), 0);
            write_symbol_adaptive(enc, cdf, 4, part);
            ETRACE("HITOK ctx=%u part=%d rng=%u", ctx, part, enc.range());
            if (part < 3) return;
        }
        // 四段 br 全满就是 hi_tok = 15，15 在规范里是"逃逸码"，后面还必须跟一个
        // Golomb 码写 mag - 15。但这里**不能**写：dav1d 是先读完所有 token（含
        // 逃逸标记），再按扫描顺序读 dc_sign / 符号位 / Golomb 残差。也就是说
        // 逃逸的那段 Golomb 在第二个 pass 里，位置由调用方在写完符号位之后写
        // （见 write_residual_tx 与 write_residual_uv 的 dc/AC 段落）。
        // [以前这里什么都没有，等于把 mag >= 15 一律当成 15 发出去：解码端见 15
        //  就去读 Golomb，把下一个符号的位当长度吃进去，整条 tile 从那块起错位，
        //  症状是 dav1d 直接 Error parsing OBU data。合成图案 q>=40 碰不到
        //  mag>=15，所以只有真海报帧才露。]
    }

    void write_token(unsigned ctx, int rc, int magnitude) {
        const int token = std::min(magnitude, 3);
        write_symbol_adaptive(enc, coef.base_tok[ctx], 4, token);
        ETRACE("LO ctx=%u rc=%d tok=%d rng=%u", ctx, rc, token, enc.range());
        if (token == 3) {
            write_high(high_ctx(rc), magnitude);
            set_level(rc, magnitude);
        } else {
            set_level(rc, token);
        }
    }

    void write_eob_token(unsigned ctx, int rc, int magnitude, bool dc_only) {
        // libaom av1_write_coeffs_txb：tok = abs >= 3 ? 2 : abs（0/1/2），
        // 不是 min(abs-1, 2)。
        const int token = std::min(magnitude, 3) - 1;
        write_symbol_adaptive(enc, coef.eob_base_tok[ctx], 3, token);
        ETRACE("EOBTOK ctx=%u rc=%d tok=%d base0=%u rng=%u cdf0=%u cdf2=%u ptr=%p", ctx,
               rc, token + 1, coef.eob_base_tok[ctx][0], enc.range(),
               enc.cdf_shadow(coef.eob_base_tok[ctx], 3)[0],
               enc.cdf_shadow(coef.eob_base_tok[ctx], 3)[2],
               static_cast<const void*>(coef.eob_base_tok[ctx]));
        if (token == 2) {
            // dav1d recon_tmpl.c 对 eob 位置的 hi 上下文有两条完全不同的规则：
            //   ① dc-only 分支（eob==0，仅 DC 非零）：hi_cdf[0]，恒定 0；
            //   ② 普通 eob 分支：ctx = (tx_class==2D ? (x|y) > 1 : y != 0) ? 14 : 7。
            // 早期版本把两条都写成 7，导致幅值进入 br 区间后 CDF 取错表、
            // 码流从第 4 个 br 符号起分叉（幅值小于 6 时碰不到，故长期未暴露）。
            int hi_ctx = 7;
            if (dc_only) {
                hi_ctx = 0;
            } else {
                const int x = rc >> log2dim, y = rc & dim_mask();
                hi_ctx = ((x | y) > 1) ? 14 : 7;
            }
            write_high(static_cast<unsigned>(hi_ctx), magnitude);
            set_level(rc, magnitude);
        } else {
            set_level(rc, token + 1);
        }
    }
};

// libaom av1_idct8：cos_bit=12 的定点阶段，阶段间按 16 位范围饱和即可。
void idct8_exact(const std::int32_t* in, std::int32_t* out) {
    constexpr int c8 = 4017, c16 = 3784, c24 = 3406, c32 = 2896;
    constexpr int c40 = 2276, c48 = 1567, c56 = 799;
    const auto btf = [](int w0, int x0, int w1, int x1) {
        return static_cast<std::int32_t>(
            (static_cast<std::int64_t>(w0) * x0 +
             static_cast<std::int64_t>(w1) * x1 + 2048) >> 12);
    };
    std::int32_t b[8], s[8];

    b[0] = in[0]; b[1] = in[4]; b[2] = in[2]; b[3] = in[6];
    b[4] = in[1]; b[5] = in[5]; b[6] = in[3]; b[7] = in[7];

    s[0] = b[0]; s[1] = b[1]; s[2] = b[2]; s[3] = b[3];
    s[4] = btf(c56, b[4], -c8, b[7]);
    s[5] = btf(c24, b[5], -c40, b[6]);
    s[6] = btf(c40, b[5], c24, b[6]);
    s[7] = btf(c8, b[4], c56, b[7]);

    b[0] = btf(c32, s[0], c32, s[1]);
    b[1] = btf(c32, s[0], -c32, s[1]);
    b[2] = btf(c48, s[2], -c16, s[3]);
    b[3] = btf(c16, s[2], c48, s[3]);
    b[4] = s[4] + s[5];
    b[5] = s[4] - s[5];
    b[6] = -s[6] + s[7];
    b[7] = s[6] + s[7];

    s[0] = b[0] + b[3];
    s[1] = b[1] + b[2];
    s[2] = b[1] - b[2];
    s[3] = b[0] - b[3];
    s[4] = b[4];
    s[5] = btf(-c32, b[5], c32, b[6]);
    s[6] = btf(c32, b[5], c32, b[6]);
    s[7] = b[7];

    out[0] = s[0] + s[7];
    out[1] = s[1] + s[6];
    out[2] = s[2] + s[5];
    out[3] = s[3] + s[4];
    out[4] = s[3] - s[4];
    out[5] = s[2] - s[5];
    out[6] = s[1] - s[6];
    out[7] = s[0] - s[7];
}

// inter_txtp：帧间块的 8x8 亮度变换类型符号。reduced_txtp_set=1 时解码端走
// dav1d `txtp_inter3[t_dim->min]` 这一条路——一个 2 符号布尔（1 ⇒ DCT_DCT，
// 0 ⇒ IDTX），与帧内 5 符号的 txtp_intra2 完全是两套语法。
void write_residual(RangeEncoder& enc, const Residual8x8& residual,
                    bool inter_txtp = false, int dc_sign_ctx = 0,
                    int y_mode = 0, int base_q_idx = 100) {
    CoefficientEncoder coef_enc{enc, {}, coef_class(coef_qcat(base_q_idx), 1, 2, 0)};
    const auto& q = residual.coeff;

    int eob = 0;
    for (int i = 63; i >= 0; --i) {
        if (q[static_cast<std::size_t>(kScan8x8[i])] != 0) {
            eob = i + 1;
            break;
        }
    }

    // eob=0 由调用方写入的 txb_skip=1 表示，不能再写 tx_type/eob 符号。
    if (eob == 0) return;

    if (inter_txtp) {
        // dav1d 走 decode_bool_adapt(txtp_inter3[t_dim->min])，必须自适应演进。
        write_bool_adaptive(enc, kDefaultCdf.m.txtp_inter3[1], 1);  // 1 ⇒ DCT_DCT
    } else {
        // reduced_tx_set=1 → intra 8x8 属于 EXT_TX_SET_DTT4_IDTX（eset=2），
        // av1_num_ext_tx_set 为 5 符号；DCT_DCT 的符号索引 av1_ext_tx_ind[2][0] = 1。
        // CDF 是 txtp_intra2[t_dim->min][y_mode_nofilt]：每（尺寸,亮度模式）一个
        // 自适应槽位。用一个共享表会让后一个模式的块读到被前一模式演进过的概率。
        write_symbol_adaptive(enc, kDefaultCdf.m.txtp_intra2[1][y_mode], 5, 1);
    }
    ETRACE("TXTYPE sym=%d rng=%u", inter_txtp ? 1 : 1, enc.range());

    // 与 dav1d recon_tmpl.c 的 eob_bin 解码严格同构。注意 dav1d 的 `eob` 变量是
    // **末系数扫描索引**（= 系数个数 - 1）：eob==0 走 dc-only 分支，eob>=1 时
    // `rc = scan[eob]` 才是末系数。因此码流里写的值必须是 last = count - 1：
    //   last<=1 ⇒ sym = last（sym 0 即 dc-only，sym 1 无 hi/extra）；
    //   last>=2 ⇒ k = floor(log2(last)) - 1，sym = k + 2，
    //             hi_bit = (last >> k) & 1，extra = last & ((1<<k) - 1)。
    // 例：last=3 ⇒ k=0,sym=2,hi=1；last=63 ⇒ k=4,sym=6,hi=1,extra=15。
    const int last = eob - 1;
    int eob_sym = last;
    int eob_k = 0;
    if (last >= 2) {
        int lg = 0;
        while ((1 << (lg + 1)) <= last) ++lg;
        eob_k = lg - 1;
        eob_sym = eob_k + 2;
    }
    write_symbol_adaptive(enc, coef_enc.coef.eob_bin, 7, eob_sym);
    ETRACE("EOBBIN sym=%d rng=%u", eob_sym, enc.range());
    if (eob_sym > 1) {
        const int hi = (last >> eob_k) & 1;
        const int extra = last & ((1 << eob_k) - 1);
        // eob_hi_bit 在 dav1d 里是 bool_adapt（自适应），必须走影子表；
        // 用固定概率会和已经演进过的解码端 CDF 分叉。
        ETRACE("EOBHICDF bin=%d cdf0=%u shadow0=%u", eob_k,
               coef_enc.coef.eob_hi_bit[eob_k][0],
               enc.cdf_shadow_bool(coef_enc.coef.eob_hi_bit[eob_k])[0]);
        write_bool_adaptive(enc, coef_enc.coef.eob_hi_bit[eob_k], hi);
        ETRACE("EOBHIBIT hi=%d rng=%u", hi, enc.range());
        for (int i = eob_k - 1; i >= 0; --i)
            enc.write_bool((extra >> i) & 1, kEquiprobable);
        ETRACE("EOBEXTRA k=%d hi=%d extra=%d rng=%u", eob_k, hi, extra,
               enc.range());
    }

    // 解码端按反扫描顺序建立 levels，所有下/右邻居在读取当前系数前已就位。
    const auto scan_at = [&](int i) { return kScan8x8[static_cast<std::size_t>(i)]; };
    const auto mag_at = [&](int rc) {
        return std::abs(q[static_cast<std::size_t>(rc)]);
    };
    // levels 必须随反扫描逐个写入：解码端上下文只看见已经解码的系数，
    // 提前填好整块会把尚未解码的低扫描索引邻居也算进上下文。
    const int eob_rc = scan_at(eob - 1);
    // dav1d：ctx = 1 + (last > 2 << tx2dszctx) + (last > 4 << tx2dszctx)，
    // last = eob - 1（末系数扫描索引）；8x8 的 tx2dszctx = 1 + 1 = 2，
    // 阈值即 8 / 16。DC-only（eob == 1）走 eob_base_tok[0]。
    const unsigned eob_ctx =
        eob == 1 ? 0u : static_cast<unsigned>(1 + (last > 8) + (last > 16));
    coef_enc.write_eob_token(eob_ctx, eob_rc, mag_at(eob_rc), eob == 1);

    // i==0 的 DC token 必须写：dav1d 在 AC 循环后单独读 dc_tok(lo_cdf[0])，
    // 顺序与本循环最后一项一致，随后才读 dc_sign。
    for (int i = eob - 2; i >= 0; --i) {
        const int rc = scan_at(i);
        coef_enc.write_token(coef_enc.low_ctx(rc), rc, mag_at(rc));
    }

    // 符号位顺序与 dav1d 的读取顺序一致：先 DC 符号位（dc_sign_cdf），紧接 DC
    // 的 golomb（幅值 >= 15 时）；再按 cf[] 链遍历非零 AC 系数，每个系数先裸
    // 符号位、后 golomb（幅值 >= 15 时）。
    const int dc_value = q[0];
    if (std::getenv("TC_DCDBG")) std::fprintf(stderr, "DCQ dc=%d eob=%d\n", dc_value, eob);
    if (dc_value != 0) {
        write_bool_adaptive(enc, coef_enc.coef.dc_sign[std::min(dc_sign_ctx, 2)],
                            dc_value < 0 ? 1 : 0);
        ETRACE("DCSIGN rc=0 ctx=%d cdf0=%u sign=%d rng=%u", dc_sign_ctx,
               coef_enc.coef.dc_sign[std::min(dc_sign_ctx, 2)][0],
               dc_value < 0 ? 1 : 0, enc.range());
        const int dc_mag = std::abs(dc_value);
        if (dc_mag >= 15) write_golomb(enc, dc_mag - 15);
    }
    // dav1d 的 cf[] 链是「从最低非零系数指向更高系数」的单项链表，遍历时从链表
    // 尾部（最低扫描索引）开始往上走，所以符号位/golomb 是**升序**读的。
    for (int i = 1; i <= eob - 1; ++i) {
        const int rc = scan_at(i);
        const int value = q[static_cast<std::size_t>(rc)];
        if (value == 0) continue;
        enc.write_bool(value < 0 ? 1 : 0, kEquiprobable);
        ETRACE("SIGN i=%d rc=%d sign=%d rng=%u", i, rc, value < 0 ? 1 : 0,
               enc.range());
        const int mag = std::abs(value);
        if (mag >= 15) write_golomb(enc, mag - 15);
    }
}

// 4x4 色度残差。与亮度 8x8 路径的三处规范差异：
//   1. 4x4 色度块的 tx_type 由规范隐含为 DCT_DCT（get_tx_type 在 plane>0 且
//      txSzSqrUp==TX_4X4 时直接返回 DCT_DCT），不发 tx_type 符号；
//   2. eob 基数表用 eob_bin_16（最大 16 项），不是 eob_bin_64；
//   3. eob_ctx 的阈值按 tx2dszctx=0 缩放成 2 / 4（8x8 是 8 / 16）。
void write_residual_uv(RangeEncoder& enc, const Residual8x8& residual, int dc_sign_ctx,
                       int base_q_idx) {
    // 切到色度那一套 CDF：txctx = 0（4x4）、eob 分类 0（4x4 档）、plane = 1。
    CoefficientEncoder coef_enc{enc, {}, coef_class(coef_qcat(base_q_idx), 0, 0, 1), 2};

    const auto& q = residual.coeff;
    if (std::getenv("TC_UV_TRACE")) std::fprintf(stderr, "[UV] dc=%d dc_ctx=%d\n", q[0], dc_sign_ctx);
    // 4x4 色度 DC-only：只发 DC 系数（eob = 1）。AC 仍为后续迭代项，
    // 这一步先把每个 4x4 色度块的「平均色」正确送回解码端（此前恒为中性灰）。
    // 只有「整块仅 DC 非零」才允许走 DC-only 语法。只要还有 AC 非零，
    // 就必须走下面的完整 eob/token 语法；此前 dc == 0 直接 return，
    // 让「DC 为 0 但有 AC」的色度块一个符号都没写，解码端从这里开始错位。
    const bool uv_only_dc = [&] {
        if (q[0] == 0) return false;
        for (int i = 1; i < 16; ++i)
            if (q[static_cast<std::size_t>(kScan4x4[i])] != 0) return false;
        return true;
    }();
    if (uv_only_dc) {
        const int dc = q[0];
        int dcv = std::abs(dc);
        if (std::getenv("TC_DC1")) dcv = 1;          // 语法最小实验：DC 恒 1
        // eob_bin_16 = CDF4（4 个切分点），符号数 4。dav1d 语义：
        // sym==0 -> eob=1（且不再读 eob_hi_bit / eob_extra）；sym>=1 -> eob>=2。
        // DC-only 必须写 0，此前误写 1 会让解码端去找第二个系数。
        // CDF4 是 5 项（4 个切分点 + 尾 0）=> 5 个符号，不是 4。
        ETRACE("UVEOBBIN dc-only cdf=%u,%u,%u,%u rng=%u", coef_enc.coef.eob_bin[0],
               coef_enc.coef.eob_bin[1], coef_enc.coef.eob_bin[2], coef_enc.coef.eob_bin[3], enc.range());
        write_symbol_adaptive(enc, coef_enc.coef.eob_bin, 5, 0);
        ETRACE("UVEOBBIN dc-only after rng=%u", enc.range());
        // dav1d recon_tmpl.c 的 eob 分支与 dc-only 分支在这里是**两张不同的表**：
        //   if (eob)      → ctx = 1 + (eob > 2<<t) + (eob > 4<<t)  → eob_cdf[ctx]
        //   else (eob==0) → eob_cdf[0]
        // 我们这里 eob_bin 写符号 0，解码端解出的就是 eob==0，走的是 else 分支，
        // 因此必须索引 eob_base_tok[0]，而不是「按 eob=1 推出来的 1」。
        coef_enc.write_eob_token(0u, 0, dcv, true);
        // dc_sign 必须按 dc_sign_ctx 选片，不能恒取 [0]：解码端的 dc_sign_cdf 是
        // dc_sign[plane][dc_sign_ctx]，DC-only 块一样要用上/左邻居算出的 ctx。
        // 恒取 [0] 时，只要前一块的 DC 是负的，解码端就走 ctx 1（19840），
        // 我们还在 ctx 0（17536）——第 80 个符号处两边概率对不上，整条色度炸掉。
        // （早先还留过 TC_DC1 环境变量强制写 0，顺手删掉，不留开关。）
        write_bool_adaptive(enc, coef_enc.coef.dc_sign[std::min(dc_sign_ctx, 2)],
                            dc < 0 ? 1 : 0);
        if (dcv >= 15) write_golomb(enc, dcv - 15);
        return;
    }
    int eob = 0;
    for (int i = 15; i >= 0; --i) {
        if (q[static_cast<std::size_t>(kScan4x4[i])] != 0) {
            eob = i + 1;
            break;
        }
    }
    // eob=0 交给调用方的 txb_skip=1 表达；此处不能再写 tx_type/eob。
    if (eob == 0) return;

    // dav1d recon_tmpl.c: eob_bin 的符号数 = 4 + tx2dszctx，4x4 的 tx2dszctx = 0，
    // 故 4 个符号；eob 的取值口径是**系数个数**（不是 last = 个数 - 1）：
    //   eob <= 1 -> sym = eob；eob >= 2 -> k = sym - 2，eob = ((hi|2) << k) | extra。
    // dav1d 的 `eob` 变量是**末系数扫描索引**（= 系数个数 - 1），码流里写的也是它：
    //   last<=1 ⇒ sym = last（sym 0 就是 DC-only）；last>=2 ⇒ k = floor(log2(last)) - 1、
    //   sym = k + 2、hi = (last >> k) & 1、extra = last & ((1<<k)-1)。
    // [以前按"系数个数"算 k 和 hi：4x4 满块 eob=16 会算出 sym=5，而 4x4 的 eob_bin
    //  只有 5 个符号（0..4）；再加上 hi/extra 差一位，色度 AC 一开就从第一个带 AC 的
    //  块起整片错位，连亮度都跟着花——不是色度自己的问题，是码流从这儿断的。]
    const int last = eob - 1;
    int eob_sym = last;
    int eob_k = 0;
    if (last >= 2) {
        int lg = 0;
        while ((1 << (lg + 1)) <= last) ++lg;
        eob_k = lg - 1;
        eob_sym = eob_k + 2;
    }
    write_symbol_adaptive(enc, coef_enc.coef.eob_bin, 5, eob_sym);
    ETRACE("UVEOBBIN sym=%d rng=%u", eob_sym, enc.range());
    if (eob_sym > 1) {
        const int hi = (last >> eob_k) & 1;
        const int extra = last & ((1 << eob_k) - 1);
        ETRACE("EOBHICDF bin=%d cdf0=%u shadow0=%u", eob_k,
               coef_enc.coef.eob_hi_bit[eob_k][0],
               enc.cdf_shadow_bool(coef_enc.coef.eob_hi_bit[eob_k])[0]);
        write_bool_adaptive(enc, coef_enc.coef.eob_hi_bit[eob_k], hi);
        ETRACE("EOBHIBIT hi=%d rng=%u", hi, enc.range());
        for (int i = eob_k - 1; i >= 0; --i) enc.write_bool((extra >> i) & 1, kEquiprobable);
    }

    const int eob_rc = kScan4x4[last];
    // dav1d：ctx = 1 + (last > 2 << tx2dszctx) + (last > 4 << tx2dszctx)，4x4 的
    // tx2dszctx = 0，阈值就是 2 / 4（8x8 才是 8 / 16）。
    const unsigned eob_ctx = static_cast<unsigned>(1 + (last > 2) + (last > 4));
    coef_enc.write_eob_token(eob_ctx, eob_rc, std::abs(q[static_cast<std::size_t>(eob_rc)]), eob == 1);

    for (int i = eob - 2; i >= 0; --i) {
        const int rc = kScan4x4[i];
        coef_enc.write_token(coef_enc.low_ctx(rc), rc, std::abs(q[static_cast<std::size_t>(rc)]));
    }

    const int dc_value = q[0];
    if (dc_value != 0) {
        // 4x4 色度块的非 DC-only 分支也要按 dc_sign_ctx 选片，不能恒取 [0]。
        write_bool_adaptive(enc, coef_enc.coef.dc_sign[std::min(dc_sign_ctx, 2)],
                            dc_value < 0 ? 1 : 0);
        const int dc_mag = std::abs(dc_value);
        if (dc_mag >= 15) write_golomb(enc, dc_mag - 15);
    }
    for (int i = 1; i <= eob - 1; ++i) {
        const int rc = kScan4x4[i];
        const int value = q[static_cast<std::size_t>(rc)];
        if (value == 0) continue;
        enc.write_bool(value < 0 ? 1 : 0, kEquiprobable);
        const int mag = std::abs(value);
        if (mag >= 15) write_golomb(enc, mag - 15);
    }
}

// ------------------------------------------------------- 通用方形 txb 系数语法
// 16x16 以上亮度、8x8 以上色度共用一份写法。和 write_residual（8x8 亮度）/
// write_residual_uv（4x4 色度）逐符号同构，差别只在三处查表依据：
//   · tx_ctx = max(lw, lh) 夹到 4（lw/lh 是 4x4 单位的 log2）——txb 那几行 CDF；
//   · szctx  = min(lw,3) + min(lh,3) —— eob_bin 档位，符号数 = 4 + szctx + 1；
//   · chroma —— CDF 的 plane 那一维（亮度 0 / 色度 1）。
// 这三个维度是**独立的**，不能顺着尺寸一起往后推：16x16 的 tx_ctx 是 2 而
// szctx 是 4（eob_bin_256，9 符号），32x32/64x64 的 szctx 都是 6。
// [以前把尺寸当成一个序号用，16x16 会端到 eob_bin_1024 的概率表去，第 9 个
//  残差符号就和解码端分叉。]
struct SquareTx {
    int lw = 1;          // 4x4 单位的 log2 宽（8x8 ⇒ 1）
    int lh = 1;
    int tx_ctx = 1;      // dav1d t_dim->ctx
    int szctx = 2;       // dav1d tx2dszctx
    int eob_ns = 7;      // eob_bin 的符号数
    int scan_count = 64; // 扫描表里属于本 txb 的位置数（64x64 只有 1024）
    int lv_log2 = 3;     // 系数坐标换算用的像素 log2（64x64 编不了 32x32 以外）
};

SquareTx square_tx(int w, int h) {
    SquareTx t;
    t.lw = (w >= 64 ? 4 : (w == 32 ? 3 : (w == 16 ? 2 : (w == 8 ? 1 : 0))));
    t.lh = (h >= 64 ? 4 : (h == 32 ? 3 : (h == 16 ? 2 : (h == 8 ? 1 : 0))));
    t.tx_ctx = std::min(std::max(t.lw, t.lh), 4);
    t.szctx = std::min(t.lw, 3) + std::min(t.lh, 3);
    t.eob_ns = 4 + t.szctx + 1;
    t.scan_count = std::min(w, 32) * std::min(h, 32);
    t.lv_log2 = std::min(std::max(w, h), 32) >= 32 ? 5 : (std::max(w, h) >= 16 ? 4 : 3);
    return t;
}

// 写一个方形 txb 的全部系数符号。q 必须按列主序（idx = col * h + row）存，
// 与扫描表 rc 同一口径。返回 false 表示这块全零，调用方据此写 txb_skip=1，
// 不能自己再写 eob 符号。
bool write_residual_tx(RangeEncoder& enc, const std::int16_t* q, int w, int h,
                       bool chroma, int dc_sign_ctx, int y_mode, int base_q_idx) {
    const std::uint16_t* scan = av1_scan_table(w, h);
    // 8x8 的表还留在 coef_cdf_data.hpp（kScan8x8），4x4 有自己那条 DC-only
    // 快捷路径，都不走这里。以前这里直接 return false，8x8 色度块就会「写了
    // txb_skip=0 却一个系数都不写」，解码端立刻判帧损坏——16x16 一开就整帧
    // 解不出来的直接原因就是这条。
    if (scan == nullptr) {
        if (w == 8 && h == 8) {
            scan = kScan8x8;
        } else {
            return false;
        }
    }
    const SquareTx info = square_tx(w, h);

    int eob = 0;
    for (int i = info.scan_count - 1; i >= 0; --i) {
        if (q[static_cast<std::size_t>(scan[i])] != 0) {
            eob = i + 1;
            break;
        }
    }
    if (eob == 0) return false;

    if (!chroma && std::getenv("TC_Q16")) {
        std::fprintf(stderr, "Q eob=%d:", eob - 1);
        for (int i = eob - 1; i >= 0; --i)
            std::fprintf(stderr, " %d", std::abs(q[static_cast<std::size_t>(scan[i])]));
        std::fputc('\n', stderr);
    }

    // tx_type 符号：reduced_tx_set=1 时，帧内且变换最短边 <= 16x16 走
    // txtp_intra2[t_dim->min][y_mode]（5 符号，DCT_DCT 的索引是 1）；
    // 32x32 / 64x64 的 tx_type 由规范隐含为 DCT_DCT（dav1d 里
    // t_dim->max + intra >= TX_64X64 直接给出，不读符号）；色度的 tx_type
    // 由 uv_mode 查表得出，也不读符号。
    // 注意 CDF 的第一维是 t_dim->min（4x4 ⇒ 0、8x8 ⇒ 1、16x16 ⇒ 2）。
    if (!chroma && w <= 16 && h <= 16)
        write_symbol_adaptive(enc, kDefaultCdf.m.txtp_intra2[std::min(info.lw, info.lh)][y_mode],
                              5, 1);
    ETRACE("TX16 TXTYPE lw=%d lh=%d chroma=%d rng=%u", info.lw, info.lh,
           chroma ? 1 : 0, enc.range());

    CoefficientEncoder coef_enc{enc, {},
                               coef_class(coef_qcat(base_q_idx), info.tx_ctx, info.szctx,
                                          chroma ? 1 : 0),
                               info.lv_log2};

    const int last = eob - 1;
    int eob_sym = last;
    int eob_k = 0;
    if (last >= 2) {
        int lg = 0;
        while ((1 << (lg + 1)) <= last) ++lg;
        eob_k = lg - 1;
        eob_sym = eob_k + 2;
    }
    write_symbol_adaptive(enc, coef_enc.coef.eob_bin, coef_enc.coef.eob_ns, eob_sym);
    ETRACE("TX16 EOBBIN sym=%d ns=%d rng=%u", eob_sym, coef_enc.coef.eob_ns, enc.range());
    if (eob_sym > 1) {
        const int hi = (last >> eob_k) & 1;
        const int extra = last & ((1 << eob_k) - 1);
        write_bool_adaptive(enc, coef_enc.coef.eob_hi_bit[eob_k], hi);
        for (int i = eob_k - 1; i >= 0; --i) enc.write_bool((extra >> i) & 1, kEquiprobable);
    }

    const int eob_rc = scan[eob - 1];
    // dav1d：ctx = 1 + (last > 2 << szctx) + (last > 4 << szctx)。szctx 按本
    // txb 自己的档位取，16x16 是 4（阈值 32 / 64），32x32 起是 6（128 / 256）。
    const unsigned eob_ctx = eob == 1
                                 ? 0u
                                 : static_cast<unsigned>(1 + (last > (2 << info.szctx)) +
                                                         (last > (4 << info.szctx)));
    coef_enc.write_eob_token(eob_ctx, eob_rc,
                             std::abs(q[static_cast<std::size_t>(eob_rc)]), eob == 1);

    for (int i = eob - 2; i >= 0; --i) {
        const int rc = scan[i];
        coef_enc.write_token(coef_enc.low_ctx(rc), rc,
                             std::abs(q[static_cast<std::size_t>(rc)]));
    }

    const int dc_value = q[0];
    if (dc_value != 0) {
        write_bool_adaptive(enc, coef_enc.coef.dc_sign[std::min(dc_sign_ctx, 2)],
                            dc_value < 0 ? 1 : 0);
        const int dc_mag = std::abs(dc_value);
        if (dc_mag >= 15) write_golomb(enc, dc_mag - 15);
    }
    for (int i = 1; i <= eob - 1; ++i) {
        const int rc = scan[i];
        const int value = q[static_cast<std::size_t>(rc)];
        if (value == 0) continue;
        enc.write_bool(value < 0 ? 1 : 0, kEquiprobable);
        const int mag = std::abs(value);
        if (mag >= 15) write_golomb(enc, mag - 15);
    }
    ETRACE("TX16 DONE eob=%d rng=%u", eob, enc.range());
    return true;
}

std::string wrap_tile_data(const std::string& tile_data) {
    // 单 tile 时 tile_start_and_end_present_flag / tile_size 都不存在（spec 5.11.1，
    // libaom `av1_get_tile_obu_header_size` 在 tiles_log2 为 0 时返回 0 字节），
    // OBU 载荷就是裸 tile data。
    return tile_data;
}

}  // namespace

// common_data.h 的 intra_mode_context：上/左块模式折叠成 kfym 的上下文。
constexpr int kIntraModeContext[13] = {0, 1, 2, 3, 4, 4, 4, 4, 3, 0, 1, 2, 0};

// 单块的帧内模式语法，顺序与 read_intra_frame_mode_info 一致：
// skip → y_mode → angle_delta → uv_mode → cfl_alpha → filter_intra。
// cdef_bits > 0 且 skip == 0 时，紧跟 skip 之后写 cdef_idx 的裸比特
// （解码端在 64x64 区域首个非 skip 块用 dav1d_msac_decode_bools 读 n_bits 位）。
void write_cdef_idx(RangeEncoder& enc, int cdef_bits, int cdef_idx) {
    for (int bit = cdef_bits - 1; bit >= 0; --bit)
        enc.write_bool((cdef_idx >> bit) & 1, kEquiprobable);
}

void write_block_mode(RangeEncoder& enc, const CdfDefaultContext& cdf,
                      const BlockMode8x8& m, int above_ctx, int left_ctx,
                      int skip_ctx, int skip, int cdef_bits = 0,
                      int cdef_idx = 0, int filter_intra_row = 3) {
    ETRACE("BLKMODE rng=%u y=%d skip=%d", enc.range(), m.y_mode, skip);
    write_bool_adaptive(enc, cdf.m.skip[skip_ctx], skip);
    ETRACE("ESKIP sctx=%d skip=%d f=%u rng=%u", skip_ctx, skip, cdf.m.skip[skip_ctx][0], enc.range());
    if (cdef_bits > 0 && skip == 0) write_cdef_idx(enc, cdef_bits, cdef_idx);
    {
        const auto& sh = enc.cdf_shadow(cdf.kfym[above_ctx][left_ctx], N_INTRA_PRED_MODES);
        ETRACE("EYCDF default0=%u shadow0=%u shadow1=%u", cdf.kfym[above_ctx][left_ctx][0], sh[0], sh[1]);
    }
    write_symbol_adaptive(enc, cdf.kfym[above_ctx][left_ctx], N_INTRA_PRED_MODES, m.y_mode);
    ETRACE("EYMODE actx=%d lctx=%d y=%d rng=%u", above_ctx, left_ctx, m.y_mode, enc.range());
    if (m.y_mode >= 1 && m.y_mode <= 8) {
        // angle_delta 的 CDF 以 mode - V_PRED 为索引，符号值 = delta + 3。
        write_symbol_adaptive(enc, cdf.m.angle_delta[m.y_mode - 1], 7, m.angle_delta + 3);
    }
    write_symbol_adaptive(enc, cdf.m.uv_mode[1][m.y_mode], N_UV_INTRA_PRED_MODES, m.uv_mode);
    ETRACE("EUVMODE uv=%d rng=%u", m.uv_mode, enc.range());
    if (m.uv_mode == CFL_PRED) {
        write_symbol_adaptive(enc, cdf.m.cfl_sign, 8, m.cfl_signs);
        const int sign = m.cfl_signs + 1;
        const int sign_u = (sign * 86) >> 8;
        const int sign_v = sign - 3 * sign_u;
        if (sign_u) {
            const int ctx = (sign_u == 2 ? 3 : 0) + sign_v;
            write_symbol_adaptive(enc, cdf.m.cfl_alpha[ctx], 16, m.cfl_u_idx);
        }
        if (sign_v) {
            const int ctx = (sign_v == 2 ? 3 : 0) + sign_u;
            write_symbol_adaptive(enc, cdf.m.cfl_alpha[ctx], 16, m.cfl_v_idx);
        }
    }
    if (m.y_mode == DC_PRED) {
        // 这一行的下标跟块尺寸走：dav1d 是 use_filter_intra[bs - BS_32x32]，
        // 而本仓的表按方形尺寸降序排在同一个数组里（0 = 4x4 … 3 = 8x8、
        // 6 = 16x16、9 = 32x32）。以前写死 [3]，只对 8x8 是对的；16x16 因为
        // kUnit16Modes 里剔掉了 DC_PRED 一直没暴露，32x32 一开就会在 DC 块上
        // 用错概率表，解码端从这块的 filter_intra 符号起分叉。
        write_bool_adaptive(enc, cdf.m.use_filter_intra[filter_intra_row],
                            m.filter_intra >= 0 ? 1 : 0);
        if (m.filter_intra >= 0)
            write_symbol_adaptive(enc, cdf.m.filter_intra, 5, m.filter_intra);
    }
}

void write_block_mode(RangeEncoder& enc, const CdfDefaultContext& cdf, int mode,
                      int angle_delta, int above_ctx, int left_ctx, int skip_ctx,
                      int skip) {
    BlockMode8x8 m;
    m.y_mode = mode;
    m.angle_delta = angle_delta;
    write_block_mode(enc, cdf, m, above_ctx, left_ctx, skip_ctx, skip);
}

// 4x4 粒度的残差上下文视图：0x40 表示该 4x4 无残差，低 6 位是 cul_level，
// bit7 是 DC 符号。空视图保持旧探针的「首块」上下文。
struct ResidualCtxView {
    std::uint8_t* data = nullptr;
    int rows = 0;
    int cols = 0;
};

// inter=false 走帧内 txtp_intra2，inter=true 走帧间 txtp_inter3。
void write_residual_block(RangeEncoder& enc, const Residual8x8& residual,
                          bool inter, const ResidualCtxView& ctx = {},
                          int mi_col = 0, int mi_row = 0, int y_mode = 0,
                          int base_q_idx = 100, const Residual8x8* residual_u = nullptr,
                          const Residual8x8* residual_v = nullptr, int uv_ctx_u = 7,
                          int uv_ctx_v = 7, bool with_uv = true,
                          int uv_dcsign_u = 0, int uv_dcsign_v = 0) {
    const CoefCdfSet cc = coef_cdf_set(base_q_idx);
    bool all_zero = true;
    for (auto v : residual.coeff) all_zero = all_zero && (v == 0);

    // 8x8 亮度块的块尺寸等于变换尺寸，dav1d get_skip_ctx 直接返回 0；
    // 只有块大于变换块时才用邻居 res_ctx 查 kSkipCtxLuma。
    const auto at = [&](int c, int r) -> int {
        if (!ctx.data || c < 0 || r < 0 || c >= ctx.cols || r >= ctx.rows) return 0x40;
        return ctx.data[static_cast<std::size_t>(r) * static_cast<std::size_t>(ctx.cols) +
                        static_cast<std::size_t>(c)];
    };
    int dc_sign_ctx = 0;
    if (ctx.data) {
        // dav1d get_dc_sign_ctx(TX_8X8)：邻居数的不是符号本身，而是 level 字节的
        // 高两位——0x40（正）>>6 = 1，0xC0（负）>>6 = 3，0x00（零）>>6 = 0；
        // 8x8 取上 2 + 左 2 共四个邻居，s = 和 - 4，再夹到 0..2。
        // 早先按「正 +1 / 负 -1，按 sum 正负分 0/1/2」算是反的：正邻居会被判成
        // ctx 2、负邻居判成 ctx 1，而 dav1d 恰恰相反（无负邻居→0，有负→1/2）。
        const auto sign = [&](int c, int r) { return (at(c, r) & 0xC0) >> 6; };
        const int sum = sign(mi_col, mi_row - 1) + sign(mi_col + 1, mi_row - 1) +
                        sign(mi_col - 1, mi_row) + sign(mi_col - 1, mi_row + 1);
        // dav1d 收尾不是「把和夹到 0..2」，而是 (s != 0) + (s > 0)：s<0 判 1、
        // s==0 判 0、s>0 判 2。早先按 clamp(s,0,2) 算，负邻居多的块全被压成
        // ctx 0，解码端却取 ctx 1，第二个亮度块起 dc_sign 就用了不同的概率表
        // （第 72 个 CDF 符号处分叉，f=17768 vs 19712）。
        const int ds = sum - 4;
        dc_sign_ctx = (ds != 0) + (ds > 0);
    }

    const std::uint16_t* tx_skip_cdf = cc.skip_luma8x8[0];
    write_bool_adaptive(enc, tx_skip_cdf, all_zero ? 1 : 0);
    ETRACE("TXBSKIP all_skip=%d f=%d rng=%u", all_zero ? 1 : 0,
           tx_skip_cdf[0], enc.range());
    if (!all_zero)
        write_residual(enc, residual, inter, dc_sign_ctx, y_mode, base_q_idx);

    // U/V 各一个 4x4 变换块（4:2:0）。残差全零时写 txb_skip=1（与原行为一致）；
    // 有残差时写 txb_skip=0 并跟完整的 4x4 系数语法。此前这里恒写 1，
    // 色度信息整块被丢弃，是画面变灰的直接原因。
    const Residual8x8* uv_planes[2] = {residual_u, residual_v};
    for (int p = 0; p < 2 && with_uv; ++p) {
        bool uv_zero = true;
        // 4:2:0 下每个 8x8 亮度块必然跟一个 U 和一个 V 的 4x4 变换块。
        // 这里曾经用环境变量 TC_ENABLE_UV 关掉色度语法，导致真实码流里
        // 根本没有色度块、解码端在第一个块之后整体错位——不留开关。
        if (uv_planes[p] != nullptr)
            for (int i = 0; i < 16; ++i) uv_zero = uv_zero && (uv_planes[p]->coeff[i] == 0);
        // dav1d get_skip_ctx(chroma)：7 + 上/左 lcoef 是否非零（4:2:0 下块宽高
        // 减半后仍等于变换尺寸，not_one_blk = 0）。
        write_bool_adaptive(enc, cc.skip_chroma4x4[p == 0 ? uv_ctx_u : uv_ctx_v],
                            uv_zero ? 1 : 0);
        ETRACE("UVSKIP plane=%d ctx=%d cdf0=%u skip=%d rng=%u", p, (p == 0 ? uv_ctx_u : uv_ctx_v), cc.skip_chroma4x4[p == 0 ? uv_ctx_u : uv_ctx_v][0], uv_zero ? 1 : 0, enc.range());
        if (!uv_zero)
            write_residual_uv(enc, *uv_planes[p], p == 0 ? uv_dcsign_u : uv_dcsign_v,
                              base_q_idx);
    }

    if (ctx.data) {
        int cul = 0;
        for (auto v : residual.coeff) cul += std::abs(v);
        const int sign_bit = all_zero || residual.coeff[0] == 0
                                 ? 0x40
                                 : (residual.coeff[0] < 0 ? 0 : 0x80);
        const int value = all_zero ? 0x40 : (std::min(cul, 63) | sign_bit);
        for (int r = 0; r < 2; ++r) {
            for (int c = 0; c < 2; ++c) {
                if (mi_col + c >= ctx.cols || mi_row + r >= ctx.rows) continue;
                ctx.data[static_cast<std::size_t>(mi_row + r) * static_cast<std::size_t>(ctx.cols) +
                         static_cast<std::size_t>(mi_col) + static_cast<std::size_t>(c)] =
                    static_cast<std::uint8_t>(value);
            }
        }
    }
}

// 色度系数网格：4x4 色度 4x4 格，比亮度 mi 网格小一半。lvl 是 skip ctx 用的
// 「0x40 = 无系数」口径，sgn 是 dc_sign ctx 只取高两位的那一份（两者口径
// 不同，不能合成一张表：0x00 在 skip 口径里是「有系数且 levels 为 0」，
// 在 dc_sign 口径里却是「负 DC」）。
struct ChromaCoefGrid {
    std::uint8_t* lvl_u = nullptr;
    std::uint8_t* lvl_v = nullptr;
    std::uint8_t* sgn_u = nullptr;
    std::uint8_t* sgn_v = nullptr;
    int cols = 0;
    int rows = 0;
};

// lcoef 字节：低 6 位 cul_level 截到 63，bit7 = DC 负，bit6 = DC 正/无系数。
// 与 dav1d `*res_ctx = umin(cul_level, 63) | dc_sign_level` 同一口径。
std::uint8_t coef_ctx_byte(bool all_zero, const std::int16_t* q, int n) {
    if (all_zero) return 0x40;
    std::int64_t cul = 0;
    for (int i = 0; i < n; ++i) cul += std::abs(q[i]);
    const int sign_bit = q[0] == 0 ? 0x40 : (q[0] < 0 ? 0x00 : 0x80);
    return static_cast<std::uint8_t>(std::min<std::int64_t>(cul, 63) | sign_bit);
}

// 16x16 单元的残差语法：亮度 1 个 16x16 txb + 色度 U/V 各 1 个 8x8 txb。
// 上下文全部按 dav1d get_skip_ctx / get_dc_sign_ctx 算：
//   · 亮度块尺寸 == 变换尺寸（TX_MODE_LARGEST 下 16x16 块就是一个 16x16 txb）
//     ⇒ skip ctx 恒 0，根本不查 res_ctx；dc_sign 取上 4 + 左 4 共 8 个 4x4
//     邻居，s = 和 - 8；
//   · 色度 8x8：块宽高减半后仍等于变换尺寸 ⇒ not_one_blk = 0，skip ctx =
//     7 + (上 2 格任一有系数) + (左 2 格任一有系数)；dc_sign 取上 2 + 左 2，
//     s = 和 - 4。
// [以前只有 4x4 色度那一套口径（上 1 + 左 1、s - 2），照搬到 8x8 色度上
//  等于少读一半邻居：前一块有残差、后一块读出 7 号 ctx，解码端读的是 9 号，
//  色度第一个带残差的块之后就地分叉。]
void write_residual_block16(RangeEncoder& enc, const Residual16x16& luma,
                            const Residual8x8& u, const Residual8x8& v,
                            const ResidualCtxView& ctx, int mi_col, int mi_row,
                            int y_mode, int base_q_idx, const ChromaCoefGrid& cg,
                            int ucx, int ucy) {
    const int qcat = coef_qcat(base_q_idx);
    const auto at = [&](int c, int r) -> int {
        if (ctx.data == nullptr || c < 0 || r < 0 || c >= ctx.cols || r >= ctx.rows) return 0x40;
        return ctx.data[static_cast<std::size_t>(r) * static_cast<std::size_t>(ctx.cols) +
                        static_cast<std::size_t>(c)];
    };

    bool y_zero = true;
    for (const auto c : luma.coeff) y_zero = y_zero && (c == 0);

    int dc_sign_ctx = 0;
    if (ctx.data) {
        const auto sign = [&](int c, int r) { return (at(c, r) & 0xC0) >> 6; };
        const int sum = sign(mi_col, mi_row - 1) + sign(mi_col + 1, mi_row - 1) +
                        sign(mi_col + 2, mi_row - 1) + sign(mi_col + 3, mi_row - 1) +
                        sign(mi_col - 1, mi_row) + sign(mi_col - 1, mi_row + 1) +
                        sign(mi_col - 1, mi_row + 2) + sign(mi_col - 1, mi_row + 3);
        const int ds = sum - 8;
        dc_sign_ctx = (ds != 0) + (ds > 0);
    }

    if (std::getenv("TC_DQ16") && (mi_col == 8 || mi_col == 16) && (mi_row == 8 || mi_row == 24)) {
        std::fprintf(stderr, "DQ16 %d %d", mi_row, mi_col);
        for (int i = 0; i < 256; ++i) std::fprintf(stderr, " %d", (int)luma.coeff[i]);
        std::fputc('\n', stderr);
    }

    const CoefCdfClass ycat = coef_class(qcat, 2, 4, 0);
    write_bool_adaptive(enc, ycat.skip[0], y_zero ? 1 : 0);
    ETRACE("TX16 YSKIP sctx=0 skip=%d rng=%u", y_zero ? 1 : 0, enc.range());
    if (!y_zero)
        write_residual_tx(enc, luma.coeff.data(), 16, 16, /*chroma=*/false, dc_sign_ctx,
                          y_mode, base_q_idx);

    const Residual8x8* planes[2] = {&u, &v};
    for (int p = 0; p < 2; ++p) {
        const Residual8x8& r = *planes[p];
        std::uint8_t* lvl = p == 0 ? cg.lvl_u : cg.lvl_v;
        std::uint8_t* sgn = p == 0 ? cg.sgn_u : cg.sgn_v;
        const auto cell = [&](std::uint8_t* grid, int dx, int dy) -> int {
            if (grid == nullptr) return 0x40;
            if (ucx + dx < 0 || ucy + dy < 0 || ucx + dx >= cg.cols || ucy + dy >= cg.rows)
                return 0x40;
            return grid[static_cast<std::size_t>(ucy + dy) * static_cast<std::size_t>(cg.cols) +
                        static_cast<std::size_t>(ucx + dx)];
        };
        const int sctx = 7 +
                         ((cell(lvl, 0, -1) != 0x40) || (cell(lvl, 1, -1) != 0x40) ? 1 : 0) +
                         ((cell(lvl, -1, 0) != 0x40) || (cell(lvl, -1, 1) != 0x40) ? 1 : 0);
        const int ds = (((cell(sgn, 0, -1) & 0xC0) >> 6) +
                        ((cell(sgn, 1, -1) & 0xC0) >> 6) +
                        ((cell(sgn, -1, 0) & 0xC0) >> 6) +
                        ((cell(sgn, -1, 1) & 0xC0) >> 6)) - 4;
        const int uv_dcsign = (ds != 0) + (ds > 0);
        bool zero = true;
        for (int i = 0; i < 64; ++i) zero = zero && (r.coeff[static_cast<std::size_t>(i)] == 0);
        if (std::getenv("TC_UVC")) std::fprintf(stderr, "UV8BLK plane=%d zero=%d sctx=%d n=%d\n", p, zero?1:0, sctx, (int)(r.coeff[0]));
        write_bool_adaptive(enc, coef_class(qcat, 1, 2, 1).skip[sctx], zero ? 1 : 0);
        ETRACE("TX16 UVSKIP plane=%d sctx=%d skip=%d rng=%u", p, sctx, zero ? 1 : 0,
               enc.range());
        if (!zero)
            write_residual_tx(enc, r.coeff.data(), 8, 8, /*chroma=*/true, uv_dcsign,
                              y_mode, base_q_idx);
    }

    if (ctx.data) {
        const std::uint8_t value = coef_ctx_byte(y_zero, luma.coeff.data(), 256);
        for (int r = 0; r < 4; ++r) {
            for (int c = 0; c < 4; ++c) {
                if (mi_col + c >= ctx.cols || mi_row + r >= ctx.rows) continue;
                ctx.data[static_cast<std::size_t>(mi_row + r) *
                             static_cast<std::size_t>(ctx.cols) +
                         static_cast<std::size_t>(mi_col) + static_cast<std::size_t>(c)] = value;
            }
        }
    }
    for (int p = 0; p < 2; ++p) {
        const Residual8x8& r = *planes[p];
        std::uint8_t* lvl = p == 0 ? cg.lvl_u : cg.lvl_v;
        std::uint8_t* sgn = p == 0 ? cg.sgn_u : cg.sgn_v;
        if (lvl == nullptr || sgn == nullptr) continue;
        bool zero = true;
        for (int i = 0; i < 64; ++i) zero = zero && (r.coeff[static_cast<std::size_t>(i)] == 0);
        const std::uint8_t value = coef_ctx_byte(zero, r.coeff.data(), 64);
        const std::uint8_t sign_only =
            zero ? 0x40
                 : (r.coeff[0] == 0 ? 0x40 : (r.coeff[0] < 0 ? 0x00 : 0x80));
        for (int dy = 0; dy < 2; ++dy) {
            for (int dx = 0; dx < 2; ++dx) {
                if (ucx + dx >= cg.cols || ucy + dy >= cg.rows) continue;
                const std::size_t slot =
                    static_cast<std::size_t>(ucy + dy) * static_cast<std::size_t>(cg.cols) +
                    static_cast<std::size_t>(ucx + dx);
                lvl[slot] = value;
                sgn[slot] = sign_only;
            }
        }
    }
}

// 32x32 单元的残差语法：亮度 1 个 32x32 txb + 色度 U/V 各 1 个 16x16 txb。
// 规则还是 dav1d 那两条，变的只是「读几格邻居」：
//   · 亮度块尺寸 == 变换尺寸（TX_MODE_LARGEST 下 32x32 块就是一个 32x32 txb）
//     ⇒ skip ctx 恒 0，不查 res_ctx；dc_sign 取上 8 + 左 8 共 16 个 4x4 邻居
//     （TX_32X32 那一档），s = 和 - 16；
//   · 色度 16x16：块宽高减半后仍等于变换尺寸 ⇒ not_one_blk = 0，skip ctx =
//     7 + (上 4 格任一有系数) + (左 4 格任一有系数)；dc_sign 取上 4 + 左 4，
//     s = 和 - 8（TX_16X16 那一档）。
// [以前 8x8 色度那套是上 2 + 左 2、s - 4，照搬到 16x16 色度上等于只读一半
//  邻居：前一块有残差时编码端读出 7 号 ctx、解码端读的是 8 号，色度第一个
//  带残差的块之后就地分叉。]
void write_residual_block32(RangeEncoder& enc, const Residual32x32& luma,
                            const Residual16x16& u, const Residual16x16& v,
                            const ResidualCtxView& ctx, int mi_col, int mi_row,
                            int y_mode, int base_q_idx, const ChromaCoefGrid& cg,
                            int ucx, int ucy) {
    const int qcat = coef_qcat(base_q_idx);
    const auto at = [&](int c, int r) -> int {
        if (ctx.data == nullptr || c < 0 || r < 0 || c >= ctx.cols || r >= ctx.rows) return 0x40;
        return ctx.data[static_cast<std::size_t>(r) * static_cast<std::size_t>(ctx.cols) +
                        static_cast<std::size_t>(c)];
    };

    bool y_zero = true;
    for (const auto c : luma.coeff) y_zero = y_zero && (c == 0);

    int dc_sign_ctx = 0;
    if (ctx.data) {
        const auto sign = [&](int c, int r) { return (at(c, r) & 0xC0) >> 6; };
        int sum = 0;
        for (int i = 0; i < 8; ++i) {
            sum += sign(mi_col + i, mi_row - 1);
            sum += sign(mi_col - 1, mi_row + i);
        }
        const int ds = sum - 16;
        dc_sign_ctx = (ds != 0) + (ds > 0);
    }

    const CoefCdfClass ycat = coef_class(qcat, 3, 6, 0);
    write_bool_adaptive(enc, ycat.skip[0], y_zero ? 1 : 0);
    ETRACE("TX32 YSKIP sctx=0 skip=%d rng=%u", y_zero ? 1 : 0, enc.range());
    if (!y_zero)
        write_residual_tx(enc, luma.coeff.data(), 32, 32, /*chroma=*/false, dc_sign_ctx,
                          y_mode, base_q_idx);

    const Residual16x16* planes[2] = {&u, &v};
    for (int p = 0; p < 2; ++p) {
        const Residual16x16& r = *planes[p];
        std::uint8_t* lvl = p == 0 ? cg.lvl_u : cg.lvl_v;
        std::uint8_t* sgn = p == 0 ? cg.sgn_u : cg.sgn_v;
        const auto cell = [&](std::uint8_t* grid, int dx, int dy) -> int {
            if (grid == nullptr) return 0x40;
            if (ucx + dx < 0 || ucy + dy < 0 || ucx + dx >= cg.cols || ucy + dy >= cg.rows)
                return 0x40;
            return grid[static_cast<std::size_t>(ucy + dy) * static_cast<std::size_t>(cg.cols) +
                        static_cast<std::size_t>(ucx + dx)];
        };
        // 上 4 格 / 左 4 格任一非 0x40 就各记 1（dav1d 是按 uint32 一次比
        // 0x40404040，等价于"这 4 格里有没有一个不是 0x40"）。
        bool up_nz = false, left_nz = false;
        for (int i = 0; i < 4; ++i) {
            up_nz = up_nz || (cell(lvl, i, -1) != 0x40);
            left_nz = left_nz || (cell(lvl, -1, i) != 0x40);
        }
        const int sctx = 7 + (up_nz ? 1 : 0) + (left_nz ? 1 : 0);
        int sgsum = 0;
        for (int i = 0; i < 4; ++i) {
            sgsum += (cell(sgn, i, -1) & 0xC0) >> 6;
            sgsum += (cell(sgn, -1, i) & 0xC0) >> 6;
        }
        const int ds = sgsum - 8;
        const int uv_dcsign = (ds != 0) + (ds > 0);
        bool zero = true;
        for (const auto c : r.coeff) zero = zero && (c == 0);
        write_bool_adaptive(enc, coef_class(qcat, 2, 4, 1).skip[sctx], zero ? 1 : 0);
        ETRACE("TX32 UVSKIP plane=%d sctx=%d skip=%d rng=%u", p, sctx, zero ? 1 : 0,
               enc.range());
        if (!zero)
            write_residual_tx(enc, r.coeff.data(), 16, 16, /*chroma=*/true, uv_dcsign,
                              y_mode, base_q_idx);
    }

    if (ctx.data) {
        // 亮度 32x32 = 8x8 个 4x4 格，四边长一截，回写照样铺满整块。
        const std::uint8_t value = coef_ctx_byte(y_zero, luma.coeff.data(), 1024);
        for (int r = 0; r < 8; ++r) {
            for (int c = 0; c < 8; ++c) {
                if (mi_col + c >= ctx.cols || mi_row + r >= ctx.rows) continue;
                ctx.data[static_cast<std::size_t>(mi_row + r) *
                             static_cast<std::size_t>(ctx.cols) +
                         static_cast<std::size_t>(mi_col) + static_cast<std::size_t>(c)] = value;
            }
        }
    }
    for (int p = 0; p < 2; ++p) {
        const Residual16x16& r = *planes[p];
        std::uint8_t* lvl = p == 0 ? cg.lvl_u : cg.lvl_v;
        std::uint8_t* sgn = p == 0 ? cg.sgn_u : cg.sgn_v;
        if (lvl == nullptr || sgn == nullptr) continue;
        bool zero = true;
        for (const auto c : r.coeff) zero = zero && (c == 0);
        const std::uint8_t value = coef_ctx_byte(zero, r.coeff.data(), 256);
        const std::uint8_t sign_only =
            zero ? 0x40
                 : (r.coeff[0] == 0 ? 0x40 : (r.coeff[0] < 0 ? 0x00 : 0x80));
        for (int dy = 0; dy < 4; ++dy) {
            for (int dx = 0; dx < 4; ++dx) {
                if (ucx + dx >= cg.cols || ucy + dy >= cg.rows) continue;
                const std::size_t slot =
                    static_cast<std::size_t>(ucy + dy) * static_cast<std::size_t>(cg.cols) +
                    static_cast<std::size_t>(ucx + dx);
                lvl[slot] = value;
                sgn[slot] = sign_only;
            }
        }
    }
}

void write_zero_residual(RangeEncoder& enc, const Residual8x8& residual) {
    write_residual_block(enc, residual, /*inter=*/false);
}

// 8x8 层的划分符号：read_partition 在 bsize >= BLOCK_8X8 且 has_rows/has_cols
// 为真时读一个 4 符号 partition_cdf（仓内 bl 索引 4 即 8x8 层）。帧左上角的
// 上下文是 0（上/左邻居都不在帧内），随后 PARTITION_NONE 会把上下文置回 0，
// 因此本帧所有块的上下文都是 0。
void write_partition_none(RangeEncoder& enc, const CdfDefaultContext& cdf) {
    write_symbol_adaptive(enc, cdf.m.partition[4][0], 4, 0 /* PARTITION_NONE */);
}

// 帧右边界（has_rows && !has_cols）的 2 符号划分：read_partition 用
// partition_gather_horz_alike 把 partition_cdf 折叠成 {VERT, SPLIT}，
// 符号 1 表示 SPLIT。8x16 帧宽只有 2 个 mi，16x16 那一层必然走到这里。
// 折叠后的 CDF 只有一项：cdf[0] = 被剔除类型的概率和（即 SPLIT 侧的区间）。
void write_partition_split_at_right_edge(RangeEncoder& enc,
                                         const CdfDefaultContext& cdf, int level) {
    const std::uint16_t* in = cdf.m.partition[level][0];
    int sum = 0;
    for (int sym :
         {PARTITION_H, PARTITION_SPLIT, PARTITION_T_TOP_SPLIT, PARTITION_T_BOTTOM_SPLIT,
          PARTITION_T_LEFT_SPLIT, PARTITION_H4})
        sum += (sym > 0 ? in[sym - 1] : 32768) - in[sym];
    std::uint16_t cdf2[2] = {static_cast<std::uint16_t>(sum), 0};
    write_symbol_adaptive(enc, cdf2, 2, 1 /* PARTITION_SPLIT */);
}

std::string write_tile_group_8x8(bool cdf_update) {
    // 全零残差也必须有 tx_skip（亮度）与两条色度 all_zero 符号，否则真实解码器
    // 会在 tile data 末尾读不到符号而判 corrupt。因此直接复用残差路径。
    return write_tile_group_8x8(Residual8x8{}, cdf_update);
}

std::string write_tile_group_8x8(const Residual8x8& residual, bool cdf_update) {
    const CdfDefaultContext& cdf = kDefaultCdf;
    RangeEncoder enc;
    if (std::getenv("TERMCHART_AV1_SYM")) std::fprintf(stderr, "ENCBEGIN fn=%s\n", __func__);
    enc.set_cdf_update(cdf_update);
    write_partition_none(enc, cdf);
    write_block_mode(enc, cdf, SMOOTH_PRED, 0, 0, 0, 0, 0);
    write_zero_residual(enc, residual);
    return wrap_tile_data(enc.finish());
}

std::string write_tile_group_8x16(const Residual8x8& residual_a, int mode_b,
                                  int angle_delta_b, bool cdf_update,
                                  CdfShadowStore* adapt) {
    BlockMode8x8 m;
    m.y_mode = mode_b;
    m.angle_delta = angle_delta_b;
    return write_tile_group_8x16(residual_a, m, cdf_update, adapt);
}

std::string write_tile_group_8x16(const Residual8x8& residual_a,
                                  const BlockMode8x8& mode_b, bool cdf_update,
                                  CdfShadowStore* adapt) {
    // 必须引用同一张静态默认表：CdfShadowStore 以 CDF 表地址为键，局部拷贝会让
    // 帧间继承拿到另一组键，写端概率退回默认值而与解码端（继承参考帧）分歧。
    const CdfDefaultContext& cdf = kDefaultCdf;
    RangeEncoder enc;
    if (std::getenv("TERMCHART_AV1_SYM")) std::fprintf(stderr, "ENCBEGIN fn=%s\n", __func__);
    enc.set_cdf_update(cdf_update);
    if (adapt) enc.attach_cdf_shadow(adapt);
    // 16x16 层（level 3）：帧宽 2 个 mi，走右边界折叠 CDF，选 PARTITION_SPLIT，
    // 让下面两个 8x8 块各自带独立的模式信息。
    write_partition_split_at_right_edge(enc, cdf, 3);
    // 块 A（上 8x8）：带残差，用来给块 B 提供非平坦的上边界。
    write_partition_none(enc, cdf);
    write_block_mode(enc, cdf, SMOOTH_PRED, 0, 0, 0, 0, 0);
    write_zero_residual(enc, residual_a);

    // 块 B（下 8x8）：skip=1 → 没有任何残差符号，recon 就等于预测块。
    write_partition_none(enc, cdf);
    // 上方邻居是 SMOOTH_PRED（context 0），左侧不存在（按 DC_PRED → context 0）。
    write_block_mode(enc, cdf, mode_b,
                     kIntraModeContext[SMOOTH_PRED], kIntraModeContext[DC_PRED],
                     0, 1);
    return wrap_tile_data(enc.finish());
}

// 阶段七接线：块 A 是 64x64 区域内首个非 skip 块，其 skip=0 之后要写 cdef_idx
// 的 cdef_bits 个裸比特；块 B 保持 skip=1（解码端不会为它读 cdef_idx，
// 也不会把它纳入 CDEF 的 noskip 掩码）。
std::string write_tile_group_8x16_cdef(const Residual8x8& residual_a,
                                       const BlockMode8x8& mode_b,
                                       int cdef_bits, int cdef_idx) {
    const CdfDefaultContext& cdf = kDefaultCdf;
    RangeEncoder enc;
    if (std::getenv("TERMCHART_AV1_SYM")) std::fprintf(stderr, "ENCBEGIN fn=%s\n", __func__);
    write_partition_split_at_right_edge(enc, cdf, 3);
    write_partition_none(enc, cdf);
    BlockMode8x8 mode_a;
    mode_a.y_mode = SMOOTH_PRED;
    write_block_mode(enc, cdf, mode_a, 0, 0, 0, 0, cdef_bits, cdef_idx);
    write_zero_residual(enc, residual_a);

    write_partition_none(enc, cdf);
    write_block_mode(enc, cdf, mode_b,
                     kIntraModeContext[SMOOTH_PRED], kIntraModeContext[DC_PRED],
                     0, 1);
    return wrap_tile_data(enc.finish());
}

// ---------------------------------------------------------------- LR subexp --
// 与 dav1d_msac_decode_subexp 对称：解码是「1 位前缀 + k / k+1 / k+2 个裸比特」，
// 落在 [0,2^k) 用短码、[2^(k+1),2^(k+2)) 用中码、[2^(k+2),2^(k+3)) 用长码。
// 值空间经 inv_recenter 折叠，编码前先把目标值反解成码字 v。
void write_subexp(RangeEncoder& enc, int ref, int n, int k, int target) {
    // inv_recenter 的逆：x >= ref 取偶数码，x < ref 取奇数码，x > 2*ref 直接码。
    int r = ref, x = target;
    if (ref * 2 > n) {  // 解码端对 ref 过半的分布做镜像
        r = n - 1 - ref;
        x = n - 1 - target;
    }
    int v;
    if (x > 2 * r) v = x;
    else if (x >= r) v = 2 * (x - r);
    else v = 2 * (r - x) - 1;

    const int m = 1 << k;
    if (v < m) {
        enc.write_bool(0, kEquiprobable);
        for (int bit = k - 1; bit >= 0; --bit)
            enc.write_bool((v >> bit) & 1, kEquiprobable);
    } else if (v < 2 * m) {
        // 解码端 b1=1,b2=0 ⇒ k 不变、a=1<<k，读 k 位得 [2^k, 2^(k+1))。
        enc.write_bool(1, kEquiprobable);
        enc.write_bool(0, kEquiprobable);
        for (int bit = k - 1; bit >= 0; --bit)
            enc.write_bool(((v - m) >> bit) & 1, kEquiprobable);
    } else if (v < 4 * m) {
        enc.write_bool(1, kEquiprobable);
        enc.write_bool(1, kEquiprobable);
        enc.write_bool(0, kEquiprobable);
        for (int bit = k; bit >= 0; --bit)
            enc.write_bool(((v - 2 * m) >> bit) & 1, kEquiprobable);
    } else {
        enc.write_bool(1, kEquiprobable);
        enc.write_bool(1, kEquiprobable);
        enc.write_bool(1, kEquiprobable);
        for (int bit = k + 1; bit >= 0; --bit)
            enc.write_bool(((v - 4 * m) >> bit) & 1, kEquiprobable);
    }
}

// 阶段七 LR 接线：SB 起始先写亮度 LR 单元参数（在分区符号之前），
// 再写与 CDEF 版本完全相同的块数据。帧头必须是 lr_type_y = WIENER 且色度 NONE。
std::string write_tile_group_8x16_lr(const Residual8x8& residual_a,
                                     const BlockMode8x8& mode_b,
                                     int cdef_bits, int cdef_idx,
                                     const Av1WienerParams& wiener,
                                     bool use_wiener) {
    const CdfDefaultContext& cdf = kDefaultCdf;
    RangeEncoder enc;
    if (std::getenv("TERMCHART_AV1_SYM")) std::fprintf(stderr, "ENCBEGIN fn=%s\n", __func__);
    // use_wiener=true 时写「自适应 bool + 6 个抽头」：参考值取「上一单元」的
    // 默认 (3,-7,15)，因此 ref 分别是 8 / 16 / 32。
    // false 时帧头 lr_type 必须为 NONE（解码端 restore_planes=0，完全不读该域）。
    if (use_wiener) {
        write_bool_adaptive(enc, cdf.m.restore_wiener, 1);
        write_subexp(enc, 8, 16, 1, wiener.v[0] + 5);
        write_subexp(enc, 16, 32, 2, wiener.v[1] + 23);
        write_subexp(enc, 32, 64, 3, wiener.v[2] + 17);
        write_subexp(enc, 8, 16, 1, wiener.h[0] + 5);
        write_subexp(enc, 16, 32, 2, wiener.h[1] + 23);
        write_subexp(enc, 32, 64, 3, wiener.h[2] + 17);
    }

    write_partition_split_at_right_edge(enc, cdf, 3);
    write_partition_none(enc, cdf);
    BlockMode8x8 mode_a;
    mode_a.y_mode = SMOOTH_PRED;
    write_block_mode(enc, cdf, mode_a, 0, 0, 0, 0, cdef_bits, cdef_idx);
    write_zero_residual(enc, residual_a);

    write_partition_none(enc, cdf);
    write_block_mode(enc, cdf, mode_b,
                     kIntraModeContext[SMOOTH_PRED], kIntraModeContext[DC_PRED],
                     0, 1);
    return wrap_tile_data(enc.finish());
}

// 方形 txb 的反量化 + 反变换，与 dav1d inv_txfm_add_c 的顺序一致：
// 行 → idct_inter_shift 移位 → 列 → (x+8)>>4。16x16 那一档的中间移位是 2
// （inv_txfm_fn16( , 16, 16, 2)），8x8 是 1，4x4 是 0——尺寸换档必须跟着换，
// 拿 8x8 的 >>1 套到 16x16 上等于把残差放大一倍。
template <int N>
std::array<std::int32_t, N * N> residual_signal_square(const std::int16_t* q,
                                                       QuantSteps quant) {
    std::int32_t coef[N * N];
    // 系数按列主序存（idx = col * N + row），IDCT 前还原成行主序。
    // 反量化口径跟 dav1d recon_tmpl 一致：(dq * level) >> dq_shift，
    // dq_shift = max(0, t_dim->ctx - 2)：4x4/8x8/16x16 是 0，32x32 是 1，
    // 64x64 是 2。先取绝对值再移位再贴符号——直接对负值做 >> 是向 -inf 取整，
    // 和 dav1d「正数移位后加符号」会差 1，残差越靠边界越明显。
    constexpr int kDqShift = N >= 64 ? 2 : (N >= 32 ? 1 : 0);
    for (int rc = 0; rc < N * N; ++rc) {
        const int col = rc / N, row = rc % N;
        const int dq = rc == 0 ? quant.dc : quant.ac;
        const int v = static_cast<int>(q[rc]);
        const int mag = (v < 0 ? -v : v) * dq >> kDqShift;
        // 解码端还会把反量化结果夹到 cf_max = (1 << (bitdepth + 7)) - 1 = 32767
        // （dav1d `dq = umin(dq, cf_max + sign)`）。q 很小时 level 能顶到这个上限，
        // 编码端不跟着夹就会比解码端多出一截，逐像素对拍又从"大系数块"开始差。
        coef[row * N + col] = v < 0 ? -std::min(mag, 32767) : std::min(mag, 32767);
    }
    std::int32_t tmp[N * N];
    idct2d_dct<N, N>(coef, tmp);
    std::array<std::int32_t, N * N> signal{};
    for (int i = 0; i < N * N; ++i) signal[i] = tmp[i];
    return signal;
}

// 逆量化 + 反 DCT8 + 舍入，返回 (tmp+8)>>4 的残差信号（行主序整数）。
std::array<std::int32_t, 64> residual_signal_8x8(
    const Residual8x8& residual, QuantSteps quant = quant_steps_from_qindex(100)) {
    std::int32_t coef[64], tmp[64];
    // AV1 系数布局是转置的（index = col * 8 + row），IDCT 前还原成行主序。
    // using_qmatrix 时反量化步额外乘 8x8 权重：(dq * qm[rc] + 16) >> 5。
    const auto qm = av1_qmatrix_8x8(residual.qm_y, /*chroma=*/false);
    for (int rc = 0; rc < 64; ++rc) {
        const int col = rc >> 3, row = rc & 7;
        int dq = rc == 0 ? quant.dc : quant.ac;
        if (residual.qm_y < 15)
            dq = (dq * qm[static_cast<std::size_t>(rc)] + 16) >> 5;
        coef[row * 8 + col] = residual.coeff[static_cast<std::size_t>(rc)] * dq;
    }

    for (int y = 0; y < 8; ++y) idct8_exact(&coef[y * 8], &tmp[y * 8]);
    for (int i = 0; i < 64; ++i) tmp[i] = (tmp[i] + 1) >> 1;
    std::int32_t col[8], out_col[8];
    for (int x = 0; x < 8; ++x) {
        for (int y = 0; y < 8; ++y) col[y] = tmp[y * 8 + x];
        idct8_exact(col, out_col);
        for (int y = 0; y < 8; ++y) tmp[y * 8 + x] = out_col[y];
    }

    std::array<std::int32_t, 64> signal{};
    for (int i = 0; i < 64; ++i) signal[static_cast<std::size_t>(i)] = (tmp[i] + 8) >> 4;
    return signal;
}

std::array<std::uint8_t, 64> reconstruct_luma_8x8(const Residual8x8& residual) {
    const auto signal = residual_signal_8x8(residual);

    // 预测：左上角 8x8 没有上/左邻居，填充规则与解码端一致（above 127 / left 129）。
    std::array<std::uint8_t, 64> pred{};
    IntraSamples samples;
    samples.num_above = 0;
    samples.num_left = 0;
    IntraPredictParams params;
    params.mode = 9;  // SMOOTH_PRED
    params.width = 8;
    params.height = 8;
    predict_intra(samples, params, pred.data(), 8);

    std::array<std::uint8_t, 64> out{};
    for (int i = 0; i < 64; ++i)
        out[static_cast<std::size_t>(i)] =
            static_cast<std::uint8_t>(clip_pixel(pred[static_cast<std::size_t>(i)] +
                                                 signal[static_cast<std::size_t>(i)]));
    return out;
}

Reconstructed8x16 reconstruct_8x16(const Residual8x8& residual_a,
                                   const BlockMode8x8& mode_b) {
    Reconstructed8x16 out;
    const auto top = reconstruct_luma_8x8(residual_a);
    std::copy(top.begin(), top.end(), out.y.begin());

    // 块 B：上边界 = 块 A 的最后一行，左/右上/左下都不存在。
    IntraSamples samples;
    samples.above = top.data() + 7 * 8;
    samples.num_above = 8;
    samples.num_left = 0;
    IntraPredictParams params;
    params.mode = mode_b.y_mode;
    params.angle_delta = mode_b.angle_delta;
    params.filter_intra_mode = mode_b.filter_intra;
    params.width = 8;
    params.height = 8;
    // 上方邻居是块 A 的 SMOOTH_PRED，边界类型因此走 type 1。
    params.neighbor_smooth = true;
    predict_intra(samples, params, out.y.data() + 64, 8);

    out.u.fill(128);
    out.v.fill(128);
    if (mode_b.uv_mode == CFL_PRED) {
        const int sign = mode_b.cfl_signs + 1;
        const int sign_u = (sign * 86) >> 8;
        const int sign_v = sign - 3 * sign_u;
        const auto alpha = [](int s, int idx) {
            if (s == 0) return 0;
            const int abs_alpha = idx + 1;
            return s == 2 ? abs_alpha : -abs_alpha;
        };
        predict_cfl_chroma(out.y.data() + 64, 8, 4, 4,
                           alpha(sign_u, mode_b.cfl_u_idx),
                           alpha(sign_v, mode_b.cfl_v_idx),
                           out.u.data() + 16, out.v.data() + 16, 4);
    }
    return out;
}

std::array<std::uint8_t, 128> reconstruct_luma_8x16(const Residual8x8& residual_a,
                                                   int mode_b,
                                                   int angle_delta_b) {
    BlockMode8x8 m;
    m.y_mode = mode_b;
    m.angle_delta = angle_delta_b;
    return reconstruct_8x16(residual_a, m).y;
}

// MV 分量残差：diff = ((class<<3)|(fp<<1)|hp)+1，正负号单独编码。
void write_mv_component(RangeEncoder& enc, const CdfDefaultContext& cdf,
                        int comp, int delta) {
    auto& mv = cdf.mv.comp[comp & 1];  // X/Y 各自独立演进，与 dav1d comp[2] 对齐
    write_bool_adaptive(enc, mv.sign, delta < 0 ? 1 : 0);
#ifdef TERMCHART_MVDBG
    std::fprintf(stderr, "MVCDBG sign=%d rng=%u low=%llu cnt=%d cdf=%u\n",
                 delta < 0 ? 1 : 0, enc.range(),
                 static_cast<unsigned long long>(enc.trace_low()), enc.trace_cnt(),
                 mv.sign[0]);
#endif
    const int magnitude = std::abs(delta) - 1;
    // diff = ((up << 3) | (fp << 1) | hp) + 1；up<=1 走 class0，
    // up>=2 时 cls = bit_width(up)-1，up 的最高位由解码端按 1<<cls 补出。
    const int up = magnitude >> 3;
    const int cls = up <= 1 ? 0 : static_cast<int>(std::bit_width(static_cast<unsigned>(up))) - 1;
    write_symbol_adaptive(enc, mv.classes, 11, cls);
#ifdef TERMCHART_MVDBG
    std::fprintf(stderr, "MVCDBG cl=%d rng=%u low=%llu cnt=%d cls0=%u cls1=%u\n",
                 cls, enc.range(), static_cast<unsigned long long>(enc.trace_low()),
                 enc.trace_cnt(), mv.classes[0], mv.classes[1]);
#endif
    if (cls == 0) {
        write_bool_adaptive(enc, mv.class0, up);
        write_symbol_adaptive(enc, mv.class0_fp[up], 4, (magnitude >> 1) & 3);
        write_bool_adaptive(enc, mv.class0_hp, magnitude & 1);
    } else {
        for (int n = 0; n < cls; ++n)
            write_bool_adaptive(enc, mv.classN[n], (up >> n) & 1);
        write_symbol_adaptive(enc, mv.classN_fp, 4, (magnitude >> 1) & 3);
        write_bool_adaptive(enc, mv.classN_hp, magnitude & 1);
    }
#ifdef TERMCHART_MVDBG
    std::fprintf(stderr, "MVCDBG up=%d fp=%d hp=%d rng=%u\n", up,
                 (magnitude >> 1) & 3, magnitude & 1, enc.range());
#endif
}

std::string write_tile_group_inter_8x8(int mv_x, int mv_y, int newmv_probe,
                                       const Residual8x8& residual) {
    const CdfDefaultContext& cdf = kDefaultCdf;
    RangeEncoder enc;
    if (std::getenv("TERMCHART_AV1_SYM")) std::fprintf(stderr, "ENCBEGIN fn=%s\n", __func__);
    write_partition_none(enc, cdf);
    // NEWMV 实验路径需要 skip=0：skip=1 时解码端不消费 MV 残差语法。
    write_bool_adaptive(enc, cdf.m.skip[0], newmv_probe < 0 ? 1 : 0);
    write_bool_adaptive(enc, cdf.m.intra[0], 1);
    // 块 B 的上方邻居是 intra 块，解码端 av1_get_ref*_ctx 推出 ctx=1（不是 0）。
    write_bool_adaptive(enc, cdf.m.ref[0][1], 0);
    write_bool_adaptive(enc, cdf.m.ref[2][1], 0);
    write_bool_adaptive(enc, cdf.m.ref[3][1], 0);
    if (newmv_probe < 0) {
        // 稳定主链：GLOBALMV + 全 IDENTITY 全局运动 → 零 MV 拷贝。
        write_bool_adaptive(enc, cdf.m.newmv_mode[0], 1);
        write_bool_adaptive(enc, cdf.m.globalmv_mode[0], 0);
    } else {
        // NEWMV 残差语法。newmv_mode=0 之后解码端直接进 NEWMV 分支，只有
        // n_mvs>1 时才插 drl_bit；单块 8x8 帧的 mvstack 只有全局零候选，
        // n_mvs==1，故这里不写 DRL 位。
        const int joint = (mv_x != 0 ? 1 : 0) | (mv_y != 0 ? 2 : 0);
        write_bool_adaptive(enc, cdf.m.newmv_mode[0], 0);
        write_symbol_adaptive(enc, cdf.mv.joint, 4, joint);
        // joint 的 bit1 = V(y)、bit0 = H(x)，与 read_mv_residual 的分量顺序一致。
        if (joint & 2) write_mv_component(enc, cdf, 0, mv_y);
        if (joint & 1) write_mv_component(enc, cdf, 1, mv_x);
        write_residual_block(enc, residual, /*inter=*/true);
    }
    return wrap_tile_data(enc.finish());
}

std::string write_tile_group_inter_8x8(int mv_x, int mv_y, int newmv_probe) {
    return write_tile_group_inter_8x8(mv_x, mv_y, newmv_probe, Residual8x8{});
}

RefFrame8x8 reconstruct_inter_8x8(const RefFrame8x8& ref, int mv_x, int mv_y,
                                 InterpFilter filter) {
    return reconstruct_inter_8x8(ref, mv_x, mv_y, Residual8x8{}, filter);
}

RefFrame8x8 reconstruct_inter_8x8(const RefFrame8x8& ref, int mv_x, int mv_y,
                                  const Residual8x8& residual,
                                  InterpFilter filter) {
    RefFrame8x8 out;
    inter_predict_block(ref.y.data(), 8, 8, 8, out.y.data(), 8, 8, 8,
                        mv_x, mv_y, filter);
    // 色度沿用与亮度相同的插值滤波器（规范里 interp_filter 对三个平面同时生效）。
    inter_predict_chroma(ref.u.data(), ref.v.data(), 4, 4, 4,
                         out.u.data(), out.v.data(), 4, 4, 4, mv_x, mv_y,
                         filter);
    // 亮度残差叠加在预测之后；色度残差在本流水线里恒为零。
    const auto signal = residual_signal_8x8(residual);
    for (int i = 0; i < 64; ++i)
        out.y[static_cast<std::size_t>(i)] = static_cast<std::uint8_t>(
            clip_pixel(static_cast<int>(out.y[static_cast<std::size_t>(i)]) +
                       signal[static_cast<std::size_t>(i)]));
    return out;
}

std::string write_tile_group_obmc_8x16(int mv_a_x, int mv_a_y,
                                       int mv_b_x, int mv_b_y,
                                       bool obmc_enabled, CdfShadowStore* adapt) {
    const CdfDefaultContext& cdf = kDefaultCdf;
    RangeEncoder enc;
    if (std::getenv("TERMCHART_AV1_SYM")) std::fprintf(stderr, "ENCBEGIN fn=%s\n", __func__);
    if (adapt) enc.attach_cdf_shadow(adapt);
    // 16x16 层（level 3）走右边界折叠 CDF，垂直切成上下两个 8x8 块。
    write_partition_split_at_right_edge(enc, cdf, 3);
    // 语法写的是「MV 分量相对 PredMv 的残差」：解码端 ref_mv += read_mv_component_diff，
    // 而 ref_mv 是 mvstack[0]（无候选时为 0）。块 B 的唯一候选是 A，故 B 必须写
    // mv_b - mv_a，否则 dav1d 解出 mv_a + mv_b，两块运动重合、OBMC 无从体现。
    const auto write_mv = [&](int delta_x, int delta_y) {
        const int joint = (delta_x != 0 ? 1 : 0) | (delta_y != 0 ? 2 : 0);
        write_symbol_adaptive(enc, cdf.mv.joint, 4, joint);
        if (joint & 2) write_mv_component(enc, cdf, 0, delta_y);
        if (joint & 1) write_mv_component(enc, cdf, 1, delta_x);
    };

    // 块 A：NEWMV，上方与左侧都没有块 ⇒ 没有可重叠邻居，不读 motion_mode。
    write_partition_none(enc, cdf);
    write_bool_adaptive(enc, cdf.m.skip[0], 0);
    write_bool_adaptive(enc, cdf.m.intra[0], 1);
    write_bool_adaptive(enc, cdf.m.ref[0][1], 0);
    write_bool_adaptive(enc, cdf.m.ref[2][1], 0);
    write_bool_adaptive(enc, cdf.m.ref[3][1], 0);
    write_bool_adaptive(enc, cdf.m.newmv_mode[0], 0);
    write_mv(mv_a_x, mv_a_y);
    write_residual_block(enc, Residual8x8{}, /*inter=*/true);

    // 块 B：上方邻居 A 是 NEWMV 且参考帧相同 ⇒ ref 上下文 2；newmv 上下文
    // 由 nearest_match=1 与 have_newmv=1 得 3-1=2（不是 3）。skip/intra 取
    // 两邻居都为零的上下文。mvstack 只有 A 这一个候选，n_mvs==1，因此 NEWMV
    // 之后没有 DRL 位，直接跟单符号 obmc 布尔（1 ⇒ MM_OBMC）。
    write_partition_none(enc, cdf);
    write_bool_adaptive(enc, cdf.m.skip[0], 0);
    write_bool_adaptive(enc, cdf.m.intra[0], 1);
    write_bool_adaptive(enc, cdf.m.ref[0][2], 0);
    write_bool_adaptive(enc, cdf.m.ref[2][2], 0);
    write_bool_adaptive(enc, cdf.m.ref[3][2], 0);
    write_bool_adaptive(enc, cdf.m.newmv_mode[2], 0);
    write_mv(mv_b_x - mv_a_x, mv_b_y - mv_a_y);
    // obmc 表按 dav1d 的块尺寸顺序存放（首项是 BS_8x8），不是本仓 BlockSize
    // 枚举下标（枚举首项是 BS_128x128）。用 [3] 会取到 BS_16x8 的概率，
    // 两端区间状态错位后后续 chroma skip 被解成 0，触发 msac 越读。
    if (obmc_enabled) write_bool_adaptive(enc, cdf.m.obmc[0], 1);
    write_residual_block(enc, Residual8x8{}, /*inter=*/true);
    return wrap_tile_data(enc.finish());
}

std::string write_tile_group_warp_8x16(int mv_x, int mv_y,
                                       CdfShadowStore* adapt) {
    const CdfDefaultContext& cdf = kDefaultCdf;
    RangeEncoder enc;
    if (std::getenv("TERMCHART_AV1_SYM")) std::fprintf(stderr, "ENCBEGIN fn=%s\n", __func__);
    if (adapt) enc.attach_cdf_shadow(adapt);
    write_partition_split_at_right_edge(enc, cdf, 3);
    const auto write_mv = [&](int dx, int dy) {
        const int joint = (dx != 0 ? 1 : 0) | (dy != 0 ? 2 : 0);
        write_symbol_adaptive(enc, cdf.mv.joint, 4, joint);
        if (joint & 2) write_mv_component(enc, cdf, 0, dy);
        if (joint & 1) write_mv_component(enc, cdf, 1, dx);
    };
    // 块 A：NEWMV(mv)，无邻居 ⇒ 不读 motion_mode。
    write_partition_none(enc, cdf);
    write_bool_adaptive(enc, cdf.m.skip[0], 0);
    write_bool_adaptive(enc, cdf.m.intra[0], 1);
    write_bool_adaptive(enc, cdf.m.ref[0][1], 0);
    write_bool_adaptive(enc, cdf.m.ref[2][1], 0);
    write_bool_adaptive(enc, cdf.m.ref[3][1], 0);
    write_bool_adaptive(enc, cdf.m.newmv_mode[0], 0);
    write_mv(mv_x, mv_y);
    write_residual_block(enc, Residual8x8{}, /*inter=*/true);
    // 块 B：上方 A 同参考且为 inter ⇒ 允许 warp；MM_WARP=2 走三符号 motion_mode。
    // 两邻居 MV 相同使推导出的 affine 退化为 IDENTITY，无额外 warp 参数符号。
    write_partition_none(enc, cdf);
    write_bool_adaptive(enc, cdf.m.skip[0], 0);
    write_bool_adaptive(enc, cdf.m.intra[0], 1);
    write_bool_adaptive(enc, cdf.m.ref[0][2], 0);
    write_bool_adaptive(enc, cdf.m.ref[2][2], 0);
    write_bool_adaptive(enc, cdf.m.ref[3][2], 0);
    write_bool_adaptive(enc, cdf.m.newmv_mode[2], 0);
    write_mv(0, 0);
    write_symbol_adaptive(enc, cdf.m.motion_mode[0], 3, 2);
    write_residual_block(enc, Residual8x8{}, /*inter=*/true);
    return wrap_tile_data(enc.finish());
}

Reconstructed8x16 reconstruct_warp_identity_8x16(
    const Reconstructed8x16& ref, int mv_x, int mv_y, InterpFilter filter) {
    Reconstructed8x16 out;
    // A 块走普通 MC。
    inter_predict_block(ref.y.data(), 8, 8, 16, out.y.data(), 8, 8, 8,
                        mv_x, mv_y, filter);
    // B 块 motion_mode=MM_WARP：PARAMETERS 由唯一的上方邻居 A 一个采样点拟合。
    // 单采样点的非对角项无约束，gamma/delta 会撞上剪切阈值 ⇒ 解码端判 IDENTITY，
    // 于是 B 的亮度实际走块 MV 的普通 MC（这里必须跟着退化为常规插值）。
    const WarpSample above{0, 0, 2, 2, 1, -1, mv_x, mv_y};
    const auto wm = derive_warp_motion(&above, 1, 2, 2, mv_x, mv_y, 0, 2);
    if (wm.affine) {
        warp_affine_8x8(ref.y.data(), 8, 8, 16, out.y.data() + 64, 8, 0, 8,
                        wm.matrix, wm.alpha, wm.beta, wm.gamma, wm.delta, 1);
    } else {
        inter_predict_block_phase(ref.y.data(), 8, 8, 16, out.y.data() + 64, 8,
                                  8, 8, mv_x >> 3, 8 + (mv_y >> 3),
                                  (mv_x & 7) * 2, (mv_y & 7) * 2, filter);
    }
    // 4x4 色度不满足 warp 的最小尺寸，解码端改用块 MV 的普通 4:2:0 MC。
    inter_predict_chroma(ref.u.data(), ref.v.data(), 4, 4, 8,
                         out.u.data(), out.v.data(), 4, 4, 8, mv_x, mv_y, filter);
    return out;
}

std::string write_tile_group_warp_split_16x16(const WarpSplit16x16Mvs& mvs,
                                              CdfShadowStore* adapt) {
    const CdfDefaultContext& cdf = kDefaultCdf;
    RangeEncoder enc;
    if (std::getenv("TERMCHART_AV1_SYM")) std::fprintf(stderr, "ENCBEGIN fn=%s\n", __func__);
    if (adapt) enc.attach_cdf_shadow(adapt);
    // 16x16 层（bl=3）的 10 符号表：PARTITION_SPLIT。
    write_symbol_adaptive(enc, cdf.m.partition[3][0], 10, 3);
    const auto write_mv = [&](int dx, int dy) {
        const int joint = (dx != 0 ? 1 : 0) | (dy != 0 ? 2 : 0);
        write_symbol_adaptive(enc, cdf.mv.joint, 4, joint);
        if (joint & 2) write_mv_component(enc, cdf, 0, dy);
        if (joint & 1) write_mv_component(enc, cdf, 1, dx);
    };
    const auto write_block_head = [&](int ref_ctx, int newmv_ctx) {
        write_partition_none(enc, cdf);
        write_bool_adaptive(enc, cdf.m.skip[0], 0);
        write_bool_adaptive(enc, cdf.m.intra[0], 1);
        write_bool_adaptive(enc, cdf.m.ref[0][ref_ctx], 0);
        write_bool_adaptive(enc, cdf.m.ref[2][ref_ctx], 0);
        write_bool_adaptive(enc, cdf.m.ref[3][ref_ctx], 0);
        write_bool_adaptive(enc, cdf.m.newmv_mode[newmv_ctx], 0);
    };
    // 帧头 is_motion_mode_switchable=1 时，凡有可匹配邻居的帧间块都要写
    // 3 符号 motion_mode（CDF2 ⇒ 3 个符号，不是 4 个）。块 0 在帧角无邻居，
    // 只有块 1/2/3 需要写；前两块取 TRANSLATION，右下块取 WARP。
    const auto write_motion_mode = [&](int mode) {
        write_symbol_adaptive(enc, cdf.m.motion_mode[0], 3, mode);
    };

    // 块 0（左上）：无邻居、n_mvs==1，无 DRL 位。
    write_block_head(1, 0);
    write_mv(mvs.mv_x[0], mvs.mv_y[0]);
    write_residual_block(enc, Residual8x8{}, /*inter=*/true);

    // 块 1 在顶行：只有左邻居块 0 ⇒ nearest_match=1、newmv 上下文 2，无 DRL 位。
    // 块 2 在左列：顶边块 0 与右上块 1 是两个不同 MV 候选 ⇒ n_mvs==2，需要
    // DRL 位；两者 MV 相同时合并成一个候选，DRL 位消失。取 0 选中块 0 的 MV。
    const bool distinct_topright =
        mvs.mv_x[1] != mvs.mv_x[0] || mvs.mv_y[1] != mvs.mv_y[0];
    for (int k = 1; k <= 2; ++k) {
        write_block_head(2, 2);
        if (k == 2 && distinct_topright) write_bool_adaptive(enc, cdf.m.drl_bit[0], 0);
        write_mv(mvs.mv_x[static_cast<std::size_t>(k)] - mvs.mv_x[0],
                 mvs.mv_y[static_cast<std::size_t>(k)] - mvs.mv_y[0]);
        write_motion_mode(0);
        write_residual_block(enc, Residual8x8{}, /*inter=*/true);
    }

    // 块 3（右下）：上=块 1、左=块 2、左上角=块 0。三个邻居 MV 全相同时
    // 候选合并 ⇒ 无 DRL 位；否则写一个取 0 的 DRL 位选上邻居块 1 的 MV。
    // nearest_match 同时命中行列 ⇒ newmv 上下文 5-1=4。
    write_block_head(2, 4);
    if (distinct_topright || mvs.mv_x[2] != mvs.mv_x[0] ||
        mvs.mv_y[2] != mvs.mv_y[0]) {
        write_bool_adaptive(enc, cdf.m.drl_bit[0], 0);
    }
    write_mv(mvs.mv_x[3] - mvs.mv_x[1], mvs.mv_y[3] - mvs.mv_y[1]);
    write_motion_mode(2);
    write_residual_block(enc, Residual8x8{}, /*inter=*/true);
    return wrap_tile_data(enc.finish());
}

Frame16x16 reconstruct_warp_split_16x16(const Frame16x16& ref,
                                        const WarpSplit16x16Mvs& mvs,
                                        InterpFilter filter) {
    Frame16x16 out;
    static constexpr int kOx[4] = {0, 8, 0, 8};
    static constexpr int kOy[4] = {0, 0, 8, 8};
    // 前三个子块只有普通 NEWMV：亮度/色度都按各自块 MV 平移插值。
    for (int k = 0; k < 3; ++k) {
        const auto uk = static_cast<std::size_t>(k);
        inter_predict_block_phase(ref.y.data(), 16, 16, 16,
                                  out.y.data() + kOy[uk] * 16 + kOx[uk], 16, 8, 8,
                                  kOx[uk] + (mvs.mv_x[uk] >> 3),
                                  kOy[uk] + (mvs.mv_y[uk] >> 3),
                                  (mvs.mv_x[uk] & 7) * 2, (mvs.mv_y[uk] & 7) * 2,
                                  filter);
        const int cx = mvs.mv_x[uk] >> 4, cy = mvs.mv_y[uk] >> 4;
        const int ox = kOx[uk] / 2, oy = kOy[uk] / 2;
        const int px = mvs.mv_x[uk] & 15, py = mvs.mv_y[uk] & 15;
        inter_predict_block_phase(ref.u.data(), 8, 8, 8, out.u.data() + oy * 8 + ox,
                                  8, 4, 4, ox + cx, oy + cy, px, py, filter, true, true);
        inter_predict_block_phase(ref.v.data(), 8, 8, 8, out.v.data() + oy * 8 + ox,
                                  8, 4, 4, ox + cx, oy + cy, px, py, filter, true, true);
    }

    // 块 3 的 MM_WARP PARAMETERS：三个采样点分别来自上邻居（块 1）、
    // 左邻居（块 2）、左上角（块 0）。dx4/dy4 是沿邻居边界的 4x4 偏移（这里都为 0），
    // 垂直/水平方向由 sx/sy 与邻居尺寸给出。
    const WarpSample samples[3] = {
        {0, 0, 2, 2, 1, -1, mvs.mv_x[1], mvs.mv_y[1]},   // 上
        {0, 0, 2, 2, -1, 1, mvs.mv_x[2], mvs.mv_y[2]},   // 左
        {0, 0, 2, 2, -1, -1, mvs.mv_x[0], mvs.mv_y[0]},  // 左上角
    };
    const auto wm = derive_warp_motion(samples, 3, 2, 2, mvs.mv_x[3], mvs.mv_y[3],
                                       2, 2);
    if (wm.affine) {
        warp_affine_8x8(ref.y.data(), 16, 16, 16, out.y.data() + 8 * 16 + 8, 16,
                        8, 8, wm.matrix, wm.alpha, wm.beta, wm.gamma, wm.delta, 1);
    } else {
        inter_predict_block_phase(ref.y.data(), 16, 16, 16,
                                  out.y.data() + 8 * 16 + 8, 16, 8, 8,
                                  8 + (mvs.mv_x[3] >> 3), 8 + (mvs.mv_y[3] >> 3),
                                  (mvs.mv_x[3] & 7) * 2, (mvs.mv_y[3] & 7) * 2, filter);
    }
    // 4x4 色度不满足 warp 最小尺寸，退化为块 MV 的常规 4:2:0 MC。
    {
        const int cx = mvs.mv_x[3] >> 4, cy = mvs.mv_y[3] >> 4;
        const int px = mvs.mv_x[3] & 15, py = mvs.mv_y[3] & 15;
        inter_predict_block_phase(ref.u.data(), 8, 8, 8, out.u.data() + 4 * 8 + 4,
                                  8, 4, 4, 4 + cx, 4 + cy, px, py, filter, true, true);
        inter_predict_block_phase(ref.v.data(), 8, 8, 8, out.v.data() + 4 * 8 + 4,
                                  8, 4, 4, 4 + cx, 4 + cy, px, py, filter, true, true);
    }
    return out;
}

Reconstructed8x16 reconstruct_obmc_8x16(const Reconstructed8x16& ref,
                                        int mv_a_x, int mv_a_y,
                                        int mv_b_x, int mv_b_y,
                                        InterpFilter filter) {
    Reconstructed8x16 pa, pb, out;
    // 两路整幅预测：A 区取 mv_a，B 区取 mv_b；OBMC 的邻居分量也是「按邻居 MV
    // 对当前块重新求预测」，所以直接用整幅 mv_a 预测里 B 区的那块来混合。
    inter_predict_block(ref.y.data(), 8, 8, 16, pa.y.data(), 8, 8, 16,
                        mv_a_x, mv_a_y, filter);
    inter_predict_block(ref.y.data(), 8, 8, 16, pb.y.data(), 8, 8, 16,
                        mv_b_x, mv_b_y, filter);
    inter_predict_chroma(ref.u.data(), ref.v.data(), 4, 4, 8,
                         pa.u.data(), pa.v.data(), 4, 4, 8, mv_a_x, mv_a_y, filter);
    inter_predict_chroma(ref.u.data(), ref.v.data(), 4, 4, 8,
                         pb.u.data(), pb.v.data(), 4, 4, 8, mv_b_x, mv_b_y, filter);

    // 邻居分量是解码端对 B 块那 4 行区域单独跑的一次 mc：高 <= 4 时 dav1d
    // 的 GET_V_FILTER 会改用窄块（3+FILTER）系数表，与整帧 8x8 预测差 ±1。
    std::array<std::uint8_t, 32> pa_b_y{};
    std::array<std::uint8_t, 16> pa_b_u{}, pa_b_v{};
    inter_predict_block_phase(ref.y.data(), 8, 8, 16, pa_b_y.data(), 8, 8, 4,
                              mv_a_x >> 3, 8 + (mv_a_y >> 3),
                              (mv_a_x & 7) * 2, (mv_a_y & 7) * 2,
                              filter, false, true);
    inter_predict_block_phase(ref.u.data(), 4, 4, 8, pa_b_u.data(), 4, 4, 4,
                              mv_a_x >> 4, 4 + (mv_a_y >> 4),
                              mv_a_x & 15, mv_a_y & 15, filter);
    inter_predict_block_phase(ref.v.data(), 4, 4, 8, pa_b_v.data(), 4, 4, 4,
                              mv_a_x >> 4, 4 + (mv_a_y >> 4),
                              mv_a_x & 15, mv_a_y & 15, filter);

    std::copy(pa.y.begin(), pa.y.begin() + 64, out.y.begin());
    std::copy(pb.y.begin() + 64, pb.y.end(), out.y.begin() + 64);
    // 重叠区是块高的一半：亮度 8/2 = 4 行 ⇒ 混前 3 行，掩码取 4 行段。
    inter_obmc_blend_top(out.y.data() + 64, 8, pa_b_y.data(), 8, 8, 4);

    // 色度块像素高 4 ⇒ 重叠区 2 行 ⇒ 混前 (2*3)>>2 = 1 行，掩码取 2 行段。
    std::copy(pa.u.begin(), pa.u.begin() + 16, out.u.begin());
    std::copy(pb.u.begin() + 16, pb.u.end(), out.u.begin() + 16);
    inter_obmc_blend_top(out.u.data() + 16, 4, pa_b_u.data(), 4, 4, 2);
    std::copy(pa.v.begin(), pa.v.begin() + 16, out.v.begin());
    std::copy(pb.v.begin() + 16, pb.v.end(), out.v.begin() + 16);
    inter_obmc_blend_top(out.v.data() + 16, 4, pa_b_v.data(), 4, 4, 2);
    return out;
}

RefFrame8x8 reconstruct_gm_warp_8x8(const RefFrame8x8& ref, int type,
                                    int alpha, int beta, int gamma, int delta,
                                    int trans_x, int trans_y) {
    std::int32_t matrix[6] = {
        trans_y << 10, trans_x << 10,
        (alpha << 1) + 65536, beta << 1,
        gamma << 1, (delta << 1) + 65536,
    };
    (void)type;  // ROTZOOM 时 gamma=delta=0，矩阵形式相同。
    RefFrame8x8 out;
    // 帧头 subexp 参数是 15 位定点，warp 内部 shear 参数是 16 位 ⇒ 乘 2。
    const int a = alpha * 2, b = beta * 2, g = gamma * 2, d = delta * 2;
    warp_affine_8x8(ref.y.data(), 8, 8, 8, out.y.data(), 8, 0, 0, matrix,
                    a, b, g, d, 1);
    // 8x8 块的 4x4 色度不满足 imin(cbw4,cbh4)>1：解码端对色度改用
    // GLOBALMV 在块中心导出的整数 MV 走普通 4:2:0 MC，而不是 warp。
    const int cx = 4, cy = 4;
    const int mv_y = (a * cy + g * cx + (trans_y << 10)) >> 13;
    const int mv_x = (b * cy + d * cx + (trans_x << 10)) >> 13;
    inter_predict_chroma(ref.u.data(), ref.v.data(), 4, 4, 4,
                         out.u.data(), out.v.data(), 4, 4, 4,
                         mv_x, mv_y, InterpFilter::Regular);
    return out;
}

std::string write_tile_group_interintra_8x8(int mv_x, int mv_y,
                                             const InterIntra8x8Config& cfg,
                                             InterpFilter filter) {
    (void)filter;  // 帧头统一给出滤波器，块内不再读 interp_filter。
    const CdfDefaultContext& cdf = kDefaultCdf;
    RangeEncoder enc;
    if (std::getenv("TERMCHART_AV1_SYM")) std::fprintf(stderr, "ENCBEGIN fn=%s\n", __func__);
    write_partition_none(enc, cdf);
    write_bool_adaptive(enc, cdf.m.skip[0], 1);
    write_bool_adaptive(enc, cdf.m.intra[0], 1);
    // switchable_comp_refs=0 ⇒ 不读 is_compound；ref[0]=LAST，GLOBALMV。
    write_bool_adaptive(enc, cdf.m.ref[0][1], 0);
    write_bool_adaptive(enc, cdf.m.ref[2][1], 0);
    write_bool_adaptive(enc, cdf.m.ref[3][1], 0);
    write_bool_adaptive(enc, cdf.m.newmv_mode[0], 1);
    write_bool_adaptive(enc, cdf.m.globalmv_mode[0], 0);
    // 8x8 的 size_group=1，wedge_ctx_lut=0。
    write_bool_adaptive(enc, cdf.m.interintra[1], 1);
    write_symbol_adaptive(enc, cdf.m.interintra_mode[1], 4, cfg.mode & 3);
    write_bool_adaptive(enc, cdf.m.interintra_wedge[0], cfg.wedge ? 1 : 0);
    if (cfg.wedge) write_symbol_adaptive(enc, cdf.m.wedge_idx[0], 16, cfg.wedge_idx);
    return wrap_tile_data(enc.finish());
}

RefFrame8x8 reconstruct_interintra_8x8(const RefFrame8x8& ref, int mv_x, int mv_y,
                                       const InterIntra8x8Config& cfg,
                                       InterpFilter filter) {
    const RefFrame8x8 inter = reconstruct_inter_8x8(ref, mv_x, mv_y, filter);
    // 8x8 块位于帧左上角：prepare_intra_edges 的不可用上边界取 127、
    // 左边界取 129、左上角取 128。SMOOTH 用 dav1d_sm_weights 在两者间插值。
    static constexpr int kIntraValue[4] = {128, 127, 129, 0};
    static constexpr std::uint8_t kSmoothWeights[16] = {
        0, 0, 255, 128, 255, 149, 85, 64,
        255, 197, 146, 105, 73, 50, 37, 32,
    };
    auto intra_at = [&](int plane, int x, int y) {
        const int mode = cfg.mode & 3;
        if (mode != 3) return kIntraValue[mode];
        const int base = plane == 0 ? 8 : 4;
        const int wv = kSmoothWeights[base + y], wh = kSmoothWeights[base + x];
        const int pred = wv * 127 + (256 - wv) * 129 +
                         wh * 129 + (256 - wh) * 127;
        return (pred + 256) >> 9;
    };
    static constexpr int kIiiWeights[32] = {
        60, 52, 45, 39, 34, 30, 26, 22, 19, 17, 15, 13, 11, 10, 8, 7,
        6, 6, 5, 4, 4, 3, 3, 2, 2, 2, 2, 1, 1, 1, 1, 1,
    };
    auto mask_at = [&](int plane, int x, int y) {
        if (cfg.wedge) {
            if (plane == 0) return kAv1WedgeMask8x8[cfg.wedge_idx & 15][0][y * 8 + x];
            const int off = (2 * y) * 8 + 2 * x;
            const auto& m = kAv1WedgeMask8x8[cfg.wedge_idx & 15][0];
            return static_cast<std::uint8_t>((m[off] + m[off + 1] +
                                              m[off + 8] + m[off + 9] + 2) >> 2);
        }
        if (cfg.mode == 0) return static_cast<std::uint8_t>(32);
        const int step = plane == 0 ? 4 : 8;
        const int p = cfg.mode - 1;
        if (p == 0) return static_cast<std::uint8_t>(kIiiWeights[y * step]);
        if (p == 1) return static_cast<std::uint8_t>(kIiiWeights[x * step]);
        return static_cast<std::uint8_t>(kIiiWeights[std::min(x, y) * step]);
    };
    const auto blend = [&](const std::uint8_t* src, std::uint8_t* dst, int plane, int w, int h) {
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x) {
                const int m = mask_at(plane, x, y);
                const int intra = intra_at(plane, x, y);
                dst[y * w + x] = static_cast<std::uint8_t>(
                    (src[y * w + x] * (64 - m) + intra * m + 32) >> 6);
            }
    };
    RefFrame8x8 out;
    blend(inter.y.data(), out.y.data(), 0, 8, 8);
    blend(inter.u.data(), out.u.data(), 1, 4, 4);
    blend(inter.v.data(), out.v.data(), 1, 4, 4);
    return out;
}

std::string write_tile_group_compound_8x8(const Compound8x8Config& cfg) {
    const CdfDefaultContext& cdf = kDefaultCdf;
    RangeEncoder enc;
    if (std::getenv("TERMCHART_AV1_SYM")) std::fprintf(stderr, "ENCBEGIN fn=%s\n", __func__);
    write_partition_none(enc, cdf);
    // 复合块暂不带残差：skip=1 时解码端读完模式语法就直接进入重建。
    write_bool_adaptive(enc, cdf.m.skip[0], 1);
    write_bool_adaptive(enc, cdf.m.intra[0], 1);
    // 单块帧的上/左邻居都不在帧内：get_comp_ctx / av1_get_ref_ctx /
    // av1_get_fwd_ref_1_ctx 取对称上下文 1，get_comp_dir_ctx 取 2。
    write_bool_adaptive(enc, cdf.m.comp[1], 1);            // is_compound
    write_bool_adaptive(enc, cdf.m.comp_dir[2], 0);        // 0 ⇒ 单向复合
    write_bool_adaptive(enc, cdf.m.comp_uni_ref[0][1], 0); // ref[0] = LAST_FRAME
    write_bool_adaptive(enc, cdf.m.comp_uni_ref[1][1], 0); // ref[1] = GOLDEN_FRAME
    // GLOBALMV_GLOBALMV（索引 6）：两路 MV 都由帧头 GMV 矩阵给出，不写 MVD。
    write_symbol_adaptive(enc, cdf.m.comp_inter_mode[0], N_COMP_INTER_PRED_MODES, 6);
    // 序列头 enable_masked_compound=1 ⇒ 先读 comp_group_idx：0 进入
    // joint/average 组，1 进入 wedge/diffwtd 掩码组。
    const bool masked_group = cfg.mode == CompoundMode8x8::Wedge ||
                              cfg.mode == CompoundMode8x8::DiffWtd;
    write_bool_adaptive(enc, cdf.m.mask_comp[0], masked_group ? 1 : 0);
    if (masked_group) {
        // MASKED_COMPOUND_TYPES 的两个符号：0 = WEDGE，1 = DIFFWTD。
        // 8x8 的 wedge_ctx_lut 是 0（不是按 32x32 起算的尺寸序号）。
        write_bool_adaptive(enc, cdf.m.wedge_comp[0], cfg.mode == CompoundMode8x8::Wedge ? 0 : 1);
        if (cfg.mode == CompoundMode8x8::Wedge) {
            // wedge_idx（16 个）与 wedge_sign（原始位）。
            write_symbol_adaptive(enc, cdf.m.wedge_idx[0], 16, cfg.wedge_idx);
            enc.write_bool(cfg.mask_sign != 0 ? 1 : 0, kEquiprobable);
        } else {
            // DIFFWTD：只有一个原始 mask_type 位（MAX_DIFFWTD_MASK_BITS）。
            enc.write_bool(cfg.mask_sign != 0 ? 1 : 0, kEquiprobable);
        }
    } else if (cfg.jnt_comp) {
        // dav1d: comp_type = COMP_INTER_WEIGHTED_AVG + bit，枚举里
        // WEIGHTED_AVG=1、AVG=2，故 bit=0 才是距离加权，bit=1 是普通 AVG。
        // d0==d1 且无上/左邻居 ⇒ jnt_ctx=3。
        write_bool_adaptive(enc, cdf.m.jnt_comp[3], cfg.mode == CompoundMode8x8::DistWtd ? 0 : 1);
    }
    return wrap_tile_data(enc.finish());
}

RefFrame8x8 reconstruct_compound_8x8(const RefFrame8x8& last, int mv_last_x, int mv_last_y,
                                     const RefFrame8x8& golden, int mv_golden_x, int mv_golden_y,
                                     const Compound8x8Config& cfg,
                                     InterpFilter filter) {
    // 两路预测各自独立做亚像素 MC，停在 4 位小数的中间精度：
    // 解码器的复合混合就发生在这一层，先降到 8 位再平均会在 ±1 码值上偏差。
    std::int16_t mid0[64], mid1[64], cu0[16], cv0[16], cu1[16], cv1[16];
    inter_predict_block_mid(last.y.data(), 8, 8, 8, mid0, 8, 8, 8,
                            mv_last_x >> 3, mv_last_y >> 3, (mv_last_x & 7) * 2,
                            (mv_last_y & 7) * 2, filter);
    inter_predict_block_mid(golden.y.data(), 8, 8, 8, mid1, 8, 8, 8,
                            mv_golden_x >> 3, mv_golden_y >> 3, (mv_golden_x & 7) * 2,
                            (mv_golden_y & 7) * 2, filter);
    // 4:2:0 色度：整数偏移 mv>>4，1/16 相位 mv&15。
    inter_predict_block_mid(last.u.data(), 4, 4, 4, cu0, 4, 4, 4, mv_last_x >> 4,
                            mv_last_y >> 4, mv_last_x & 15, mv_last_y & 15, filter);
    inter_predict_block_mid(last.v.data(), 4, 4, 4, cv0, 4, 4, 4, mv_last_x >> 4,
                            mv_last_y >> 4, mv_last_x & 15, mv_last_y & 15, filter);
    inter_predict_block_mid(golden.u.data(), 4, 4, 4, cu1, 4, 4, 4, mv_golden_x >> 4,
                            mv_golden_y >> 4, mv_golden_x & 15, mv_golden_y & 15, filter);
    inter_predict_block_mid(golden.v.data(), 4, 4, 4, cv1, 4, 4, 4, mv_golden_x >> 4,
                            mv_golden_y >> 4, mv_golden_x & 15, mv_golden_y & 15, filter);

    RefFrame8x8 out;
    if (cfg.mode == CompoundMode8x8::DistWtd) {
        // dav1d w_avg_c 在 4 位小数中间量上做：(a*w + b*(16-w) + 128) >> 8。
        // d0==d1 时 jnt_weights = lookup[0][1] = 7（ref0 权重 7，ref1 权重 9）。
        const auto wavg = [](const std::int16_t* a, const std::int16_t* b,
                             std::uint8_t* dst, int n) {
            for (int i = 0; i < n; ++i)
                dst[i] = static_cast<std::uint8_t>(
                    clip_pixel((a[i] * 7 + b[i] * 9 + 128) >> 8));
        };
        wavg(mid0, mid1, out.y.data(), 64);
        wavg(cu0, cu1, out.u.data(), 16);
        wavg(cv0, cv1, out.v.data(), 16);
    } else if (cfg.mode == CompoundMode8x8::Wedge) {
        const auto& mask = kAv1WedgeMask8x8[cfg.wedge_idx & 15][cfg.mask_sign & 1];
        // 解码器在中间精度上做掩码混合：(m0*m + m1*(64-m) + 512) >> 10。
        const auto blend = [](const std::int16_t* a, const std::int16_t* b,
                              const std::uint8_t* m, std::uint8_t* dst, int n) {
            for (int i = 0; i < n; ++i)
                dst[i] = static_cast<std::uint8_t>(
                    clip_pixel((a[i] * m[i] + b[i] * (64 - m[i]) + 512) >> 10));
        };
        blend(mid0, mid1, mask, out.y.data(), 64);
        // 4:2:0 色度掩码由亮度 2x2 邻域取得（(sum+2)>>2）。
        std::uint8_t cmask[16];
        for (int y = 0; y < 4; ++y) {
            for (int x = 0; x < 4; ++x) {
                const int off = (2 * y) * 8 + 2 * x;
                cmask[y * 4 + x] = static_cast<std::uint8_t>(
                    (mask[off] + mask[off + 1] + mask[off + 8] + mask[off + 9] + 2) >> 2);
            }
        }
        blend(cu0, cu1, cmask, out.u.data(), 16);
        blend(cv0, cv1, cmask, out.v.data(), 16);
    } else if (cfg.mode == CompoundMode8x8::DiffWtd) {
        // dav1d w_mask_c：权重由两路中间预测的差值给出，m = min(38 + (|d|+8)/256, 64)。
        const int sign = cfg.mask_sign & 1;
        const std::int16_t* a = sign ? mid1 : mid0;
        const std::int16_t* b = sign ? mid0 : mid1;
        const std::int16_t* au = sign ? cu1 : cu0;
        const std::int16_t* bu = sign ? cu0 : cu1;
        const std::int16_t* av = sign ? cv1 : cv0;
        const std::int16_t* bv = sign ? cv0 : cv1;
        std::uint8_t mask[64], cmask[16] = {};
        for (std::size_t i = 0; i < 64; ++i) {
            const int d = a[i] - b[i];
            const int m = std::min(38 + ((std::abs(d) + 8) >> 8), 64);
            mask[i] = static_cast<std::uint8_t>(m);
            out.y[i] = static_cast<std::uint8_t>(clip_pixel((d * m + b[i] * 64 + 512) >> 10));
        }
        // 4:2:0 色度掩码：亮度 2x2 求和，偶数行暂存、奇数行取 4 项平均。
        for (int y = 0; y < 8; y += 2) {
            for (int x = 0; x < 4; ++x) {
                const int s0 = mask[y * 8 + 2 * x] + mask[y * 8 + 2 * x + 1];
                const int s1 = mask[(y + 1) * 8 + 2 * x] +
                               mask[(y + 1) * 8 + 2 * x + 1];
                cmask[y * 2 + x] = static_cast<std::uint8_t>((s0 + s1 + 2 - sign) >> 2);
            }
        }
        const auto blend_c = [&](const std::int16_t* p0, const std::int16_t* p1,
                                 std::uint8_t* dst) {
            for (int i = 0; i < 16; ++i) {
                const int m = cmask[i];
                dst[i] = static_cast<std::uint8_t>(
                    clip_pixel((p0[i] * m + p1[i] * (64 - m) + 512) >> 10));
            }
        };
        blend_c(au, bu, out.u.data());
        blend_c(av, bv, out.v.data());
    } else {
        inter_compound_average_mid(mid0, mid1, out.y.data(), 64);
        inter_compound_average_mid(cu0, cu1, out.u.data(), 16);
        inter_compound_average_mid(cv0, cv1, out.v.data(), 16);
    }
    return out;
}

// 16x16 帧单块的划分层：8x8 探针用的是 bl=4 的 4 符号表；16x16 块在 dav1d 里
// 是 bl=3，该层 partition_cdf 有 10 个符号（NONE/HORZ/VERT/SPLIT + 4 个 A·B
// + 2 个 4 分）。帧左上角没有上/左邻居，al_part_ctx 折叠出 ctx=0。
std::string write_tile_group_intra_16x16(const BlockMode8x8& mode) {
    const CdfDefaultContext& cdf = kDefaultCdf;
    RangeEncoder enc;
    if (std::getenv("TERMCHART_AV1_SYM")) std::fprintf(stderr, "ENCBEGIN fn=%s\n", __func__);
    write_symbol_adaptive(enc, cdf.m.partition[3][0], 10, 0 /* PARTITION_NONE */);
    // 单块 skip=1：本路径不承载变换层符号，块重建就是纯帧内预测。
    write_block_mode(enc, cdf, mode, 0, 0, 0, 1);
    return wrap_tile_data(enc.finish());
}

Frame16x16 reconstruct_intra_16x16(const BlockMode8x8& mode) {
    Frame16x16 out{};
    // 边界样本全不可用：解码端按 base=128 回填，predict_intra 内部同构处理。
    IntraSamples samples;
    IntraPredictParams luma;
    luma.mode = mode.y_mode;
    luma.angle_delta = mode.angle_delta;
    luma.filter_intra_mode = mode.filter_intra;
    luma.width = 16;
    luma.height = 16;
    luma.plane = 0;
    predict_intra(samples, luma, out.y.data(), 16);

    // 4:2:0 下 16x16 亮度对应的色度块是 8x8，走色度档边界滤波阈值。
    IntraPredictParams chroma;
    chroma.mode = mode.uv_mode;
    chroma.width = 8;
    chroma.height = 8;
    chroma.plane = 1;
    predict_intra(samples, chroma, out.u.data(), 8);
    predict_intra(samples, chroma, out.v.data(), 8);
    return out;
}

std::string write_tile_group_inter_16x16(int mv_x, int mv_y) {
    const CdfDefaultContext& cdf = kDefaultCdf;
    RangeEncoder enc;
    if (std::getenv("TERMCHART_AV1_SYM")) std::fprintf(stderr, "ENCBEGIN fn=%s\n", __func__);
    write_symbol_adaptive(enc, cdf.m.partition[3][0], 10, 0 /* PARTITION_NONE */);
    // skip 只跳过变换层符号，MV 语法照读；帧首块无邻居，skip ctx 与 intra ctx
    // 都是 0，av1_get_ref_ctx 折叠出 1。
    write_bool_adaptive(enc, cdf.m.skip[0], 1);
    write_bool_adaptive(enc, cdf.m.intra[0], 1);
    write_bool_adaptive(enc, cdf.m.ref[0][1], 0);
    write_bool_adaptive(enc, cdf.m.ref[2][1], 0);
    write_bool_adaptive(enc, cdf.m.ref[3][1], 0);
    // newmv_mode=0 进 NEWMV；单块帧的 mvstack 只有全局零候选，n_mvs==1 ⇒ 无 DRL 位。
    const int joint = (mv_x != 0 ? 1 : 0) | (mv_y != 0 ? 2 : 0);
    write_bool_adaptive(enc, cdf.m.newmv_mode[0], 0);
    write_symbol_adaptive(enc, cdf.mv.joint, 4, joint);
    if (joint & 2) write_mv_component(enc, cdf, 0, mv_y);
    if (joint & 1) write_mv_component(enc, cdf, 1, mv_x);
    return wrap_tile_data(enc.finish());
}

Frame16x16 reconstruct_inter_16x16(const Frame16x16& ref, int mv_x, int mv_y,
                                   InterpFilter filter) {
    Frame16x16 out{};
    inter_predict_block(ref.y.data(), 16, 16, 16, out.y.data(), 16, 16, 16,
                        mv_x, mv_y, filter);
    inter_predict_chroma(ref.u.data(), ref.v.data(), 8, 8, 8,
                         out.u.data(), out.v.data(), 8, 8, 8, mv_x, mv_y, filter);
    return out;
}

// SMOOTH 族（9/10/11）邻居会把帧内边界滤波类型抬到 1（色度档）。
bool is_smooth_family_mode(int mode) {
    return mode == SMOOTH_PRED || mode == SMOOTH_V_PRED ||
           mode == SMOOTH_H_PRED;
}

std::string write_tile_group_intra_16x16_split(const Blocks16x16& blocks,
                                               CdfShadowStore* adapt, int base_q_idx) {
    const CdfDefaultContext& cdf = kDefaultCdf;
    RangeEncoder enc;
    if (std::getenv("TERMCHART_AV1_SYM")) std::fprintf(stderr, "ENCBEGIN fn=%s\n", __func__);
    if (adapt) enc.attach_cdf_shadow(adapt);
    // 16x16 层（dav1d bl=3）的 10 符号表：PARTITION_SPLIT 拆成 2x2 个 8x8 子块。
    write_symbol_adaptive(enc, cdf.m.partition[3][0], 10, 3 /* PARTITION_SPLIT */);
    for (int k = 0; k < 4; ++k) {
        // 8x8 层（bl=4，4 符号表）。四块的邻居都是 8x8 的 PARTITION_NONE，
        // al_part_ctx 折出 0，因此与单块路径共用 ctx 0 的写法。
        write_partition_none(enc, cdf);
        // 上/左邻居：k>=2 的上方是 k-2；奇数 k 的左侧是 k-1。不存在时按
        // DC_PRED 折叠（ctx 0）。
        const int above_ctx =
            k >= 2 ? kIntraModeContext[blocks.modes[static_cast<std::size_t>(k - 2)].y_mode]
                   : 0;
        const int left_ctx =
            (k % 2) ? kIntraModeContext[blocks.modes[static_cast<std::size_t>(k - 1)].y_mode]
                    : 0;
        // skip ctx = 上邻居的 skip + 左邻居的 skip（dav1d 直接读邻居数组，
        // 不存在的一侧按 0 参与）。
        const int skip_ctx =
            (k >= 2 ? blocks.skip[static_cast<std::size_t>(k - 2)] : 0) +
            ((k % 2) ? blocks.skip[static_cast<std::size_t>(k - 1)] : 0);
        const int skip = blocks.skip[static_cast<std::size_t>(k)];
        write_block_mode(enc, cdf, blocks.modes[static_cast<std::size_t>(k)],
                         above_ctx, left_ctx, skip_ctx, skip);
        // skip=1 时整块没有变换层符号；带残差只会出现在首块（无邻居，txb_skip
        // 上下文恒为 0），邻居块走 skip=1 以免踩到未接线的 txb 上下文表。
        if (!skip)
            write_residual_block(enc, blocks.residuals[static_cast<std::size_t>(k)],
                                 /*inter=*/false, /*ctx=*/{}, 0, 0, 0, base_q_idx,
                                 &blocks.residuals_u[static_cast<std::size_t>(k)],
                                 &blocks.residuals_v[static_cast<std::size_t>(k)]);
    }
    return wrap_tile_data(enc.finish());
}

Frame16x16 reconstruct_intra_16x16_split(const Blocks16x16& blocks) {
    Frame16x16 out{};
    for (int k = 0; k < 4; ++k) {
        const int bx = (k % 2) ? 8 : 0;
        const int by = (k >= 2) ? 8 : 0;
        IntraSamples s;
        if (by > 0) {
            s.above = out.y.data() + (by - 1) * 16 + bx;
            s.num_above = 8;
            // above-right = (bx+8..bx+15, by-1)：bx=0 落在帧内，bx=8 越界。
            s.num_above_right = (bx + 8 < 16) ? 8 : -1;
        }
        if (bx > 0) {
            s.left = out.y.data() + by * 16 + (bx - 1);
            s.left_stride = 16;
            s.num_left = 8;
            // below-left 属于解码顺序更晚的左下块，当前块解码时尚未重建。
            s.num_below_left = -1;
        }
        if (by > 0 && bx > 0)
            s.corner = out.y[static_cast<std::size_t>((by - 1) * 16 + bx - 1)];

        const BlockMode8x8& m = blocks.modes[static_cast<std::size_t>(k)];
        IntraPredictParams p;
        p.mode = m.y_mode;
        p.angle_delta = m.angle_delta;
        p.filter_intra_mode = m.filter_intra;
        p.width = 8;
        p.height = 8;
        p.plane = 0;
        p.neighbor_smooth =
            (by > 0 && is_smooth_family_mode(
                           blocks.modes[static_cast<std::size_t>(k - 2)].y_mode)) ||
            (bx > 0 && is_smooth_family_mode(
                           blocks.modes[static_cast<std::size_t>(k - 1)].y_mode));
        predict_intra(s, p, out.y.data() + by * 16 + bx, 16);

        if (!blocks.skip[static_cast<std::size_t>(k)]) {
            const auto signal = residual_signal_8x8(
                blocks.residuals[static_cast<std::size_t>(k)]);
            for (int r = 0; r < 8; ++r) {
                for (int c = 0; c < 8; ++c) {
                    const std::size_t i =
                        static_cast<std::size_t>((by + r) * 16 + bx + c);
                    out.y[i] = static_cast<std::uint8_t>(clip_pixel(
                        static_cast<int>(out.y[i]) +
                        signal[static_cast<std::size_t>(r * 8 + c)]));
                }
            }
        }
    }

    // 色度：4:2:0 下 16x16 帧是 8x8 平面，四个 4x4 象限各用自己子块的 uv_mode。
    for (int k = 0; k < 4; ++k) {
        const int cx = (k % 2) ? 4 : 0;
        const int cy = (k >= 2) ? 4 : 0;
        for (auto* plane : {&out.u, &out.v}) {
            IntraSamples s;
            if (cy > 0) {
                s.above = plane->data() + (cy - 1) * 8 + cx;
                s.num_above = 4;
                s.num_above_right = (cx + 4 < 8) ? 4 : -1;
            }
            if (cx > 0) {
                s.left = plane->data() + cy * 8 + (cx - 1);
                s.left_stride = 8;
                s.num_left = 4;
                s.num_below_left = -1;
            }
            if (cy > 0 && cx > 0)
                s.corner = (*plane)[static_cast<std::size_t>((cy - 1) * 8 + cx - 1)];
            IntraPredictParams p;
            // CFL 不在本路径（需要 4x4 亮度子块的 q3 均值），uv_mode 限定 0..12。
            p.mode = blocks.modes[static_cast<std::size_t>(k)].uv_mode;
            p.width = 4;
            p.height = 4;
            p.plane = 1;
            predict_intra(s, p, plane->data() + cy * 8 + cx, 8);
        }
    }
    return out;
}

std::array<std::int32_t, 64> av1_intra_residual_signal_8x8(
    const Residual8x8& residual, int base_q_idx) {
    return residual_signal_8x8(residual, quant_steps_from_qindex(base_q_idx));
}

// 16x16 亮度 / 8x8 色度的重建信号。帧内预测 + 这两个信号就是编码端的
// 重建平面，必须和解码端逐像素相同（否则 RDO 拿假失真挑模式）。
std::array<std::int32_t, 256> av1_intra_residual_signal_16x16(
    const Residual16x16& residual, int base_q_idx) {
    return residual_signal_square<16>(residual.coeff.data(),
                                      quant_steps_from_qindex(base_q_idx));
}

std::array<std::int32_t, 64> av1_intra_residual_signal_8x8_chroma(
    const Residual8x8& residual, int base_q_idx) {
    return residual_signal_square<8>(residual.coeff.data(),
                                     quant_steps_from_qindex(base_q_idx));
}

std::size_t av1_measure_unit16_bytes(const BlockMode8x8& mode, int above_ctx,
                                     int left_ctx, int skip_ctx, int skip,
                                     const Residual16x16& y, const Residual8x8& u,
                                     const Residual8x8& v, int base_q_idx) {
    RangeEncoder enc;
    write_block_mode(enc, kDefaultCdf, mode, above_ctx, left_ctx, skip_ctx, skip);
    if (!skip)
        write_residual_block16(enc, y, u, v, {}, 0, 0, mode.y_mode, base_q_idx, {}, 0, 0);
    return enc.finish().size();
}

// 32x32 亮度的重建信号：反量化 + 定点 IDCT32。和 16x16 那条是同一个模板
// 实例，移位档按 32 走（两遍之间 >>2、收尾 >>4），必须和解码端逐像素一致。
std::array<std::int32_t, 1024> av1_intra_residual_signal_32x32(
    const Residual32x32& residual, int base_q_idx) {
    return residual_signal_square<32>(residual.coeff.data(),
                                      quant_steps_from_qindex(base_q_idx));
}

std::size_t av1_measure_unit32_bytes(const BlockMode8x8& mode, int above_ctx,
                                     int left_ctx, int skip_ctx, int skip,
                                     const Residual32x32& y, const Residual16x16& u,
                                     const Residual16x16& v, int base_q_idx) {
    RangeEncoder enc;
    // 32x32 的 filter_intra 那一行是 9（见 write_block_mode 的说明），
    // 探针和写码流必须用同一行，否则 RDO 的字节数会和真实码流两套概率。
    write_block_mode(enc, kDefaultCdf, mode, above_ctx, left_ctx, skip_ctx, skip, 0, 0, 9);
    if (!skip)
        write_residual_block32(enc, y, u, v, {}, 0, 0, mode.y_mode, base_q_idx, {}, 0, 0);
    return enc.finish().size();
}

int av1_intra_mode_context(int mode) {
    if (mode < 0 || mode > 12) return 0;
    return kIntraModeContext[mode];
}

std::size_t av1_measure_block_bytes(const BlockMode8x8& mode, int above_ctx,
                                    int left_ctx, int skip_ctx, int skip,
                                    const Residual8x8& residual) {
    RangeEncoder enc;
    if (std::getenv("TERMCHART_AV1_SYM")) std::fprintf(stderr, "ENCBEGIN fn=%s\n", __func__);
    write_block_mode(enc, kDefaultCdf, mode, above_ctx, left_ctx, skip_ctx, skip);
    if (!skip) write_residual_block(enc, residual, /*inter=*/false);
    return enc.finish().size();
}

namespace {

// 按 4x4 单位记录上/左邻居的模式与 skip，供 kfym / skip CDF 选上下文。
struct FrameModeContexts {
    std::vector<std::uint8_t> above_mode;
    std::vector<std::uint8_t> left_mode;
    std::vector<std::uint8_t> above_skip;
    std::vector<std::uint8_t> left_skip;

    void reset(int mi_rows, int mi_cols) {
        const std::size_t n = static_cast<std::size_t>(
            (mi_rows > mi_cols ? mi_rows : mi_cols) + 1);
        above_mode.assign(n, 0);
        left_mode.assign(n, 0);
        above_skip.assign(n, 0);
        left_skip.assign(n, 0);
    }
};

}  // namespace

std::string write_tile_group_intra_frame(const IntraFramePlan& plan,
                                         CdfShadowStore* adapt,
                                         int base_q_idx) {
    if (plan.width < 8 || plan.height < 8 || (plan.width & 7) || (plan.height & 7))
        return {};
    const int mi_rows = (plan.height + 3) >> 2;
    const int mi_cols = (plan.width + 3) >> 2;
    const int units_x = (plan.width + 15) >> 4;
    const int units_y = (plan.height + 15) >> 4;
    const std::size_t unit_count =
        static_cast<std::size_t>(units_x) * static_cast<std::size_t>(units_y);
    if (plan.split16.size() != unit_count || plan.mode16.size() != unit_count ||
        plan.blocks16.size() != unit_count)
        return {};
    // 32x32 层的计划：split32 空表示"一律切到 16x16"（老调用方的默认行为）。
    // 给了就必须给全，缺一项就直接拒绝——半套计划写出来的码流解码端必坏。
    const int units32_x = (plan.width + 31) >> 5;
    const int units32_y = (plan.height + 31) >> 5;
    const std::size_t unit32_count =
        static_cast<std::size_t>(units32_x) * static_cast<std::size_t>(units32_y);
    const bool has32 = !plan.split32.empty();
    if (has32 && (plan.split32.size() != unit32_count ||
                  plan.mode32.size() != unit32_count ||
                  plan.skip32.size() != unit32_count ||
                  plan.res32.size() != unit32_count ||
                  plan.res32_u.size() != unit32_count ||
                  plan.res32_v.size() != unit32_count))
        return {};

    // 关键帧/纯帧内帧的 CDF 必须从默认表重来（AV1 里 primary_ref_frame 为
    // PRIMARY_REF_NONE 时解码端就是拿 default_coef_cdf）。这张影副本表是按
    // CDF 地址做键、跨 tile 复用的，规划阶段（RDO 试算）留下的自适应状态会
    // 污染最终 pass：实测色度 eob_base_tok 基表 964，进最终 pass 时影副本已是
    // 2951，编码端与解码端切分点不同，第一个色度块就分叉。这里无条件清空。
    if (adapt) adapt->clear();
    const CdfDefaultContext& cdf = kDefaultCdf;
    PartitionContext pctx;
    pctx.frame_mi_rows = mi_rows;
    pctx.frame_mi_cols = mi_cols;
    pctx.reset();
    FrameModeContexts modes;
    modes.reset(mi_rows, mi_cols);
    // 解码端 lcoef 数组以 0x40 初始化；每个带残差的 8x8 块按 2x2 个 4x4 回写。
    std::vector<std::uint8_t> res_ctx(
        static_cast<std::size_t>(mi_rows) * static_cast<std::size_t>(mi_cols), 0x40);
    // 色度 lcoef 平面：每个 4x4 色度块一格（4:2:0 下等于半个 mi 网格）。
    const int ucols = (mi_cols + 1) / 2;
    const int urows = (mi_rows + 1) / 2;
    const std::size_t usize = static_cast<std::size_t>(ucols) * static_cast<std::size_t>(urows);
    std::vector<std::uint8_t> uvl_u(usize, 0x40), uvl_v(usize, 0x40);
    // 色度 dc_sign 上下文用的 level 高两位，口径必须和解码端的 lcoef 完全一致：
    // 0x40 无系数 / 0x80 正 DC / 0x00 负 DC。初始化不能给 0x00——在 dav1d 的
    // 口径里 0x00 就是「负 DC」，没写过的邻居格会被当成负系数，色度 dc_sign
    // 直接取错片（第 8 个色度块上/邻居本该是 0x40，我们读到 0x00）。
    std::vector<std::uint8_t> uvs_u(usize, 0x40), uvs_v(usize, 0x40);

    RangeEncoder enc;
    if (std::getenv("TERMCHART_AV1_SYM")) std::fprintf(stderr, "ENCBEGIN fn=%s\n", __func__);
    if (std::getenv("TERMCHART_AV1_SYM")) std::fprintf(stderr, "TGBEGIN\n");
    if (adapt) {
        // 关键帧：CDF 复位到默认表（AV1 的 primary_ref_frame == NONE）。
        adapt->clear();
        enc.attach_cdf_shadow(adapt);
    }

    const auto leaf = [&](const PartitionNode& node) {
        const int px = node.col * 4;
        const int py = node.row * 4;
        const int w = 1 << node.w_log2;
        const int h = 1 << node.h_log2;
        const int above_ctx = kIntraModeContext[modes.above_mode[static_cast<std::size_t>(node.col)]];
        const int left_ctx = kIntraModeContext[modes.left_mode[static_cast<std::size_t>(node.row)]];
        const int skip_ctx = modes.above_skip[static_cast<std::size_t>(node.col)] +
                             modes.left_skip[static_cast<std::size_t>(node.row)];
        const std::size_t unit = static_cast<std::size_t>(py >> 4) *
                                     static_cast<std::size_t>(units_x) +
                                 static_cast<std::size_t>(px >> 4);

        BlockMode8x8 mode;
        int skip = 1;
        if (w <= 8 && h <= 8) {
            const int sub = ((py & 15) >= 8 ? 2 : 0) + ((px & 15) >= 8 ? 1 : 0);
            const FrameBlock8x8& blk = plan.blocks16[unit][static_cast<std::size_t>(sub)];
            if (std::getenv("TERMCHART_AV1_SYM")) std::fprintf(stderr, "TAG mode col=%d row=%d\n", node.col, node.row);
            write_block_mode(enc, cdf, blk.mode, above_ctx, left_ctx, skip_ctx,
                             blk.skip);
            const int ucx = node.col >> 1, ucy = node.row >> 1;
            const auto uvl = [&](const std::vector<std::uint8_t>& pl, int dx, int dy) {
                if (ucx + dx < 0 || ucy + dy < 0 || ucx + dx >= ucols || ucy + dy >= urows)
                    return 0x40;
                return static_cast<int>(
                    pl[static_cast<std::size_t>(ucy + dy) * static_cast<std::size_t>(ucols) +
                       static_cast<std::size_t>(ucx + dx)]);
            };
            // 色度 dc_sign 用的 level 高两位网格：越界必须按 0x40（dav1d 的「无
            // 系数」值）算。早先这里返回 0x00，在 dav1d 口径里等于「负 DC」，
            // 帧角第一块就被判成 ctx 1（解码端是 ctx 0），整条色度从第一个
            // dc_sign 起分叉（第 34 个符号处 f=19840 vs 17536）。
            const auto uvs = [&](const std::vector<std::uint8_t>& pl, int dx, int dy) {
                if (ucx + dx < 0 || ucy + dy < 0 || ucx + dx >= ucols || ucy + dy >= urows)
                    return 0x40;
                return static_cast<int>(
                    pl[static_cast<std::size_t>(ucy + dy) * static_cast<std::size_t>(ucols) +
                       static_cast<std::size_t>(ucx + dx)]);
            };
            // cc.skip_chroma4x4 已偏移到 4x4 / sctx = 7 的起点，此处只补 ca + cl。
            // 未启用色度残差时沿用历史 sctx（7，即下标 0），保证码流与既有解码器一致。
            const bool uv_on = true;
            // skip_chroma4x4 已经偏移到「4x4 色度、sctx = 7」那一行，索引只能补
            // 上/左邻居是否非零（0..2）。此前多加了 3，落到 7+3=10 行，色度 skip
            // 一开始就用错概率表。
            // dav1d：skip[t_dim->ctx][sctx]，色度 4x4 是 sctx = 7 + 上/左 lcoef 非零。
            // skip_chroma4x4 指向 13 行的行首（未偏移），所以这里必须自己补 7。
            const int uvctx_u = uv_on ? 7 + (uvl(uvl_u, 0, -1) != 0x40) + (uvl(uvl_u, -1, 0) != 0x40) : 0;
            const int uvctx_v = uv_on ? 7 + (uvl(uvl_v, 0, -1) != 0x40) + (uvl(uvl_v, -1, 0) != 0x40) : 0;
            // dav1d get_dc_sign_ctx(TX_4X4)：上/左各一个邻居，取 level 高两位
            // （0x40 正 = 1，0xC0 负 = 3，0x00 零 = 0），s = 和 - 2，夹 0..2。
            // 色度 dc_sign 之前一律传 0，第 2 个色度块起就与解码端取到不同概率表。
            const auto dcsign_ctx = [](int a, int l) {
                // 同亮度那处的收尾口径：负和判 1、零判 0、正和判 2，
                // 不是夹到 0..2。
                const int s = ((a & 0xC0) >> 6) + ((l & 0xC0) >> 6) - 2;
                return (s != 0) + (s > 0);
            };
            const int uvsctx_u = uv_on ? dcsign_ctx(uvs(uvs_u, 0, -1), uvs(uvs_u, -1, 0)) : 0;
            const int uvsctx_v = uv_on ? dcsign_ctx(uvs(uvs_v, 0, -1), uvs(uvs_v, -1, 0)) : 0;
            if (!blk.skip) {
                if (std::getenv("TERMCHART_AV1_SYM")) std::fprintf(stderr, "TAG coef col=%d row=%d ymode=%d\n", node.col, node.row, blk.mode.y_mode);
                write_residual_block(enc, blk.residual, /*inter=*/false,
                                     ResidualCtxView{res_ctx.data(), mi_rows, mi_cols},
                                     node.col, node.row, blk.mode.y_mode, base_q_idx,
                                     &blk.residual_u, &blk.residual_v, uvctx_u, uvctx_v,
                                     /*with_uv=*/uv_on, uvsctx_u, uvsctx_v);
                if (uv_on && ucx < ucols && ucy < urows) {
                    bool uz = true, vz = true;
                    for (int i = 0; i < 16; ++i) {
                        uz = uz && (blk.residual_u.coeff[static_cast<std::size_t>(i)] == 0);
                        vz = vz && (blk.residual_v.coeff[static_cast<std::size_t>(i)] == 0);
                    }
                    const std::size_t slot =
                        static_cast<std::size_t>(ucy) * static_cast<std::size_t>(ucols) +
                        static_cast<std::size_t>(ucx);
                    uvl_u[slot] = uz ? 0x40 : 0x50;
                    uvl_v[slot] = vz ? 0x40 : 0x50;
                    // dc_sign 上下文：dav1d 的 lcoef 高位口径是「0x40 无系数 / 0x80 正 /
                    // 0x00 负」，不是「0 零 / 0x40 正 / 0xC0 负」那套。写反了以后
                    // dcsign_ctx 会把「上/左无系数」读成正系数，第一个色度块之后的
                    // dc_sign 概率表就整体错位（曾在这处分叉到第 72 个符号）。
                    const auto sgn = [](int v) { return v == 0 ? 0x40 : (v < 0 ? 0x00 : 0x80); };
                    uvs_u[slot] = static_cast<std::uint8_t>(sgn(blk.residual_u.coeff[0]));
                    uvs_v[slot] = static_cast<std::uint8_t>(sgn(blk.residual_v.coeff[0]));
                }
            }
            mode = blk.mode;
            skip = blk.skip;
        } else if (w == 16 && h == 16) {
            mode = plan.mode16[unit];
            // 16x16 单元：skip 与残差都来自计划本身。以前这里恒写 skip=1，
            // 因为残差写入只有 8x8 一档，16x16 块只能发模式——一旦选了 NONE，
            // 解码端就少读一个 txb，从这块起整帧错位。
            const int unit_skip =
                unit < plan.skip16.size() ? static_cast<int>(plan.skip16[unit]) : 1;
            write_block_mode(enc, cdf, mode, above_ctx, left_ctx, skip_ctx, unit_skip,
                             0, 0, /*filter_intra_row=*/6);
            skip = unit_skip;
            if (unit_skip == 0 && unit < plan.res16.size() &&
                unit < plan.res16_u.size() && unit < plan.res16_v.size()) {
                ChromaCoefGrid cg;
                cg.lvl_u = uvl_u.data();
                cg.lvl_v = uvl_v.data();
                cg.sgn_u = uvs_u.data();
                cg.sgn_v = uvs_v.data();
                cg.cols = ucols;
                cg.rows = urows;
                write_residual_block16(enc, plan.res16[unit], plan.res16_u[unit],
                                       plan.res16_v[unit],
                                       ResidualCtxView{res_ctx.data(), mi_rows, mi_cols},
                                       node.col, node.row, mode.y_mode, base_q_idx, cg,
                                       px >> 3, py >> 3);
            }
        } else {
            // 32x32 块：亮度一个 32x32 txb（只编左上 32x32 的 1024 项），
            // 色度各一个 16x16 txb。skip 与三份残差都来自计划的 32 层，
            // 走不到这里就说明 chooser 和计划对不上，按 skip=1 兜底会让解码端
            // 少读整块系数（整帧从此错位），所以计划缺项时宁可空 tile 也不硬写。
            const std::size_t u32 = static_cast<std::size_t>(py >> 5) *
                                        static_cast<std::size_t>(units32_x) +
                                    static_cast<std::size_t>(px >> 5);
            if (u32 >= plan.mode32.size() || u32 >= plan.skip32.size() ||
                u32 >= plan.res32.size() || u32 >= plan.res32_u.size() ||
                u32 >= plan.res32_v.size()) {
                return;
            }
            mode = plan.mode32[u32];
            const int unit_skip = static_cast<int>(plan.skip32[u32]);
            write_block_mode(enc, cdf, mode, above_ctx, left_ctx, skip_ctx, unit_skip,
                             0, 0, /*filter_intra_row=*/9);
            skip = unit_skip;
            if (unit_skip == 0) {
                ChromaCoefGrid cg;
                cg.lvl_u = uvl_u.data();
                cg.lvl_v = uvl_v.data();
                cg.sgn_u = uvs_u.data();
                cg.sgn_v = uvs_v.data();
                cg.cols = ucols;
                cg.rows = urows;
                write_residual_block32(enc, plan.res32[u32], plan.res32_u[u32],
                                       plan.res32_v[u32],
                                       ResidualCtxView{res_ctx.data(), mi_rows, mi_cols},
                                       node.col, node.row, mode.y_mode, base_q_idx, cg,
                                       px >> 3, py >> 3);
            }
        }

        const int wmi = w >> 2;
        const int hmi = h >> 2;
        for (int i = 0; i < wmi && node.col + i < mi_cols; ++i) {
            modes.above_mode[static_cast<std::size_t>(node.col + i)] =
                static_cast<std::uint8_t>(mode.y_mode);
            modes.above_skip[static_cast<std::size_t>(node.col + i)] =
                static_cast<std::uint8_t>(skip);
        }
        for (int i = 0; i < hmi && node.row + i < mi_rows; ++i) {
            modes.left_mode[static_cast<std::size_t>(node.row + i)] =
                static_cast<std::uint8_t>(mode.y_mode);
            modes.left_skip[static_cast<std::size_t>(node.row + i)] =
                static_cast<std::uint8_t>(skip);
        }
    };

    const PartitionChooser chooser =
        [&](int row, int col, int w_log2, int /*h_log2*/, bool /*has_rows*/,
            bool /*has_cols*/) {
            // 64x64 那一层还没接（use_128x128_superblock 与 64x64 txb 都未做），
            // 一律隐式 SPLIT 到 32x32；32x32 起由计划决定。
            if (w_log2 >= 6) return PartitionType::Split;
            if (w_log2 == 5) {
                if (!has32) return PartitionType::Split;
                const std::size_t u32 =
                    static_cast<std::size_t>((row * 4) >> 5) *
                        static_cast<std::size_t>(units32_x) +
                    static_cast<std::size_t>((col * 4) >> 5);
                if (u32 >= plan.split32.size()) return PartitionType::Split;
                // split32 = 0 才是「这块就是 32x32」；切下去时子块继续按 split16 走。
                return plan.split32[u32] ? PartitionType::Split : PartitionType::None;
            }
            const std::size_t unit =
                static_cast<std::size_t>((row * 4) >> 4) *
                    static_cast<std::size_t>(units_x) +
                static_cast<std::size_t>((col * 4) >> 4);
            return plan.split16[unit] ? PartitionType::Split
                                      : PartitionType::None;
        };

    for (int y = 0; y < plan.height; y += 64)
        for (int x = 0; x < plan.width; x += 64)
            write_partition_tree(enc, cdf.m.partition, pctx, y >> 2, x >> 2, 6,
                                 chooser, leaf);

    if (std::getenv("TERMCHART_AV1_SYM")) std::fprintf(stderr, "TGEND\n");
    return enc.finish();
}


// ---------------------------------------------------------------- stage 8 --
InterBlockSyntax av1_derive_inter_block_syntax(const InterNeighbors& nb,
                                               int bx4, int by4) {
    InterBlockSyntax syn;
    const bool have_top = by4 > 0;
    const bool have_left = bx4 > 0;

    syn.skip_ctx = (have_top ? nb.at(bx4, by4 - 1).skip : 0) +
                   (have_left ? nb.at(bx4 - 1, by4).skip : 0);

    int direct_inter = 0;
    if (have_top && nb.at(bx4, by4 - 1).is_inter) ++direct_inter;
    if (have_left && nb.at(bx4 - 1, by4).is_inter) ++direct_inter;
    syn.ref_ctx = direct_inter > 0 ? 2 : 1;

    struct Cand {
        int x = 0, y = 0, weight = 0;
    };
    std::vector<Cand> nearest, near_list;
    int have_row = 0, have_col = 0, have_newmv = 0;
    auto add = [&](std::vector<Cand>& list, const InterNeighborCell& c, int w) {
        for (auto& e : list) {
            if (e.x == c.mv_x && e.y == c.mv_y) {
                e.weight += w;
                return;
            }
        }
        list.push_back({c.mv_x, c.mv_y, w});
    };
    auto scan_edge = [&](const InterNeighborCell& c, int& have) {
        if (!c.is_inter) return;
        have = 1;
        have_newmv |= c.mf >> 1;
        add(nearest, c, 4);
    };

    if (have_top) scan_edge(nb.at(bx4, by4 - 1), have_row);
    if (have_left) scan_edge(nb.at(bx4 - 1, by4), have_col);
    if (have_top && bx4 + 2 < nb.mi_cols)
        scan_edge(nb.at(bx4 + 2, by4 - 1), have_row);

    const int nearest_match = have_row + have_col;

    if ((have_top || have_left) && bx4 > 0 && by4 > 0) {
        const auto& c = nb.at(bx4 - 1, by4 - 1);
        if (c.is_inter) {
            add(near_list, c, 4);
            have_row = 1;
        }
    }

    const int max_rows = std::min((by4 + 1) >> 1, 3);
    for (int n = 2; n <= 3; ++n) {
        if (have_top && n > 1 && n <= max_rows) {
            const int r = (by4 - 2 * n + 1) | 1;
            if (r >= 0) {
                const int c0 = (bx4 | 1);
                if (c0 < nb.mi_cols) {
                    const auto& c = nb.at(c0, r);
                    if (c.is_inter) {
                        have_row = 1;
                        add(near_list, c, 4);
                    }
                }
            }
        }
    }
    const int max_cols = std::min((bx4 + 1) >> 1, 3);
    for (int n = 2; n <= 3; ++n) {
        if (have_left && n <= max_cols) {
            const int c = (bx4 - 2 * n + 1) | 1;
            if (c >= 0) {
                const int r0 = (by4 | 1);
                if (r0 < nb.mi_rows) {
                    const auto& cell = nb.at(c, r0);
                    if (cell.is_inter) {
                        have_col = 1;
                        add(near_list, cell, 4);
                    }
                }
            }
        }
    }
    const int ref_match_count = have_row + have_col;

    if (nearest_match == 0) {
        syn.newmv_ctx = ref_match_count > 0 ? 1 : 0;
    } else if (nearest_match == 1) {
        syn.newmv_ctx = 3 - have_newmv;
    } else {
        syn.newmv_ctx = 5 - have_newmv;
    }

    std::vector<Cand> stack = nearest;
    for (auto& e : stack) e.weight += 640;
    for (const auto& e : near_list) {
        bool merged = false;
        for (auto& s : stack) {
            if (s.x == e.x && s.y == e.y) {
                s.weight += e.weight;
                merged = true;
                break;
            }
        }
        if (!merged) stack.push_back(e);
    }
    std::stable_sort(stack.begin(), stack.end(),
                     [](const Cand& a, const Cand& b) { return a.weight > b.weight; });
    syn.n_mvs = static_cast<int>(stack.size());
    if (!stack.empty()) {
        syn.mvp_x = stack[0].x;
        syn.mvp_y = stack[0].y;
    }
    if (syn.n_mvs > 1) {
        syn.drl_count = 1;
        syn.drl_ctx1 = stack[0].weight >= 640 ? (stack[1].weight < 640 ? 1 : 0)
                                              : (stack[1].weight < 640 ? 2 : 0);
    }
    return syn;
}

namespace {

void write_inter_block_payload(RangeEncoder& enc, int skip,
                               const InterBlockSyntax& syn, int mv_x, int mv_y,
                               const Residual8x8& residual,
                               const ResidualCtxView& res_view, int col4,
                               int row4, const char* tag = "MEAS",
                               int base_q_idx = 100) {
    const CdfDefaultContext& cdf = kDefaultCdf;
    ETRACE("IBLK[%s] part col=%d row=%d rng=%u", tag, col4, row4, enc.range());
    write_bool_adaptive(enc, cdf.m.skip[syn.skip_ctx], skip);
    ETRACE("IBLK[%s] skip=%d ctx=%d rng=%u", tag, skip, syn.skip_ctx, enc.range());
    write_bool_adaptive(enc, cdf.m.intra[0], 1);
    ETRACE("IBLK[%s] intra=1 rng=%u", tag, enc.range());
    write_bool_adaptive(enc, cdf.m.ref[0][syn.ref_ctx], 0);
    write_bool_adaptive(enc, cdf.m.ref[2][syn.ref_ctx], 0);
    write_bool_adaptive(enc, cdf.m.ref[3][syn.ref_ctx], 0);
    ETRACE("IBLK[%s] ref ctx=%d rng=%u", tag, syn.ref_ctx, enc.range());
    if (skip) {
        // skip 块的语义是 GLOBALMV：dav1d decode.c:1747 中 newmv_mode 位 = 1
        // 才进入 globalmv_mode 子树，其中 globalmv_mode 位 = 0 取 GLOBALMV。
        // 帧头 GMV = IDENTITY ⇒ MV 恒为 0，且无残差。
        write_bool_adaptive(enc, cdf.m.newmv_mode[syn.newmv_ctx], 1);
        write_bool_adaptive(enc, cdf.m.globalmv_mode[0], 0);
        return;
    }
    // newmv_mode 位 = 0 才是 NEWMV（decode.c:1790 的 else 分支）。
    write_bool_adaptive(enc, cdf.m.newmv_mode[syn.newmv_ctx], 0);
    ETRACE("IBLK[%s] newmv=0 n_mvs=%d rng=%u", tag, syn.n_mvs, enc.range());
    if (syn.drl_count) write_bool_adaptive(enc, cdf.m.drl_bit[syn.drl_ctx1], 0);
    const int dx = mv_x - syn.mvp_x;
    const int dy = mv_y - syn.mvp_y;
    const int joint = (dx != 0 ? 1 : 0) | (dy != 0 ? 2 : 0);
    write_symbol_adaptive(enc, cdf.mv.joint, 4, joint);
    ETRACE("IBLK[%s] joint=%d dx=%d dy=%d mvp=(%d,%d) n_mvs=%d drl=%d rng=%u",
           tag, joint, dx, dy, syn.mvp_x, syn.mvp_y, syn.n_mvs, syn.drl_count,
           enc.range());
    if (joint & 2) write_mv_component(enc, cdf, 0, dy);
    if (joint & 1) write_mv_component(enc, cdf, 1, dx);
    write_residual_block(enc, residual, /*inter=*/true, res_view, col4, row4, 0,
                         base_q_idx);
}

}  // namespace

std::size_t av1_measure_inter_block_bytes(int skip, const InterBlockSyntax& syn,
                                          int mv_x, int mv_y,
                                          const Residual8x8& residual,
                                          int base_q_idx) {
    RangeEncoder enc;
    if (std::getenv("TERMCHART_AV1_SYM")) std::fprintf(stderr, "ENCBEGIN fn=%s\n", __func__);
    ResidualCtxView view;
    write_inter_block_payload(enc, skip, syn, mv_x, mv_y, residual, view, 0, 0,
                              "MEAS", base_q_idx);
    return enc.finish().size();
}

std::string write_tile_group_inter_frame(const InterFramePlan& plan,
                                         CdfShadowStore* adapt,
                                         int base_q_idx) {
    if (plan.width < 64 || plan.height < 64 || (plan.width & 63) ||
        (plan.height & 63))
        return {};
    const int mi_rows = plan.height >> 2;
    const int mi_cols = plan.width >> 2;
    const int units_x = plan.width >> 4;
    const int units_y = plan.height >> 4;
    if (plan.blocks16.size() !=
        static_cast<std::size_t>(units_x) * static_cast<std::size_t>(units_y))
        return {};

    const CdfDefaultContext& cdf = kDefaultCdf;
    PartitionContext pctx;
    pctx.frame_mi_rows = mi_rows;
    pctx.frame_mi_cols = mi_cols;
    pctx.reset();
    InterNeighbors nb;
    nb.mi_cols = mi_cols;
    nb.mi_rows = mi_rows;
    nb.cell.assign(static_cast<std::size_t>(mi_rows) * static_cast<std::size_t>(mi_cols),
                   InterNeighborCell{});
    std::vector<std::uint8_t> res_ctx(
        static_cast<std::size_t>(mi_rows) * static_cast<std::size_t>(mi_cols), 0x40);
    RangeEncoder enc;
    if (std::getenv("TERMCHART_AV1_SYM")) std::fprintf(stderr, "ENCBEGIN fn=%s\n", __func__);
    enc.set_trace_tag("leaf");
    if (adapt) {
        // 帧头 error_resilient_mode=1 ⇒ 解码端 primary_ref_frame == NONE
        // （obu.c:488），dav1d 因此把帧内 CDF 复位到默认表
        // （decode.c:3605 dav1d_cdf_thread_init_static）。写端必须同样复位，
        // 否则第二帧第一个符号起 rng 就与解码端分叉。
        adapt->clear();
        enc.attach_cdf_shadow(adapt);
    }

    const PartitionChooser chooser = [&](int /*row*/, int /*col*/, int w_log2,
                                         int /*h_log2*/, bool /*has_rows*/,
                                         bool /*has_cols*/) {
        return w_log2 >= 4 ? PartitionType::Split : PartitionType::None;
    };

    const PartitionLeafWriter leaf = [&](const PartitionNode& node) {
        const int bx4 = node.col;
        const int by4 = node.row;
        const int px = bx4 * 4;
        const int py = by4 * 4;
        const std::size_t unit = static_cast<std::size_t>(py >> 4) *
                                     static_cast<std::size_t>(units_x) +
                                 static_cast<std::size_t>(px >> 4);
        const int sub = ((py & 15) >= 8 ? 2 : 0) + ((px & 15) >= 8 ? 1 : 0);
        const InterFrameBlock& blk = plan.blocks16[unit][static_cast<std::size_t>(sub)];
        const InterBlockSyntax syn = av1_derive_inter_block_syntax(nb, bx4, by4);
        const ResidualCtxView view{res_ctx.data(), mi_rows, mi_cols};
        write_inter_block_payload(enc, blk.skip, syn, blk.mv_x, blk.mv_y,
                                  blk.residual, view, node.col, node.row, "LEAF",
                                  base_q_idx);
        for (int r = 0; r < 2; ++r) {
            for (int c = 0; c < 2; ++c) {
                auto& cell = nb.at(bx4 + c, by4 + r);
                cell.mv_x = blk.skip ? 0 : blk.mv_x;
                cell.mv_y = blk.skip ? 0 : blk.mv_y;
                cell.mf = blk.skip ? 1 : 2;
                cell.is_inter = 1;
                cell.skip = blk.skip;
            }
        }
    };

    for (int y = 0; y < plan.height; y += 64)
        for (int x = 0; x < plan.width; x += 64)
            write_partition_tree(enc, cdf.m.partition, pctx, y >> 2, x >> 2, 6,
                                 chooser, leaf);

    return enc.finish();
}

}  // namespace termchart::media::encoder::av1
