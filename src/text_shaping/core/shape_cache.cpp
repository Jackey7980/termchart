// shape_cache.cpp —— LRU 字形缓存
#include "termchart/text_shaping/core/shape_cache.hpp"

#include <algorithm>
#include <utility>

namespace termchart::text_shaping {
namespace {

void append_u32(std::string& out, std::uint32_t value) {
    out.push_back(static_cast<char>(value & 0xFFu));
    out.push_back(static_cast<char>((value >> 8) & 0xFFu));
    out.push_back(static_cast<char>((value >> 16) & 0xFFu));
    out.push_back(static_cast<char>((value >> 24) & 0xFFu));
}

void append_u64(std::string& out, std::uint64_t value) {
    append_u32(out, static_cast<std::uint32_t>(value & 0xFFFFFFFFull));
    append_u32(out, static_cast<std::uint32_t>(value >> 32));
}

}  // namespace

ShapeCache::ShapeCache(std::size_t capacity) : capacity_(std::max<std::size_t>(capacity, 1)) {}

ShapeCache::~ShapeCache() = default;

std::string ShapeCache::make_key(const ShapeInput& input) {
    std::string key;
    key.reserve(24 + input.text.size() * 4);
    append_u64(key, input.fonts != nullptr ? input.fonts->fingerprint() : 0ull);
    key.push_back(static_cast<char>(input.script));
    key.push_back(static_cast<char>(input.direction));
    append_u32(key, input.features);
    for (const char32_t cp : input.text) {
        append_u32(key, static_cast<std::uint32_t>(cp));
    }
    // cluster 覆盖会改变输出里的 glyph.cluster，必须进键，否则两种不同映射会
    // 互相命中到对方的 cluster（字形序列一样、下标错位，是静默错位的那种 bug）。
    if (!input.clusters.empty()) {
        append_u32(key, static_cast<std::uint32_t>(input.clusters.size()));
        for (const std::uint32_t cluster : input.clusters) {
            append_u32(key, cluster);
        }
    }
    return key;
}

void ShapeCache::touch(std::list<std::string>::iterator it) {
    if (it != lru_.begin()) {
        lru_.splice(lru_.begin(), lru_, it);
    }
}

const CachedShape* ShapeCache::find(const ShapeInput& input) {
    if (input.text.empty()) {
        // 空输入不该进缓存：键完全相同，命中一次就永远命中，纯噪声。
        ++misses_;
        return nullptr;
    }
    const std::string key = make_key(input);
    const auto it = entries_.find(key);
    if (it == entries_.end()) {
        ++misses_;
        return nullptr;
    }
    ++hits_;
    touch(it->second.lru_position);
    return &it->second.value;
}

void ShapeCache::store(const ShapeInput& input, CachedShape value) {
    if (input.text.empty()) {
        return;
    }
    std::string key = make_key(input);
    if (const auto it = entries_.find(key); it != entries_.end()) {
        it->second.value = std::move(value);
        touch(it->second.lru_position);
        return;
    }
    lru_.push_front(key);
    entries_.emplace(std::move(key), Entry{std::move(value), lru_.begin()});

    while (entries_.size() > capacity_ && !lru_.empty()) {
        const auto victim = std::prev(lru_.end());
        entries_.erase(*victim);
        lru_.erase(victim);
    }
}

void ShapeCache::set_capacity(std::size_t capacity) {
    capacity_ = std::max<std::size_t>(capacity, 1);
    while (entries_.size() > capacity_ && !lru_.empty()) {
        const auto victim = std::prev(lru_.end());
        entries_.erase(*victim);
        lru_.erase(victim);
    }
}

std::size_t ShapeCache::size() const noexcept { return entries_.size(); }

std::size_t ShapeCache::capacity() const noexcept { return capacity_; }

std::uint64_t ShapeCache::hits() const noexcept { return hits_; }

std::uint64_t ShapeCache::misses() const noexcept { return misses_; }

void ShapeCache::purge_font(std::uint64_t font_identity) noexcept {
    for (auto it = entries_.begin(); it != entries_.end();) {
        const auto& glyphs = it->second.value.glyphs;
        const bool uses_font =
            std::any_of(glyphs.begin(), glyphs.end(), [font_identity](const GlyphInfo& g) {
                return g.font == font_identity;
            });
        if (!uses_font) {
            ++it;
            continue;
        }
        lru_.erase(it->second.lru_position);
        it = entries_.erase(it);
    }
}

void ShapeCache::clear() noexcept {
    entries_.clear();
    lru_.clear();
    hits_ = 0;
    misses_ = 0;
}

}  // namespace termchart::text_shaping
