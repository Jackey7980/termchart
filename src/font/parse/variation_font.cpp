// variation_font.cpp —— fvar/avar/gvar/HVAR 解析与实例插值
#include "src/font/parse/variation_font.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <limits>
#include <utility>
#include <vector>

namespace termchart::font::parse::detail {
namespace {

constexpr std::uint32_t kFvar = 0x66766172u;   // fvar
constexpr std::uint32_t kAvar = 0x61766172u;   // avar
constexpr std::uint32_t kGvar = 0x67766172u;   // gvar
constexpr std::uint32_t kHvar = 0x48564152u;   // HVAR
constexpr std::size_t kMaxTuples = 4095;
constexpr std::size_t kMaxPoints = 1u << 20;

std::uint16_t rd16(const std::uint8_t* p) noexcept {
    return static_cast<std::uint16_t>((static_cast<std::uint16_t>(p[0]) << 8) | p[1]);
}

std::int16_t rd16s(const std::uint8_t* p) noexcept {
    return static_cast<std::int16_t>(rd16(p));
}

std::uint32_t rd32(const std::uint8_t* p) noexcept {
    return (static_cast<std::uint32_t>(p[0]) << 24) | (static_cast<std::uint32_t>(p[1]) << 16) |
           (static_cast<std::uint32_t>(p[2]) << 8) | static_cast<std::uint32_t>(p[3]);
}

std::int32_t rd32s(const std::uint8_t* p) noexcept { return static_cast<std::int32_t>(rd32(p)); }

double f2dot14(const std::uint8_t* p) noexcept {
    return static_cast<double>(rd16s(p)) / 16384.0;
}

double fixed32(const std::uint8_t* p) noexcept {
    return static_cast<double>(rd32s(p)) / 65536.0;
}

bool in_bounds(std::uint64_t offset, std::uint64_t count, std::size_t size) noexcept {
    return offset <= size && count <= size - offset;
}

double lerp(double a, double b, double t) noexcept { return a + (b - a) * t; }

// OpenType 标准三点 region scalar：单轴坐标 c 在 (start, peak, end) 上的权重。
double scalar_for_axis(double c, const std::array<double, 3>& axis) noexcept {
    const double start = axis[0];
    const double peak = axis[1];
    const double end = axis[2];
    if (start > peak || peak > end) {
        return 1.0;  // 非法 region 视为不约束（与 fonttools 一致）
    }
    if (peak == 0.0) {
        return 1.0;
    }
    if (c < start || c > end) {
        return 0.0;
    }
    if (c == peak) {
        return 1.0;
    }
    if (c < peak) {
        return peak == start ? 1.0 : (c - start) / (peak - start);
    }
    return end == peak ? 1.0 : (end - c) / (end - peak);
}

// 多轴 region scalar：各轴 scalar 连乘（coords[i] 对应第 i 轴）。
double scalar_for_axes(const std::vector<double>& coords,
                       const std::vector<std::array<double, 3>>& axes) noexcept {
    double scalar = 1.0;
    for (std::size_t a = 0; a < axes.size(); ++a) {
        const double c = a < coords.size() ? coords[a] : 0.0;
        scalar *= scalar_for_axis(c, axes[a]);
        if (scalar == 0.0) {
            break;
        }
    }
    return scalar;
}

}  // namespace

double region_scalar(const std::vector<double>& coords,
                     const std::array<double, 3>& axis) noexcept {
    if (coords.empty()) {
        return 1.0;
    }
    return scalar_for_axis(coords.front(), axis);
}

Result<ItemVariationStore> ItemVariationStore::parse(const std::uint8_t* p, std::size_t len,
                                                     std::size_t& consumed) noexcept {
    if (p == nullptr || len < 8 || rd16(p) != 1) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    const std::uint32_t region_off = rd32(p + 2);
    const std::uint16_t data_count = rd16(p + 6);
    if (!in_bounds(8, 4ULL * data_count, len)) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    ItemVariationStore store;
    std::size_t max_end = 8 + 4ULL * data_count;

    if (!in_bounds(region_off, 4, len)) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    const std::uint8_t* reg = p + region_off;
    const std::uint16_t axis_count = rd16(reg);
    const std::uint16_t region_count = rd16(reg + 2);
    if (region_count >= 32768 || !in_bounds(region_off, 4ULL + 6ULL * region_count * axis_count, len)) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    store.regions_.reserve(region_count);
    for (std::uint32_t i = 0; i < region_count; ++i) {
        Region region;
        region.axes.resize(axis_count);
        for (std::uint32_t a = 0; a < axis_count; ++a) {
            const std::uint8_t* e = reg + 4 + 6 * (i * axis_count + a);
            region.axes[a] = {f2dot14(e), f2dot14(e + 2), f2dot14(e + 4)};
            const auto [s, pk, en] = region.axes[a];
            if (s > pk || pk > en) {
                return Unexpected<ErrorCode>(ErrorCode::ParseError);
            }
            if (pk == 0.0 && (s > 0.0 || en < 0.0)) {
                return Unexpected<ErrorCode>(ErrorCode::ParseError);
            }
            if (s < -1.0 || s > 1.0 || pk < -1.0 || pk > 1.0 || en < -1.0 || en > 1.0) {
                return Unexpected<ErrorCode>(ErrorCode::ParseError);
            }
        }
        store.regions_.push_back(std::move(region));
    }
    max_end = std::max<std::size_t>(max_end, region_off + 4 + 6ULL * region_count * axis_count);

    for (std::uint32_t i = 0; i < data_count; ++i) {
        const std::uint32_t off = rd32(p + 8 + 4 * i);
        Data data;
        if (off == 0) {
            store.data_.push_back(std::move(data));
            continue;
        }
        if (!in_bounds(off, 6, len)) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        const std::uint8_t* d = p + off;
        data.item_count = rd16(d);
        const std::uint16_t word_flags = rd16(d + 2);
        data.word_count = word_flags & 0x7FFFu;
        data.long_words = (word_flags & 0x8000u) != 0;
        const std::uint16_t region_index_count = rd16(d + 4);
        if (data.word_count > region_index_count) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        if (!in_bounds(off, 6ULL + 2ULL * region_index_count, len)) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        data.region_indexes.reserve(region_index_count);
        for (std::uint32_t r = 0; r < region_index_count; ++r) {
            const std::uint16_t ri = rd16(d + 6 + 2 * r);
            if (ri >= store.regions_.size()) {
                return Unexpected<ErrorCode>(ErrorCode::ParseError);
            }
            data.region_indexes.push_back(ri);
        }
        const std::size_t row_bytes = data.long_words
                                          ? 2ULL * (region_index_count + data.word_count)
                                          : static_cast<std::size_t>(region_index_count) + data.word_count;
        const std::size_t rows_off = off + 6 + 2ULL * region_index_count;
        if (!in_bounds(rows_off, static_cast<std::uint64_t>(row_bytes) * data.item_count, len)) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        data.deltas.resize(data.item_count);
        for (std::uint32_t item = 0; item < data.item_count; ++item) {
            const std::uint8_t* row = p + rows_off + static_cast<std::size_t>(item) * row_bytes;
            auto& deltas = data.deltas[item];
            deltas.resize(region_index_count);
            std::size_t at = 0;
            for (std::uint32_t r = 0; r < region_index_count; ++r) {
                if (r < data.word_count) {
                    deltas[r] = data.long_words ? static_cast<double>(rd32s(row + at))
                                                : static_cast<double>(rd16s(row + at));
                    at += data.long_words ? 4 : 2;
                } else {
                    deltas[r] = data.long_words ? static_cast<double>(rd16s(row + at))
                                                : static_cast<double>(static_cast<std::int8_t>(row[at]));
                    at += data.long_words ? 2 : 1;
                }
            }
        }
        store.data_.push_back(std::move(data));
        max_end = std::max<std::size_t>(max_end, rows_off + static_cast<std::size_t>(row_bytes) * data.item_count);
    }
    consumed = max_end;
    return store;
}

bool ItemVariationStore::accumulate(std::uint32_t outer, std::uint32_t inner,
                                    const std::vector<double>& coords, double& value) const noexcept {
    value = 0.0;
    if (outer >= data_.size()) {
        return false;
    }
    const Data& data = data_[outer];
    if (inner >= data.item_count) {
        return false;
    }
    for (std::size_t r = 0; r < data.region_indexes.size(); ++r) {
        const std::uint32_t ri = data.region_indexes[r];
        if (ri >= regions_.size()) {
            return false;
        }
        const double scalar = scalar_for_axes(coords, regions_[ri].axes);
        value += scalar * data.deltas[inner][r];
    }
    return true;
}

namespace {

bool parse_delta_map(const std::uint8_t* p, std::size_t len,
                     std::vector<std::uint32_t>& out) noexcept {
    if (len < 4 || (p[0] != 0 && p[0] != 1)) {
        return false;
    }
    const std::uint8_t entry_format = p[1];
    if ((entry_format & 0xC0u) != 0) {
        return false;
    }
    const std::uint32_t inner_bits = (entry_format & 0x0Fu) + 1;
    const std::uint32_t entry_size = ((entry_format & 0x30u) >> 4) + 1;
    const std::size_t count_offset = p[0] == 0 ? 2 : 2;
    const std::uint32_t count = p[0] == 0 ? rd16(p + count_offset) : rd32(p + count_offset);
    const std::size_t data_offset = p[0] == 0 ? 4 : 6;
    if (!in_bounds(data_offset, static_cast<std::uint64_t>(entry_size) * count, len)) {
        return false;
    }
    out.clear();
    out.reserve(count);
    for (std::uint32_t i = 0; i < count; ++i) {
        std::uint32_t entry = 0;
        for (std::uint32_t b = 0; b < entry_size; ++b) {
            entry = (entry << 8) | p[data_offset + static_cast<std::size_t>(i) * entry_size + b];
        }
        const std::uint32_t inner_mask = (1u << inner_bits) - 1u;
        out.push_back(((entry >> inner_bits) << 16) | (entry & inner_mask));
    }
    return true;
}

bool parse_coord_tuple(const std::uint8_t* p, std::size_t len, std::size_t& at,
                       std::uint16_t axis_count, std::vector<double>& out) noexcept {
    const std::size_t bytes = 2ULL * axis_count;
    if (!in_bounds(at, bytes, len)) {
        return false;
    }
    out.clear();
    out.reserve(axis_count);
    for (std::uint32_t a = 0; a < axis_count; ++a) {
        out.push_back(f2dot14(p + at + 2 * a));
    }
    at += bytes;
    return true;
}

bool parse_point_numbers(const std::uint8_t* p, std::size_t len, std::size_t& at,
                         std::vector<std::uint16_t>& out, bool& all_points) noexcept {
    if (at >= len) {
        return false;
    }
    const std::uint8_t first = p[at++];
    if (first == 0) {
        all_points = true;
        out.clear();
        return true;
    }
    std::uint32_t count = 0;
    if ((first & 0x80u) != 0) {
        if (at >= len) {
            return false;
        }
        count = (static_cast<std::uint32_t>(first & 0x7Fu) << 8) | p[at++];
    } else {
        count = first;
    }
    if (count == 0 || count > kMaxPoints) {
        return false;
    }
    out.clear();
    out.reserve(count);
    std::uint32_t last = 0;
    for (std::uint32_t i = 0; i < count;) {
        if (at >= len) {
            return false;
        }
        const std::uint8_t ctrl = p[at++];
        const std::uint32_t run_count = (ctrl & 0x7Fu) + 1;
        const bool words = (ctrl & 0x80u) != 0;
        if (run_count > count - i || !in_bounds(at, static_cast<std::uint64_t>(run_count) * (words ? 2 : 1), len)) {
            return false;
        }
        for (std::uint32_t k = 0; k < run_count; ++k) {
            const std::uint32_t delta = words ? rd16(p + at + 2 * k) : p[at + k];
            last += delta;
            if (last > 0xFFFFu) {
                return false;
            }
            out.push_back(static_cast<std::uint16_t>(last));
        }
        at += run_count * (words ? 2 : 1);
        i += run_count;
    }
    return true;
}

bool parse_packed_deltas(const std::uint8_t* p, std::size_t len, std::size_t& at,
                         std::size_t count, std::vector<double>& out) noexcept {
    out.clear();
    out.reserve(count);
    while (out.size() < count) {
        if (at >= len) {
            return false;
        }
        const std::uint8_t ctrl = p[at++];
        const std::size_t run_count = (ctrl & 0x3Fu) + 1;
        if (run_count > count - out.size()) {
            return false;
        }
        const bool zero = (ctrl & 0x80u) != 0;
        const bool words = (ctrl & 0x40u) != 0;
        if (!zero) {
            if (!in_bounds(at, static_cast<std::uint64_t>(run_count) * (words ? 2 : 1), len)) {
                return false;
            }
            for (std::size_t k = 0; k < run_count; ++k) {
                out.push_back(words ? static_cast<double>(rd16s(p + at + 2 * k))
                                    : static_cast<double>(static_cast<std::int8_t>(p[at + k])));
            }
            at += run_count * (words ? 2 : 1);
        } else {
            out.insert(out.end(), run_count, 0.0);
        }
    }
    return true;
}

}  // namespace

bool ItemVariationStore::scalars(std::uint32_t outer, const std::vector<double>& coords,
                                 std::vector<double>& out) const noexcept {
    out.clear();
    if (outer >= data_.size()) {
        return false;
    }
    for (std::uint16_t ri : data_[outer].region_indexes) {
        if (ri >= regions_.size()) {
            return false;
        }
        out.push_back(scalar_for_axes(coords, regions_[ri].axes));
    }
    return true;
}

Result<VariationStore> VariationStore::load(const SfntReader& reader,
                                            const LoadOptions& options) noexcept {
    VariationStore store;
    if (!reader.has(kFvar)) {
        return store;
    }
    const SfntTable fvar = reader.table(kFvar);
    if (!in_bounds(0, 16, fvar.length) || rd16(fvar.data) != 1) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    const std::uint16_t axes_offset = rd16(fvar.data + 4);
    const std::uint16_t axis_count = rd16(fvar.data + 8);
    const std::uint16_t axis_size = rd16(fvar.data + 10);
    const std::uint16_t instance_count = rd16(fvar.data + 12);
    const std::uint16_t instance_size = rd16(fvar.data + 14);
    if (axis_count == 0 || axis_size < 20 || !in_bounds(axes_offset, static_cast<std::uint64_t>(axis_size) * axis_count, fvar.length)) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    if (instance_size != 0 && !in_bounds(axes_offset, static_cast<std::uint64_t>(axis_size) * axis_count +
                                                    static_cast<std::uint64_t>(instance_size) * instance_count,
                                         fvar.length)) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    for (std::uint32_t a = 0; a < axis_count; ++a) {
        const std::uint8_t* e = fvar.data + axes_offset + static_cast<std::size_t>(a) * axis_size;
        VarAxis axis{rd32(e), fixed32(e + 4), fixed32(e + 8), fixed32(e + 12), rd16(e + 16)};
        if (!(axis.minimum <= axis.default_value && axis.default_value <= axis.maximum)) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        store.axes_.push_back(axis);
    }
    store.coords_.assign(axis_count, 0.0);
    for (const auto& [tag, user] : options.variations) {
        bool found = false;
        for (std::size_t a = 0; a < store.axes_.size(); ++a) {
            if (store.axes_[a].tag != tag) {
                continue;
            }
            const VarAxis& axis = store.axes_[a];
            double value = std::clamp(user, axis.minimum, axis.maximum);
            double normalized = value == axis.default_value
                                    ? 0.0
                                    : (value < axis.default_value
                                           ? (value - axis.default_value) / (axis.default_value - axis.minimum)
                                           : (value - axis.maximum) / (axis.maximum - axis.default_value) + 1.0);
            store.coords_[a] = std::clamp(normalized, -1.0, 1.0);
            found = true;
            break;
        }
        if (!found) {
            return Unexpected<ErrorCode>(ErrorCode::InvalidArgument);
        }
    }
    if (reader.has(kAvar)) {
        const SfntTable avar = reader.table(kAvar);
        if (!in_bounds(0, 8, avar.length) || rd16(avar.data) != 1) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        // avar 1.0：major/minor/reserved/axisCount 共 8 字节，随后直接是
        // axisSegmentMaps[axisCount]，没有偏移表；每个 map 为 count + 交错
        // 的 (fromCoordinate,toCoordinate) F2Dot14 对。
        const std::uint16_t avar_axis_count = rd16(avar.data + 6);
        if (avar_axis_count != axis_count) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        std::size_t avar_at = 8;
        for (std::uint32_t a = 0; a < avar_axis_count; ++a) {
            if (!in_bounds(avar_at, 2, avar.length)) {
                return Unexpected<ErrorCode>(ErrorCode::ParseError);
            }
            const std::uint16_t count = rd16(avar.data + avar_at);
            if (count == 0 || !in_bounds(avar_at, 2ULL + 4ULL * count, avar.length)) {
                return Unexpected<ErrorCode>(ErrorCode::ParseError);
            }
            const std::uint8_t* maps = avar.data + avar_at + 2;
            if (f2dot14(maps) != -1.0 || f2dot14(maps + 4ULL * (count - 1)) != 1.0) {
                return Unexpected<ErrorCode>(ErrorCode::ParseError);
            }
            const double c = store.coords_[a];
            double mapped = c;
            for (std::uint32_t k = 0; k + 1 < count; ++k) {
                const double from0 = f2dot14(maps + 4ULL * k);
                const double from1 = f2dot14(maps + 4ULL * (k + 1));
                if (c < from0 || c > from1) {
                    continue;
                }
                const double to0 = f2dot14(maps + 4ULL * k + 2);
                const double to1 = f2dot14(maps + 4ULL * (k + 1) + 2);
                mapped = from1 == from0 ? to1 : lerp(to0, to1, (c - from0) / (from1 - from0));
                break;
            }
            store.coords_[a] = std::clamp(mapped, -1.0, 1.0);
            avar_at += 2ULL + 4ULL * count;
        }
    }
    if (reader.has(kHvar)) {
        const SfntTable hvar = reader.table(kHvar);
        if (!in_bounds(0, 12, hvar.length)) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        const std::uint32_t store_off = rd32(hvar.data + 4);
        const std::uint32_t map_off = rd32(hvar.data + 8);
        if (!in_bounds(store_off, 8, hvar.length)) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        std::size_t consumed = 0;
        auto parsed = ItemVariationStore::parse(hvar.data + store_off, hvar.length - store_off, consumed);
        if (!parsed) {
            return Unexpected<ErrorCode>(parsed.error());
        }
        store.hvar_store_ = std::move(*parsed);
        if (map_off != 0) {
            if (!in_bounds(map_off, 4, hvar.length) ||
                !parse_delta_map(hvar.data + map_off, hvar.length - map_off, store.hvar_map_)) {
                return Unexpected<ErrorCode>(ErrorCode::ParseError);
            }
            store.hvar_map_valid_ = true;
        }
    }
    if (reader.has(kGvar)) {
        const SfntTable gvar = reader.table(kGvar);
        if (!in_bounds(0, 20, gvar.length) || rd16(gvar.data) != 1) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        const std::uint16_t gvar_axes = rd16(gvar.data + 4);
        if (gvar_axes != axis_count) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        const std::uint16_t shared_count = rd16(gvar.data + 6);
        const std::uint32_t shared_off = rd32(gvar.data + 8);
        const std::uint16_t glyph_count = rd16(gvar.data + 12);
        const std::uint16_t flags = rd16(gvar.data + 14);
        const std::uint32_t array_off = rd32(gvar.data + 16);
        if ((flags & ~1u) != 0 || glyph_count != reader.glyph_count()) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        const bool long_offsets = (flags & 1u) != 0;
        const std::size_t offset_bytes = long_offsets ? 4 : 2;
        if (!in_bounds(20, static_cast<std::uint64_t>(offset_bytes) * (glyph_count + 1), gvar.length) ||
            !in_bounds(shared_off, static_cast<std::uint64_t>(shared_count) * 2 * axis_count, gvar.length) ||
            !in_bounds(array_off, 1, gvar.length)) {
            return Unexpected<ErrorCode>(ErrorCode::ParseError);
        }
        std::vector<std::vector<double>> shared;
        std::size_t at = shared_off;
        for (std::uint32_t i = 0; i < shared_count; ++i) {
            std::vector<double> t;
            if (!parse_coord_tuple(gvar.data, gvar.length, at, axis_count, t)) {
                return Unexpected<ErrorCode>(ErrorCode::ParseError);
            }
            shared.push_back(std::move(t));
        }
        auto read_offset = [&](std::uint32_t i) -> std::uint32_t {
            const std::uint8_t* e = gvar.data + 20 + static_cast<std::size_t>(i) * offset_bytes;
            const std::uint32_t v = long_offsets ? rd32(e) : rd16(e);
            return long_offsets ? v : v * 2;
        };
        for (std::uint32_t g = 0; g < glyph_count; ++g) {
            const std::uint32_t start = read_offset(g);
            const std::uint32_t end = read_offset(g + 1);
            if (end < start || !in_bounds(array_off, static_cast<std::uint64_t>(end), gvar.length)) {
                return Unexpected<ErrorCode>(ErrorCode::ParseError);
            }
            GlyphData glyph;
            if (start == end) {
                store.glyphs_.push_back(std::move(glyph));
                continue;
            }
            const std::size_t base = array_off + start;
            const std::size_t size = end - start;
            if (size < 4) {
                return Unexpected<ErrorCode>(ErrorCode::ParseError);
            }
            const std::uint16_t packed = rd16(gvar.data + base);
            const bool shared_points = (packed & 0x8000u) != 0;
            if ((packed & 0x7000u) != 0) {
                return Unexpected<ErrorCode>(ErrorCode::ParseError);
            }
            const std::uint16_t tuple_count = packed & 0x0FFFu;
            const std::uint16_t data_offset = rd16(gvar.data + base + 2);
            if (tuple_count == 0 || data_offset > size) {
                return Unexpected<ErrorCode>(ErrorCode::ParseError);
            }
            std::vector<std::uint16_t> shared_points_numbers;
            bool shared_all = false;
            std::size_t serial_at = base + data_offset;
            if (shared_points) {
                if (!parse_point_numbers(gvar.data, gvar.length, serial_at, shared_points_numbers,
                                         shared_all)) {
                    return Unexpected<ErrorCode>(ErrorCode::ParseError);
                }
            }
            std::size_t header_at = base + 4;
            for (std::uint32_t t = 0; t < tuple_count; ++t) {
                if (!in_bounds(header_at, 4, base + size)) {
                    return Unexpected<ErrorCode>(ErrorCode::ParseError);
                }
                const std::uint16_t data_size = rd16(gvar.data + header_at);
                const std::uint16_t tuple_index = rd16(gvar.data + header_at + 2);
                const bool embedded_peak = (tuple_index & 0x8000u) != 0;
                const bool intermediate = (tuple_index & 0x4000u) != 0;
                const bool private_points = (tuple_index & 0x2000u) != 0;
                if ((tuple_index & 0x1000u) != 0 ||
                    !in_bounds(header_at, static_cast<std::uint64_t>(data_size) + 4, base + size)) {
                    return Unexpected<ErrorCode>(ErrorCode::ParseError);
                }
                std::size_t h = header_at + 4;
                Tuple tuple;
                tuple.intermediate = intermediate;
                tuple.private_points = private_points;
                if (embedded_peak && !parse_coord_tuple(gvar.data, gvar.length, h, axis_count, tuple.peak)) {
                    return Unexpected<ErrorCode>(ErrorCode::ParseError);
                }
                if (intermediate) {
                    if (!parse_coord_tuple(gvar.data, gvar.length, h, axis_count, tuple.start) ||
                        !parse_coord_tuple(gvar.data, gvar.length, h, axis_count, tuple.end)) {
                        return Unexpected<ErrorCode>(ErrorCode::ParseError);
                    }
                }
                if (!embedded_peak) {
                    const std::uint16_t index = tuple_index & 0x0FFFu;
                    if (index >= shared.size()) {
                        return Unexpected<ErrorCode>(ErrorCode::ParseError);
                    }
                    tuple.peak = shared[index];
                }
                if (intermediate) {
                    if (tuple.start.size() != axis_count || tuple.end.size() != axis_count) {
                        return Unexpected<ErrorCode>(ErrorCode::ParseError);
                    }
                }
                // 每个 tuple 的 serialized data 从 shared point numbers 之后开始，
                // 并按 data_size 顺序排列；之前错误地让所有 tuple 都从同一偏移开始。
                std::size_t tuple_at = serial_at;
                if (tuple_at > base + size || data_size > base + size - tuple_at) {
                    return Unexpected<ErrorCode>(ErrorCode::ParseError);
                }
                std::size_t cursor = tuple_at;  // 解析游标；tuple_at 必须保持为本 tuple 数据起点
                std::vector<std::uint16_t> points;
                bool all = false;
                if (private_points) {
                    if (!parse_point_numbers(gvar.data, gvar.length, cursor, points, all)) {
                        return Unexpected<ErrorCode>(ErrorCode::ParseError);
                    }
                } else {
                    points = shared_points_numbers;
                    all = shared_all;
                }
                tuple.all_points = all;
                tuple.point_numbers = std::move(points);
                if (!tuple.all_points) {
                    if (tuple.point_numbers.size() * 2 > kMaxPoints) {
                        return Unexpected<ErrorCode>(ErrorCode::ParseError);
                    }
                    if (!parse_packed_deltas(gvar.data, gvar.length, cursor,
                                             tuple.point_numbers.size() * 2, tuple.deltas)) {
                        return Unexpected<ErrorCode>(ErrorCode::ParseError);
                    }
                } else {
                    // all_points 的 delta 数量依赖调用方点数，保留原始字节供 apply 解析。
                    // 私有 point numbers 时 cursor 已经越过 `0` 标记，delta 从 cursor 开始；
                    // 共享 point numbers 时从 tuple_at 开始。此前一律取 tuple_at 会把标记字节
                    // 当成 delta 控制字节，导致 packed delta 解析错位。
                    const std::size_t tuple_end = tuple_at + data_size;
                    if (tuple_end > base + size || cursor > tuple_end) {
                        return Unexpected<ErrorCode>(ErrorCode::ParseError);
                    }
                    tuple.raw_deltas.assign(gvar.data + cursor, gvar.data + tuple_end);
                }
                serial_at = tuple_at + data_size;
                tuple.scalar = 1.0;
                for (std::size_t a = 0; a < axis_count && a < tuple.peak.size(); ++a) {
                    std::array<double, 3> axis{};
                    if (intermediate && a < tuple.start.size() && a < tuple.end.size()) {
                        axis = {tuple.start[a], tuple.peak[a], tuple.end[a]};
                    } else {
                        const double peak = tuple.peak[a];
                        if (peak == 0.0) {
                            axis = {-1.0, 0.0, 1.0};
                        } else if (peak < 0.0) {
                            axis = {peak, peak, 0.0};
                        } else {
                            axis = {0.0, peak, peak};
                        }
                    }
                    const double coord = a < store.coords_.size() ? store.coords_[a] : 0.0;
                    tuple.scalar *= region_scalar(std::vector<double>{coord}, axis);
                    if (tuple.scalar == 0.0) {
                        break;
                    }
                }
                glyph.tuples.push_back(std::move(tuple));
                header_at += 4 + (embedded_peak ? 2ULL * axis_count : 0) +
                             (intermediate ? 4ULL * axis_count : 0);
            }
            store.glyphs_.push_back(std::move(glyph));
        }
    }
    return store;
}

double VariationStore::advance_delta(std::uint16_t glyph) const noexcept {
    if (!variable() || hvar_store_.empty()) {
        return 0.0;
    }
    std::uint32_t outer = 0;
    std::uint32_t inner = glyph;
    if (hvar_map_valid_ && glyph < hvar_map_.size()) {
        outer = hvar_map_[glyph] >> 16;
        inner = hvar_map_[glyph] & 0xFFFFu;
    }
    double delta = 0.0;
    return hvar_store_.accumulate(outer, inner, coords_, delta) ? delta : 0.0;
}

double VariationStore::gvar_advance_delta(std::uint16_t glyph,
                                          std::size_t point_count) const noexcept {
    if (!variable() || glyphs_.empty() || glyph >= glyphs_.size()) {
        return 0.0;
    }
    const GlyphData& data = glyphs_[glyph];
    double advance = 0.0;
    for (const Tuple& tuple : data.tuples) {
        if (tuple.scalar == 0.0) {
            continue;
        }
        // 4 个 phantom points 追加在真实点之后：pp0=lsb, pp1=lsb+advanceWidth。
        // 步进宽增量 = dx(pp1) - dx(pp0)。
        double dx0 = 0.0;
        double dx1 = 0.0;
        const std::size_t i0 = point_count;
        const std::size_t i1 = point_count + 1;
        if (tuple.all_points) {
            const std::size_t count = point_count + 4;
            std::vector<double> deltas;
            std::size_t at = 0;
            if (!parse_packed_deltas(tuple.raw_deltas.data(), tuple.raw_deltas.size(), at,
                                     count * 2, deltas)) {
                return advance;
            }
            if (i0 < count) {
                dx0 = deltas[i0];
            }
            if (i1 < count) {
                dx1 = deltas[i1];
            }
        } else {
            for (std::size_t i = 0; i < tuple.point_numbers.size(); ++i) {
                const std::uint16_t pn = tuple.point_numbers[i];
                if (pn == i0) {
                    dx0 += tuple.deltas[i];
                } else if (pn == i1) {
                    dx1 += tuple.deltas[i];
                }
            }
        }
        advance += tuple.scalar * (dx1 - dx0);
    }
    return advance;
}

bool VariationStore::apply_gvar(std::uint16_t glyph, std::vector<VarPoint>& points,
                                const std::vector<std::size_t>& contour_ends) const noexcept {
    if (points.empty()) {
        return false;
    }
    return apply_gvar_ex(glyph, points, contour_ends, nullptr, true);
}

bool VariationStore::apply_gvar_ex(std::uint16_t glyph, std::vector<VarPoint>& points,
                                   const std::vector<std::size_t>& contour_ends,
                                   std::array<VarPoint, 4>* phantom,
                                   bool apply_iup) const noexcept {
    if (!variable()) {
        return false;
    }
    // 只有 fvar/avar、没有 gvar 的字体：所有字形视为无变化。
    if (glyphs_.empty()) {
        return true;
    }
    if (glyph >= glyphs_.size()) {
        return false;
    }
    const GlyphData& data = glyphs_[glyph];
    // 无 gvar 数据的字形在可变字体中合法（保持默认轮廓）。
    if (data.tuples.empty()) {
        return true;
    }
    for (const Tuple& tuple : data.tuples) {
        if (tuple.scalar == 0.0) {
            continue;
        }
        std::vector<std::uint16_t> numbers = tuple.point_numbers;
        std::vector<double> deltas = tuple.deltas;
        const std::size_t phantom_extra = phantom != nullptr ? 4 : 0;
        if (tuple.all_points) {
            const std::size_t count = points.size() + 4;  // 含 4 个 phantom points
            numbers.clear();
            numbers.reserve(count);
            for (std::size_t i = 0; i < count; ++i) {
                numbers.push_back(static_cast<std::uint16_t>(i));
            }
            std::size_t at = 0;
            if (!parse_packed_deltas(tuple.raw_deltas.data(), tuple.raw_deltas.size(), at,
                                     count * 2, deltas)) {
                return false;
            }
        }
        if (numbers.size() * 2 != deltas.size()) {
            return false;
        }
        std::vector<double> dx(points.size(), 0.0);
        std::vector<double> dy(points.size(), 0.0);
        std::vector<bool> referenced(points.size(), false);
        double phantom_dx[4] = {0.0, 0.0, 0.0, 0.0};
        double phantom_dy[4] = {0.0, 0.0, 0.0, 0.0};
        for (std::size_t i = 0; i < numbers.size(); ++i) {
            const std::uint16_t pn = numbers[i];
            if (pn < points.size()) {
                dx[pn] += deltas[i];
                dy[pn] += deltas[numbers.size() + i];
                referenced[pn] = true;
            } else if (phantom_extra != 0 && pn >= points.size() && pn < points.size() + 4) {
                const std::size_t pi = pn - points.size();
                phantom_dx[pi] += deltas[i];
                phantom_dy[pi] += deltas[numbers.size() + i];
            }
        }
        if (apply_iup && !contour_ends.empty()) {
            std::size_t contour_start = 0;
            for (std::size_t end : contour_ends) {
                if (end >= points.size() || end < contour_start) {
                    return false;
                }
                const bool any = std::any_of(
                    referenced.begin() + static_cast<std::ptrdiff_t>(contour_start),
                    referenced.begin() + static_cast<std::ptrdiff_t>(end + 1),
                    [](bool v) { return v; });
                if (any) {
                    for (std::size_t i = contour_start; i <= end; ++i) {
                        if (referenced[i]) {
                            continue;
                        }
                        std::size_t prev = end;
                        std::size_t next = contour_start;
                        for (std::size_t k = i; k > contour_start; --k) {
                            if (referenced[k - 1]) {
                                prev = k - 1;
                                break;
                            }
                        }
                        for (std::size_t k = i; k < end; ++k) {
                            if (referenced[k + 1]) {
                                next = k + 1;
                                break;
                            }
                        }
                        if (!referenced[prev] || !referenced[next]) {
                            prev = next = std::min(prev, next);
                        }
                        for (int axis = 0; axis < 2; ++axis) {
                            const double pc = axis == 0 ? points[prev].x : points[prev].y;
                            const double nc = axis == 0 ? points[next].x : points[next].y;
                            const double tc = axis == 0 ? points[i].x : points[i].y;
                            double& out = axis == 0 ? dx[i] : dy[i];
                            const double pd = axis == 0 ? dx[prev] : dy[prev];
                            const double nd = axis == 0 ? dx[next] : dy[next];
                            if (pc == nc) {
                                out = pd == nd ? pd : 0.0;
                            } else if (tc <= std::min(pc, nc)) {
                                out = pc < nc ? pd : nd;
                            } else if (tc >= std::max(pc, nc)) {
                                out = pc > nc ? pd : nd;
                            } else {
                                out = lerp(pd, nd, (tc - pc) / (nc - pc));
                            }
                        }
                    }
                }
                contour_start = end + 1;
            }
        }
        for (std::size_t i = 0; i < points.size(); ++i) {
            points[i].x += tuple.scalar * dx[i];
            points[i].y += tuple.scalar * dy[i];
        }
        if (phantom != nullptr) {
            for (std::size_t pi = 0; pi < 4; ++pi) {
                (*phantom)[pi].x += tuple.scalar * phantom_dx[pi];
                (*phantom)[pi].y += tuple.scalar * phantom_dy[pi];
            }
        }
    }
    return true;
}

}  // namespace termchart::font::parse::detail
