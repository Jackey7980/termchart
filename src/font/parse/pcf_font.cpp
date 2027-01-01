// pcf_font.cpp —— X11 PCF 点阵字体解析
#include "src/font/parse/pcf_font.hpp"

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <utility>
#include <vector>

#include "src/font/parse/sfnt_reader.hpp"
#include "src/font/parse/zlib_inflate.hpp"

namespace termchart::font::parse::detail {
namespace {

constexpr std::uint32_t kPcfMetrics = 1u << 2;
constexpr std::uint32_t kPcfBitmaps = 1u << 3;
constexpr std::uint32_t kPcfEncodings = 1u << 5;
constexpr std::uint32_t kPcfCompressedMetrics = 0x100u;
constexpr std::uint32_t kPcfByteMask = 1u << 2;
constexpr std::uint32_t kPcfBitMask = 1u << 3;
constexpr std::uint64_t kMaxPcfBytes = 64ull * 1024ull * 1024ull;

bool in_bounds(std::uint64_t off, std::uint64_t count, std::size_t size) noexcept {
    return off <= size && count <= size - off;
}
std::uint32_t le32(const std::uint8_t* p) noexcept {
    return static_cast<std::uint32_t>(p[0]) | (static_cast<std::uint32_t>(p[1]) << 8) |
           (static_cast<std::uint32_t>(p[2]) << 16) | (static_cast<std::uint32_t>(p[3]) << 24);
}
std::uint16_t rd16(const std::uint8_t* p, bool msb) noexcept {
    return msb ? static_cast<std::uint16_t>((static_cast<std::uint16_t>(p[0]) << 8) | p[1])
               : static_cast<std::uint16_t>(static_cast<std::uint16_t>(p[0]) | (static_cast<std::uint16_t>(p[1]) << 8));
}
std::int16_t rd16s(const std::uint8_t* p, bool msb) noexcept {
    return static_cast<std::int16_t>(rd16(p, msb));
}
std::uint32_t rd32(const std::uint8_t* p, bool msb) noexcept {
    return msb ? ((static_cast<std::uint32_t>(p[0]) << 24) |
                  (static_cast<std::uint32_t>(p[1]) << 16) |
                  (static_cast<std::uint32_t>(p[2]) << 8) | p[3])
               : le32(p);
}

struct TocEntry {
    std::uint32_t type = 0;
    std::uint32_t format = 0;
    std::uint32_t size = 0;
    std::uint32_t offset = 0;
};

}  // namespace

PcfBackend::PcfBackend(std::vector<std::uint8_t> bytes) noexcept {
    if (bytes.size() >= 2 && bytes[0] == 0x1Fu && bytes[1] == 0x8Bu) {
        auto inflated = gzip_inflate(bytes.data(), bytes.size(),
                                     static_cast<std::size_t>(kMaxPcfBytes));
        if (!inflated) return;
        bytes = std::move(*inflated);
    }
    if (bytes.size() < 8) return;
    const bool magic_ok = (bytes[0] == 0x01 && bytes[1] == 'f' && bytes[2] == 'c' && bytes[3] == 'p') ||
                          (bytes[0] == 'p' && bytes[1] == 'c' && bytes[2] == 'f' && bytes[3] == 0x01);
    if (!magic_ok) return;
    const std::uint32_t n_tables = le32(bytes.data() + 4);
    if (n_tables == 0 || n_tables > 4096 ||
        !in_bounds(8, 16ULL * n_tables, bytes.size())) {
        return;
    }
    std::vector<TocEntry> toc;
    for (std::uint32_t i = 0; i < n_tables; ++i) {
        const std::uint8_t* p = bytes.data() + 8 + 16 * i;
        TocEntry e{le32(p), le32(p + 4), le32(p + 8), le32(p + 12)};
        if (!in_bounds(e.offset, e.size, bytes.size())) return;
        toc.push_back(e);
    }
    const auto find = [&](std::uint32_t type) -> const TocEntry* {
        for (const auto& e : toc) {
            if (e.type == type) return &e;
        }
        return nullptr;
    };
    const TocEntry* t_metrics = find(kPcfMetrics);
    const TocEntry* t_bitmaps = find(kPcfBitmaps);
    const TocEntry* t_enc = find(kPcfEncodings);
    if (!t_metrics || !t_bitmaps || !t_enc) return;
    if (t_metrics->size < 8 || t_bitmaps->size < 12 || t_enc->size < 14) return;

    // METRICS
    const std::uint32_t mfmt = le32(bytes.data() + t_metrics->offset);
    const bool m_msb = (mfmt & kPcfByteMask) != 0;
    const bool compressed = (mfmt & kPcfCompressedMetrics) != 0;
    std::size_t mpos = t_metrics->offset + 4;
    std::uint32_t mcount = compressed ? rd16(bytes.data() + mpos, m_msb)
                                      : rd32(bytes.data() + mpos, m_msb);
    mpos += compressed ? 2 : 4;
    const std::uint64_t mrec = compressed ? 5 : 12;
    if (mcount == 0 || mcount > 65535 ||
        !in_bounds(mpos - t_metrics->offset, mrec * mcount, t_metrics->size)) {
        return;
    }
    metrics_.resize(mcount);
    for (std::uint32_t i = 0; i < mcount; ++i) {
        const std::uint8_t* p = bytes.data() + mpos + i * mrec;
        Metric m;
        if (compressed) {
            m.lsb = static_cast<std::int16_t>(static_cast<int>(p[0]) - 0x80);
            m.rsb = static_cast<std::int16_t>(static_cast<int>(p[1]) - 0x80);
            m.width = static_cast<std::int16_t>(static_cast<int>(p[2]) - 0x80);
            m.ascent = static_cast<std::int16_t>(static_cast<int>(p[3]) - 0x80);
            m.descent = static_cast<std::int16_t>(static_cast<int>(p[4]) - 0x80);
        } else {
            m.lsb = rd16s(p, m_msb);
            m.rsb = rd16s(p + 2, m_msb);
            m.width = rd16s(p + 4, m_msb);
            m.ascent = rd16s(p + 6, m_msb);
            m.descent = rd16s(p + 8, m_msb);
        }
        metrics_[i] = m;
    }

    // BITMAPS
    const std::uint8_t* bp = bytes.data() + t_bitmaps->offset;
    const std::uint32_t bfmt = le32(bp);
    const bool b_msb = (bfmt & kPcfByteMask) != 0;
    glyph_pad_ = static_cast<std::uint8_t>(bfmt & 3u);
    msb_first_ = (bfmt & kPcfBitMask) == 0;
    const std::uint32_t bcount = rd32(bp + 4, b_msb);
    if (bcount != mcount) return;
    const std::uint64_t offsets_len = 4ULL * (static_cast<std::uint64_t>(bcount) + 1);
    std::size_t sizes_at = 8 + static_cast<std::size_t>(offsets_len);
    if (!in_bounds(8, offsets_len + 16, t_bitmaps->size)) return;
    std::vector<std::uint32_t> offsets(bcount + 1);
    for (std::uint32_t i = 0; i <= bcount; ++i) {
        offsets[i] = rd32(bp + 8 + 4 * i, b_msb);
    }
    const std::uint32_t chosen_size = rd32(bp + sizes_at + 4 * glyph_pad_, b_msb);
    bitmap_data_off_ = t_bitmaps->offset + sizes_at + 16;
    if (!in_bounds(bitmap_data_off_, chosen_size, bytes.size())) return;
    bitmap_data_size_ = chosen_size;
    bitmaps_.resize(bcount);
    for (std::uint32_t i = 0; i < bcount; ++i) {
        const std::uint32_t start = offsets[i];
        const std::uint32_t end = (i + 1 <= bcount) ? offsets[i + 1]
                                                    : static_cast<std::uint32_t>(chosen_size);
        if (end < start || end > chosen_size) return;
        bitmaps_[i] = BitmapInfo{start, end - start};
    }
    for (std::uint32_t i = 1; i < bcount; ++i) {
        if (offsets[i] < offsets[i - 1]) return;
    }

    // ENCODINGS
    const std::uint8_t* ep = bytes.data() + t_enc->offset;
    const std::uint32_t efmt = le32(ep);
    const bool e_msb = (efmt & kPcfByteMask) != 0;
    const std::int16_t min_c2 = rd16s(ep + 4, e_msb);
    const std::int16_t max_c2 = rd16s(ep + 6, e_msb);
    const std::int16_t min_b1 = rd16s(ep + 8, e_msb);
    const std::int16_t max_b1 = rd16s(ep + 10, e_msb);
    if (min_c2 > max_c2 || min_b1 > max_b1) return;
    const std::uint64_t n_idx = (static_cast<std::uint64_t>(max_c2) -
                                 static_cast<std::uint64_t>(min_c2) + 1) *
                                (static_cast<std::uint64_t>(max_b1) -
                                 static_cast<std::uint64_t>(min_b1) + 1);
    if (!in_bounds(14, 2ULL * n_idx, t_enc->size)) return;
    for (std::uint64_t k = 0; k < n_idx; ++k) {
        const std::uint16_t gid = rd16(ep + 14 + 2 * k, e_msb);
        if (gid == 0xFFFFu || gid >= mcount) continue;
        const std::uint64_t row = k / static_cast<std::uint64_t>(max_c2 - min_c2 + 1);
        const std::uint64_t col = k % static_cast<std::uint64_t>(max_c2 - min_c2 + 1);
        const char32_t cp = static_cast<char32_t>(
            (static_cast<std::uint32_t>(min_b1) + static_cast<std::uint32_t>(row)) * 256u +
            (static_cast<std::uint32_t>(min_c2) + static_cast<std::uint32_t>(col)));
        cmap_[cp] = gid;
    }

    // 全局 UPEM/度量取最大值
    int max_asc = 1, max_desc = 1;
    for (const auto& m : metrics_) {
        max_asc = std::max(max_asc, static_cast<int>(m.ascent));
        max_desc = std::max(max_desc, static_cast<int>(m.descent));
    }
    units_per_em_ = static_cast<double>(max_asc + max_desc);
    ascent_ = static_cast<double>(max_asc);
    descent_ = -static_cast<double>(max_desc);
    data_ = std::move(bytes);
    valid_ = true;
    identity_ = next_backend_identity();
}

std::uint16_t PcfBackend::glyph_index(char32_t cp) const noexcept {
    const auto it = cmap_.find(cp);
    return it != cmap_.end() ? it->second : 0;
}

std::uint16_t PcfBackend::advance_units(std::uint16_t glyph) const noexcept {
    if (glyph >= metrics_.size()) return 0;
    return static_cast<std::uint16_t>(std::max(0, static_cast<int>(metrics_[glyph].width)));
}

TtfMetrics PcfBackend::metrics(double pixel_size) const noexcept {
    if (!valid_ || !(pixel_size > 0.0) || units_per_em_ <= 0.0) return TtfMetrics{};
    const double s = pixel_size / units_per_em_;
    return TtfMetrics{ascent_ * s, descent_ * s, 0.0};
}

Result<TtfGlyph> PcfBackend::glyph(char32_t cp, double pixel_size) const noexcept {
    return glyph_id(glyph_index(cp), pixel_size);
}

Result<TtfGlyph> PcfBackend::glyph_id(std::uint16_t gid, double pixel_size) const noexcept {
    if (!valid_ || gid >= metrics_.size() || gid >= bitmaps_.size()) {
        return Unexpected<ErrorCode>(ErrorCode::OutOfRange);
    }
    const Metric& m = metrics_[gid];
    const BitmapInfo& info = bitmaps_[gid];
    TtfGlyph out;
    const double s = pixel_size / units_per_em_;
    out.advance_x = static_cast<double>(std::max(0, static_cast<int>(m.width))) * s;
    out.left = m.lsb;
    out.top = -m.ascent;
    const std::uint32_t width = static_cast<std::uint32_t>(std::max(0, static_cast<int>(m.width)));
    const std::uint32_t height = static_cast<std::uint32_t>(
        std::max(0, static_cast<int>(m.ascent) + static_cast<int>(m.descent)));
    if (width == 0 || height == 0 || info.length == 0) return out;
    const std::uint32_t pad_unit = glyph_pad_ == 0 ? 1u : (glyph_pad_ == 1 ? 2u : 4u);
    const std::uint64_t row_bytes = ((static_cast<std::uint64_t>(width) + 7) / 8 + pad_unit - 1) /
                                    pad_unit * pad_unit;
    if (row_bytes * height > info.length) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    const std::uint8_t* base = data_.data() + bitmap_data_off_ + info.offset;
    out.bitmap.resize(width, height, 4);
    for (std::uint32_t y = 0; y < height; ++y) {
        const std::uint8_t* row = base + y * row_bytes;
        for (std::uint32_t x = 0; x < width; ++x) {
            std::uint8_t bit = 0;
            if (msb_first_) {
                bit = (row[x / 8] >> (7 - (x % 8))) & 1u;
            } else {
                bit = (row[x / 8] >> (x % 8)) & 1u;
            }
            out.bitmap.set(x, y, 0, 255);
            out.bitmap.set(x, y, 1, 255);
            out.bitmap.set(x, y, 2, 255);
            out.bitmap.set(x, y, 3, bit ? 255 : 0);
        }
    }
    return out;
}

}  // namespace termchart::font::parse::detail
