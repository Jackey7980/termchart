// dfont_font.cpp —— Mac 资源叉容器解包（P4 批 5）
#include "src/font/parse/dfont_font.hpp"

#include <algorithm>
#include <utility>

namespace termchart::font::parse::detail {
namespace {

constexpr std::uint32_t kTypeSfnt = 0x73666E74u;  // 'sfnt'
constexpr std::uint32_t kTypeCff = 0x43464620u;   // 'CFF '

[[nodiscard]] std::uint16_t be16(const std::uint8_t* p) noexcept {
    return static_cast<std::uint16_t>((static_cast<std::uint16_t>(p[0]) << 8) |
                                      static_cast<std::uint16_t>(p[1]));
}

[[nodiscard]] std::uint32_t be32(const std::uint8_t* p) noexcept {
    return (static_cast<std::uint32_t>(p[0]) << 24) |
           (static_cast<std::uint32_t>(p[1]) << 16) |
           (static_cast<std::uint32_t>(p[2]) << 8) | static_cast<std::uint32_t>(p[3]);
}

// 资源叉布局（全部大端）：
//   文件头 16 字节：dataOffset / mapOffset / dataLength / mapLength
//   map 头 28 字节：16 字节头拷贝 + next(4) + fileRef(2) + attrs(2)
//                   + typeListOffset(2，相对 map 起点) + nameListOffset(2)
//   type list：numTypes-1(u16) + numTypes × { type(4), count-1(2), refListOffset(2，相对 type list 起点) }
//   ref list：每项 12 字节 { id(2), nameOffset(2), attr(1)+dataOffset(3), handle(4) }
//   资源数据：data 区起点 + dataOffset(24 位) 处先读 4 字节长度，随后是内容。
struct ResourceFork {
    const std::uint8_t* data = nullptr;
    std::size_t size = 0;
    std::uint32_t dataOffset = 0;
    std::uint32_t dataLength = 0;
    std::uint32_t mapOffset = 0;
    std::uint32_t mapLength = 0;
};

std::uint16_t map_be16(const ResourceFork& f, std::size_t rel) noexcept {
    return be16(f.data + f.mapOffset + rel);
}

std::uint32_t map_be32(const ResourceFork& f, std::size_t rel) noexcept {
    return be32(f.data + f.mapOffset + rel);
}

// 校验文件头字段并填充 ResourceFork；失败返回 false。
bool open_fork(const std::uint8_t* data, std::size_t size, ResourceFork& f) noexcept {
    if (data == nullptr || size < 32) {
        return false;
    }
    const std::uint32_t dataOffset = be32(data);
    const std::uint32_t mapOffset = be32(data + 4);
    const std::uint32_t dataLength = be32(data + 8);
    const std::uint32_t mapLength = be32(data + 12);
    // 头本身占 16 字节，数据/映射区不得与头重叠，且都必须完全落在文件内。
    if (dataOffset < 16 || mapOffset < 16 || mapLength < 28) {
        return false;
    }
    if (dataOffset > size || dataLength > size - dataOffset) {
        return false;
    }
    if (mapOffset > size || mapLength > size - mapOffset) {
        return false;
    }
    // dataLength 允许为 0（空数据区由后续资源读取判负）；映射区须覆盖 map 头。
    if (dataLength > 0 && dataOffset + dataLength > size) {
        return false;
    }
    f.data = data;
    f.size = size;
    f.dataOffset = dataOffset;
    f.dataLength = dataLength;
    f.mapOffset = mapOffset;
    f.mapLength = mapLength;
    return true;
}

struct TypeEntry {
    std::uint32_t type = 0;
    std::uint32_t count = 0;
    std::uint32_t refListRel = 0;
};

bool read_types(const ResourceFork& f, std::vector<TypeEntry>& out) noexcept {
    out.clear();
    const std::uint32_t typeListRel = map_be16(f, 24);
    if (typeListRel < 28 || typeListRel > f.mapLength || f.mapLength - typeListRel < 2) {
        return false;
    }
    const std::uint32_t numTypes = static_cast<std::uint32_t>(map_be16(f, typeListRel)) + 1u;
    if (numTypes > (f.mapLength - typeListRel - 2) / 8) {
        return false;
    }
    for (std::uint32_t i = 0; i < numTypes; ++i) {
        const std::size_t at = static_cast<std::size_t>(typeListRel) + 2 + static_cast<std::size_t>(i) * 8;
        TypeEntry e;
        e.type = map_be32(f, at);
        e.count = static_cast<std::uint32_t>(map_be16(f, at + 4)) + 1u;
        e.refListRel = map_be16(f, at + 6);
        if (e.refListRel > f.mapLength - typeListRel) {
            return false;
        }
        if (e.count > (f.mapLength - typeListRel - e.refListRel) / 12) {
            return false;
        }
        out.push_back(e);
    }
    return true;
}

}  // namespace

bool looks_like_dfont(const std::uint8_t* data, std::size_t size) noexcept {
    ResourceFork f;
    if (!open_fork(data, size, f)) {
        return false;
    }
    std::vector<TypeEntry> types;
    if (!read_types(f, types) || types.empty()) {
        return false;
    }
    bool has_font_type = false;
    for (const TypeEntry& t : types) {
        if (t.type == kTypeSfnt || t.type == kTypeCff) {
            has_font_type = true;
            break;
        }
    }
    return has_font_type;
}

Result<std::vector<std::uint8_t>> extract_dfont_font(const std::uint8_t* data, std::size_t size,
                                                     std::uint32_t face_index) noexcept {
    ResourceFork f;
    if (!open_fork(data, size, f)) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    std::vector<TypeEntry> types;
    if (!read_types(f, types)) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }

    struct Found {
        std::uint16_t id = 0;
        std::uint32_t type = 0;
        std::size_t order = 0;
        std::vector<std::uint8_t> bytes;
    };
    std::vector<Found> found;
    std::size_t order = 0;
    for (const TypeEntry& t : types) {
        if (t.type != kTypeSfnt && t.type != kTypeCff) {
            ++order;  // 非字体资源只推进排序次序之外不影响资源编号
            continue;
        }
        const std::uint32_t refBase = static_cast<std::uint32_t>(map_be16(f, 24)) + t.refListRel;
        for (std::uint32_t j = 0; j < t.count; ++j) {
            const std::size_t at = static_cast<std::size_t>(refBase) + static_cast<std::size_t>(j) * 12;
            const std::uint16_t id = map_be16(f, at);
            const std::uint32_t attrAndOff = map_be32(f, at + 4);
            const std::uint32_t resOff = attrAndOff & 0x00FFFFFFu;
            if (resOff > f.dataLength || f.dataLength - resOff < 4) {
                return Unexpected<ErrorCode>(ErrorCode::ParseError);
            }
            const std::size_t dataAt = static_cast<std::size_t>(f.dataOffset) + static_cast<std::size_t>(resOff);
            const std::uint32_t len = be32(f.data + dataAt);
            if (len > f.dataLength - resOff - 4) {
                return Unexpected<ErrorCode>(ErrorCode::ParseError);
            }
            Found item;
            item.id = id;
            item.type = t.type;
            item.order = order++;
            item.bytes.assign(f.data + dataAt + 4, f.data + dataAt + 4 + len);
            found.push_back(std::move(item));
        }
    }
    if (found.empty()) {
        return Unexpected<ErrorCode>(ErrorCode::Unsupported);
    }
    // 稳定编号：资源 id 升序；同 id 时 'sfnt' 排在 'CFF ' 前；再按出现顺序。
    std::stable_sort(found.begin(), found.end(), [](const Found& a, const Found& b) {
        if (a.id != b.id) return a.id < b.id;
        if (a.type != b.type) return a.type == kTypeSfnt;
        return a.order < b.order;
    });
    if (face_index >= found.size()) {
        return Unexpected<ErrorCode>(ErrorCode::OutOfRange);
    }
    return std::move(found[face_index].bytes);
}

}  // namespace termchart::font::parse::detail
