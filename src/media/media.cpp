#include "termchart/media/media.hpp"

#include <algorithm>
#include <array>
#include <memory>
#include <mutex>
#include <utility>

#include "termchart/media/encoder/i_encoder.hpp"
#include "termchart/media/video/muxer/i_video_muxer.hpp"

#include "termchart/media/image/gif_encode.hpp"
#include "termchart/media/image/jpeg_encode.hpp"
#include "termchart/media/image/mp4.hpp"
#include "termchart/media/image/png_encode.hpp"
#include "termchart/media/image/webp_encode.hpp"

#include "image/av1_encode.hpp"

namespace termchart::media {
namespace {

using termchart::media::image::Bitmap;
using termchart::media::image::EncodeOptions;

class PngEncoder final : public IEncoder {
public:
    [[nodiscard]] std::string encode(std::span<const Bitmap> frames,
                                     const EncodeOptions&) override {
        return frames.empty() ? std::string{} : termchart::media::image::encode_png(frames[0]);
    }
    [[nodiscard]] std::string_view name() const noexcept override { return "png"; }
};

class JpegEncoder final : public IEncoder {
public:
    [[nodiscard]] std::string encode(std::span<const Bitmap> frames,
                                     const EncodeOptions& opts) override {
        return frames.empty() ? std::string{} : termchart::media::image::encode_jpeg(frames[0], opts.quality);
    }
    [[nodiscard]] std::string_view name() const noexcept override { return "jpeg"; }
};

class GifEncoder final : public IEncoder {
public:
    [[nodiscard]] std::string encode(std::span<const Bitmap> frames,
                                     const EncodeOptions& opts) override {
        return termchart::media::image::encode_gif(frames, opts);
    }
    [[nodiscard]] std::string_view name() const noexcept override { return "gif"; }
};

class WebpEncoder final : public IEncoder {
public:
    [[nodiscard]] std::string encode(std::span<const Bitmap> frames,
                                     const EncodeOptions& opts) override {
        return termchart::media::image::encode_webp(frames, opts);
    }
    [[nodiscard]] std::string_view name() const noexcept override { return "webp"; }
};

class Mp4Encoder final : public IEncoder {
public:
    [[nodiscard]] std::string encode(std::span<const Bitmap> frames,
                                     const EncodeOptions& opts) override {
        return termchart::media::image::encode_mp4(frames, opts);
    }
    [[nodiscard]] std::string_view name() const noexcept override { return "mp4"; }
};

class Av1Encoder final : public IEncoder {
public:
    [[nodiscard]] std::string encode(std::span<const Bitmap> frames,
                                     const EncodeOptions& opts) override {
        // 公开入口的 prediction_only 默认是 true（只写帧内预测、残差全 skip），
        // 一张 2480x2840 的图会掉到几百字节的纯色块——那不是图片，是模式图。
        // 真编图片必须走残差路径。
        termchart::media::image::Av1FrameEncodeOptions aopt;
        aopt.prediction_only = false;
        // quality(1..100) → base_q_idx(1..255)。早先写作
        //   clamp((100-quality)*63/100, 32, 63)
        // 这个式子在 quality≥50 时结果一律 <32，被下限抬成 32，于是 50~100 全部落到
        // 同一个 qindex——实测 quality 50/60/70/85/95/100 编出的 IVF 逐字节相同，
        // 用户把质量往上调完全没有效果，且最高质量被封在 qindex=32。
        // 现在按两段线性映射：
        //   quality 100 → qidx 1（近无损，实测 62dB，肉眼等价无损）
        //   quality  85 → qidx 32（与旧行为默认点连续，不悄悄降画质）
        //   quality   1 → qidx 255（最差）
        // 下限取 1 而不是 0：qindex=0 会让码流进入 AV1 的 CodedLossless 语义
        // （TxMode 强制 ONLY_4X4，且解码端不再读 loop_filter/cdef/lr/tx_mode 等段），
        // 本编码器只实现有损帧内路径，内部入口对 0 显式拒绝。
        const int q = std::clamp(opts.quality, 1, 100);
        aopt.base_q_idx = (q >= 85) ? 1 + (100 - q) * 31 / 15
                                    : 32 + (85 - q) * (255 - 32) / 84;
        // 走多帧重载：每帧独立 KEY_FRAME、序列头只在首帧写一次（av1_encode.cpp 里
        // i==0 时才带 sequence header），dav1d 能逐帧解出。
        // 早先这里为了绕开"多帧 color plane 解码失败"只编了 frames.front()，结果是
        // 一段海报动画导成 AV1 只剩第一帧、后面全是静帧。多帧路径修好后复测：
        // 64x64 / 128x64 / 512x192 / 640x480 / 1280x1420 / 1920x1080 六个尺寸
        // 各 3 帧，解码 3/3 全出，Y 45~53dB、U/V 44~51dB，色度无异常。
        if (frames.empty()) return {};
        aopt.fps_num = opts.fps > 0 ? opts.fps : 25;
        aopt.fps_den = 1;
        return termchart::media::image::encode_av1_ivf(frames, aopt);
    }
    [[nodiscard]] std::string_view name() const noexcept override { return "av1"; }
};

// 现有 encode_* 已经产出完整文件字节；封装器先做直通，保留容器拆分点。
class PassthroughMuxer final : public IVideoMuxer {
public:
    PassthroughMuxer(std::string name, std::string extension, MuxKind kind) noexcept
        : name_(std::move(name)), extension_(std::move(extension)), kind_(kind) {}

    [[nodiscard]] MuxKind kind() const noexcept override { return kind_; }
    [[nodiscard]] std::string_view name() const noexcept override { return name_; }
    [[nodiscard]] std::string_view extension() const noexcept override { return extension_; }

    [[nodiscard]] std::string mux(std::span<const std::string> streams,
                                  const EncodeOptions&) override {
        return streams.empty() ? std::string{} : streams.front();
    }

private:
    std::string name_;
    std::string extension_;
    MuxKind kind_;
};

// ---------------------------------------------------------------- AVIF 容器
//
// Av1Encoder 产出的是 IVF（DKIF 头 + 12 字节帧头 + 裸 OBU 流），那是「按帧
// 存裸码流」的调试容器，不是图片格式。AVIF 是 ISO-BMFF 结构：ftyp + meta
// （内含 ispe/pixi/av1C/colr 四个属性 + ipma 关联 + iloc 定位）+ mdat。
//
// 之前这里注册的是 PassthroughMuxer("avif","ivf")，等于把 IVF 字节原样吐到
// .avif 文件名下——扩展名是 avif、内容却不是，任何解码器都打不开。本类把它
// 补成真容器。
//
// 三个容易写错、且写错后解码器只会静默失败的字段：
//   1. iloc 用 base_offset_size=0，把文件绝对偏移直接写进 extent_offset；
//      base_offset 字段整段省略。写成 base_offset 会让偏移落错位置。
//   2. ipma 的 entry_count 是 32 位，不是 8 位（ISO/IEC 14496-12）。
//   3. av1C 必须携带 sequence header OBU 原字节，否则解码器拿不到 profile /
//      level / 色度采样格式。
namespace avif_detail {

void put32(std::string& s, std::uint32_t v) {
    s += static_cast<char>((v >> 24) & 0xFF);
    s += static_cast<char>((v >> 16) & 0xFF);
    s += static_cast<char>((v >> 8) & 0xFF);
    s += static_cast<char>(v & 0xFF);
}

void put16(std::string& s, std::uint32_t v) {
    s += static_cast<char>((v >> 8) & 0xFF);
    s += static_cast<char>(v & 0xFF);
}

std::string box(std::string_view type, const std::string& payload) {
    std::string out;
    put32(out, static_cast<std::uint32_t>(payload.size() + 8));
    out.append(type.data(), type.size());
    out += payload;
    return out;
}

std::string fullbox(std::string_view type, std::uint8_t version, std::uint32_t flags,
                    const std::string& payload) {
    std::string body;
    body += static_cast<char>(version);
    body += static_cast<char>((flags >> 16) & 0xFF);
    body += static_cast<char>((flags >> 8) & 0xFF);
    body += static_cast<char>(flags & 0xFF);
    body += payload;
    return box(type, body);
}

std::uint32_t rd32(const std::string& s, std::size_t i) {
    return (static_cast<std::uint32_t>(static_cast<std::uint8_t>(s[i])) << 24) |
           (static_cast<std::uint32_t>(static_cast<std::uint8_t>(s[i + 1])) << 16) |
           (static_cast<std::uint32_t>(static_cast<std::uint8_t>(s[i + 2])) << 8) |
           static_cast<std::uint32_t>(static_cast<std::uint8_t>(s[i + 3]));
}

// IVF 的帧长度是 4 字节小端。用 16 位读会把 >64KB 的帧截成低位，
// mdat 里就只剩半截码流，解码端报 color planes failed。
std::uint32_t rdl32(const std::string& s, std::size_t i) {
    return static_cast<std::uint32_t>(static_cast<std::uint8_t>(s[i])) |
           (static_cast<std::uint32_t>(static_cast<std::uint8_t>(s[i + 1])) << 8) |
           (static_cast<std::uint32_t>(static_cast<std::uint8_t>(s[i + 2])) << 16) |
           (static_cast<std::uint32_t>(static_cast<std::uint8_t>(s[i + 3])) << 24);
}

std::uint32_t rdl16(const std::string& s, std::size_t i) {
    return static_cast<std::uint32_t>(static_cast<std::uint8_t>(s[i])) |
           (static_cast<std::uint32_t>(static_cast<std::uint8_t>(s[i + 1])) << 8);
}

// 剥掉 IVF 的 temporal delimiter OBU（0x12 0x00），只留画面数据；
// 同时捎带找出 sequence header OBU（type==1）供 av1C 使用。
bool strip_ivf(const std::string& ivf, std::string& obus, std::string& seq_obu,
               std::uint32_t& w, std::uint32_t& h) {
    if (ivf.size() < 32 || ivf.compare(0, 4, "DKIF") != 0) return false;
    const std::uint32_t header_len = rdl16(ivf, 6);
    w = rdl16(ivf, 12);
    h = rdl16(ivf, 14);
    if (w == 0 || h == 0) return false;

    std::string raw;
    std::size_t pos = header_len;
    while (pos + 12 <= ivf.size()) {
        const std::uint32_t len = rdl32(ivf, pos);
        pos += 12;
        if (len == 0 || pos + len > ivf.size()) break;
        raw.append(ivf, pos, len);
        pos += len;
    }
    if (raw.empty()) return false;

    // 首帧前的 temporal delimiter 不能进 mdat。
    if (raw.size() >= 2 && static_cast<std::uint8_t>(raw[0]) == 0x12 &&
        static_cast<std::uint8_t>(raw[1]) == 0x00) {
        raw.erase(0, 2);
    }
    obus = raw;

    // OBU 头：forbidden(1) type(4) extension(1) has_size(1) reserved(1)。
    // sequence header 的 type 值是 1。
    for (std::size_t i = 0; i + 2 <= obus.size();) {
        const auto head = static_cast<std::uint8_t>(obus[i]);
        const int type = (head >> 3) & 0x0F;
        const bool has_size = (head >> 1) & 1;
        if (!has_size) return false;
        std::size_t j = i + 1;
        std::uint32_t sz = 0;
        int shift = 0;
        while (j < obus.size()) {
            const auto b = static_cast<std::uint8_t>(obus[j++]);
            sz |= static_cast<std::uint32_t>(b & 0x7F) << shift;
            shift += 7;
            if ((b & 0x80) == 0) break;
        }
        if (j + sz > obus.size()) return false;
        if (type == 1) {
            seq_obu = obus.substr(i, j - i + sz);
            break;
        }
        i = j + sz;
    }
    return true;
}

}  // namespace avif_detail

class AvifMuxer final : public IVideoMuxer {
public:
    [[nodiscard]] MuxKind kind() const noexcept override { return MuxKind::SingleFrame; }
    [[nodiscard]] std::string_view name() const noexcept override { return "avif"; }
    [[nodiscard]] std::string_view extension() const noexcept override { return "avif"; }

    [[nodiscard]] std::string mux(std::span<const std::string> streams,
                                  const EncodeOptions&) override {
        if (streams.empty() || streams.front().empty()) return {};
        const std::string& ivf = streams.front();
        std::string obus, seq_obu;
        std::uint32_t w = 0, h = 0;
        if (!avif_detail::strip_ivf(ivf, obus, seq_obu, w, h) || seq_obu.empty()) return {};

        using namespace avif_detail;  // NOLINT

        // av1C：4 字节固定头 + sequence header 原字节。
        //   0x81 = marker(1) | version(1)
        //   0x0C = seq_profile(3)=0 | seq_level_idx_0(5)=12（Level 5.0）
        //   0x0C = tier(1)=0 | high_bitdepth(1)=0 | twelve_bit(1)=0 |
        //          monochrome(1)=0 | chroma_subsampling_x(1)=1 |
        //          chroma_subsampling_y(1)=1 | chroma_sample_position(2)=0
        //   0x00 = 保留位
        std::string av1c;
        av1c += static_cast<char>(0x81);
        av1c += static_cast<char>(0x0C);
        av1c += static_cast<char>(0x0C);
        av1c += static_cast<char>(0x00);
        av1c += seq_obu;

        std::string ftyp = box("ftyp", std::string("avif", 4) +
                                            [] {
                                                std::string t;
                                                put32(t, 0);
                                                return t;
                                            }() +
                                            std::string("avif", 4) + std::string("mif1", 4) +
                                            std::string("miaf", 4) + std::string("MA1B", 4));

        std::string hdlr = fullbox("hdlr", 0, 0,
                                   [] {
                                       std::string t;
                                       put32(t, 0);
                                       return t;
                                   }() +
                                       std::string("pict", 4) +
                                       [] {
                                           std::string t;
                                           put32(t, 0);
                                           put32(t, 0);
                                           put32(t, 0);
                                           return t;
                                       }() +
                                       std::string(1, '\0'));

        std::string pitm = fullbox("pitm", 0, 0,
                                   [] {
                                       std::string t;
                                       put16(t, 1);
                                       return t;
                                   }());

        // iloc 先占位：mdat 的绝对偏移要等 meta 的总长度定下来才能算，
        // 这里用与真实值相同的字节宽度（4B offset / 4B length）先编排，
        // 稍后用 patch 回填。
        const std::size_t iloc_off_pos_placeholder = 0;  // 未使用，见下方两段构建
        (void)iloc_off_pos_placeholder;

        std::string iloc_head;
        iloc_head += fullbox("iloc", 0, 0,
                             [] {
                                 std::string t;
                                 t += static_cast<char>(0x44);  // offset_size=4,length_size=4
                                 t += static_cast<char>(0x00);  // base_offset_size=0
                                 put16(t, 1);                   // item_count
                                 put16(t, 1);                   // item_ID
                                 put16(t, 0);                   // data_reference_index
                                 put16(t, 1);                   // extent_count
                                 return t;
                             }());

        std::string infe = fullbox("infe", 2, 0,
                                   [] {
                                       std::string t;
                                       put16(t, 1);
                                       put16(t, 0);
                                       t += std::string("av01", 4);
                                       t += std::string(1, '\0');
                                       return t;
                                   }());
        std::string iinf = fullbox("iinf", 0, 0,
                                   [] {
                                       std::string t;
                                       put16(t, 1);
                                       return t;
                                   }() +
                                   infe);

        std::string ispe = fullbox("ispe", 0, 0,
                                   [w, h] {
                                       std::string t;
                                       put32(t, w);
                                       put32(t, h);
                                       return t;
                                   }());
        std::string pixi = fullbox("pixi", 0, 0,
                                   [] {
                                       std::string t;
                                       t += static_cast<char>(3);
                                       t += static_cast<char>(8);
                                       t += static_cast<char>(8);
                                       t += static_cast<char>(8);
                                       return t;
                                   }());
        std::string av1c_box = box("av1C", av1c);
        // colr/nclx：primaries=1(BT.709) transfer=13(sRGB) matrix=6(BT.601)
        // full_range_flag=1（与 4:2:0 全范围的 YUV 取值一致）。
        std::string colr = box("colr", std::string("nclx", 4) +
                                           [] {
                                               std::string t;
                                               put16(t, 1);
                                               put16(t, 13);
                                               put16(t, 6);
                                               t += static_cast<char>(0x80);
                                               return t;
                                           }());
        std::string ipco = box("ipco", ispe + pixi + av1c_box + colr);
        // ipma：1 ispe / 2 pixi / 3 av1C(essential) / 4 colr。
        std::string ipma = fullbox("ipma", 0, 0,
                                   [] {
                                       std::string t;
                                       put32(t, 1);  // entry_count：32 位
                                       put16(t, 1);
                                       t += static_cast<char>(4);
                                       t += static_cast<char>(0x01);
                                       t += static_cast<char>(0x02);
                                       t += static_cast<char>(0x80 | 3);
                                       t += static_cast<char>(0x04);
                                       return t;
                                   }());
        std::string iprp = box("iprp", ipco + ipma);

        // mdat 载荷起始偏移 = ftyp + 8(iloc 头) + meta 内容 + 8(mdat 头)。
        // 先按长度 0 拼出 meta 求长度，再回填——偏移是绝对值，跨 box 依赖。
        std::string meta_zero = fullbox("meta", 0, 0, hdlr + pitm + iloc_head +
                                                          [] {
                                                              std::string t;
                                                              put32(t, 0);
                                                              put32(t, 0);
                                                              return t;
                                                          }() +
                                                          iinf + iprp);
        const std::uint32_t payload_offset =
            static_cast<std::uint32_t>(ftyp.size() + meta_zero.size() + 8);

        std::string iloc = fullbox("iloc", 0, 0,
                                   [&] {
                                       std::string t;
                                       t += static_cast<char>(0x44);
                                       t += static_cast<char>(0x00);
                                       put16(t, 1);
                                       put16(t, 1);
                                       put16(t, 0);
                                       put16(t, 1);
                                       put32(t, payload_offset);
                                       put32(t, static_cast<std::uint32_t>(obus.size()));
                                       return t;
                                   }());
        std::string meta = fullbox("meta", 0, 0, hdlr + pitm + iloc + iinf + iprp);
        std::string mdat = box("mdat", obus);
        return ftyp + meta + mdat;
    }
};

std::once_flag g_once;

void do_register() {
    auto& encoders = EncoderRegistry::instance();
    encoders.register_encoder("png", [] { return std::make_unique<PngEncoder>(); });
    encoders.register_encoder("jpeg", [] { return std::make_unique<JpegEncoder>(); });
    encoders.register_encoder("jpg", [] { return std::make_unique<JpegEncoder>(); });
    encoders.register_encoder("gif", [] { return std::make_unique<GifEncoder>(); });
    encoders.register_encoder("webp", [] { return std::make_unique<WebpEncoder>(); });
    encoders.register_encoder("mp4", [] { return std::make_unique<Mp4Encoder>(); });
    encoders.register_encoder("av1", [] { return std::make_unique<Av1Encoder>(); });
    encoders.register_encoder("ivf", [] { return std::make_unique<Av1Encoder>(); });
    encoders.register_encoder("avif", [] { return std::make_unique<Av1Encoder>(); });

    auto& muxers = MuxerRegistry::instance();
    const auto single = MuxKind::SingleFrame;
    const auto multi = MuxKind::MultiFrame;
    muxers.register_muxer("png", [single] {
        return std::make_unique<PassthroughMuxer>("png", "png", single);
    });
    muxers.register_muxer("jpeg", [single] {
        return std::make_unique<PassthroughMuxer>("jpeg", "jpg", single);
    });
    muxers.register_muxer("jpg", [single] {
        return std::make_unique<PassthroughMuxer>("jpg", "jpg", single);
    });
    muxers.register_muxer("webp", [multi] {
        return std::make_unique<PassthroughMuxer>("webp", "webp", multi);
    });
    muxers.register_muxer("gif", [multi] {
        return std::make_unique<PassthroughMuxer>("gif", "gif", multi);
    });
    muxers.register_muxer("mp4", [multi] {
        return std::make_unique<PassthroughMuxer>("mp4", "mp4", multi);
    });
    muxers.register_muxer("av1", [multi] {
        return std::make_unique<PassthroughMuxer>("av1", "ivf", multi);
    });
    muxers.register_muxer("ivf", [multi] {
        return std::make_unique<PassthroughMuxer>("ivf", "ivf", multi);
    });
    // avif 走真容器：把 Av1Encoder 的 IVF 重新封成 ISO-BMFF。
    // （此前是 PassthroughMuxer("avif","ivf")，扩展名与内容不符。）
    muxers.register_muxer("avif", [single] {
        return std::make_unique<AvifMuxer>();
    });
}

}  // namespace

void register_all_builtin_codecs() {
    std::call_once(g_once, do_register);
}

std::string encode(std::span<const Bitmap> frames, std::string_view format,
                   const EncodeOptions& opts) {
    register_all_builtin_codecs();
    auto encoder = EncoderRegistry::instance().create(format);
    if (!encoder) return {};
    std::string stream = encoder->encode(frames, opts);
    if (stream.empty()) return {};
    auto muxer = MuxerRegistry::instance().create(format);
    if (!muxer) return stream;
    std::array<std::string, 1> streams{std::move(stream)};
    return muxer->mux(streams, opts);
}

bool has_encoder(std::string_view format) {
    register_all_builtin_codecs();
    return EncoderRegistry::instance().has(format);
}

std::vector<std::string> encoder_names() {
    register_all_builtin_codecs();
    return EncoderRegistry::instance().names();
}

bool is_multiframe(std::string_view format) {
    register_all_builtin_codecs();
    auto muxer = MuxerRegistry::instance().create(format);
    return muxer != nullptr && muxer->kind() == MuxKind::MultiFrame;
}

std::string extension_for(std::string_view format) {
    register_all_builtin_codecs();
    auto muxer = MuxerRegistry::instance().create(format);
    return muxer ? std::string(muxer->extension()) : std::string{};
}

}  // namespace termchart::media
