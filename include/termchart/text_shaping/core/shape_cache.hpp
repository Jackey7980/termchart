// shape_cache.hpp —— 字形序列缓存（LRU）
//
// 缓存键 = 字体链指纹 + 脚本 + 方向 + 特性位 + 码点序列。
//
// **为什么键里必须有字体指纹**：文档要求"字体释放时缓存自动失效"。靠"字体
// 释放时通知缓存"是易错的（谁负责通知？释放顺序？）；把 identity 编进键，
// 字体换了键就变了，旧条目再也命中不到，最终被 LRU 挤出——失效是**结构性的**，
// 不依赖任何一方记得清理。purge_font 只是加速收敛，不是正确性前提。
//
// 值类型用 std::vector 而不是 pmr 容器：缓存是长生命周期对象，不该被某一帧的
// arena 绑定；命中时再按调用方 resource 拷出。
#ifndef TERMCHART_TEXT_SHAPING_SHAPE_CACHE_HPP
#define TERMCHART_TEXT_SHAPING_SHAPE_CACHE_HPP

#include <cstddef>
#include <cstdint>
#include <list>
#include <string>
#include <unordered_map>
#include <vector>

#include "termchart/export.hpp"
#include "termchart/text_shaping/types.hpp"

namespace termchart::text_shaping {

// 缓存值：字形序列 + 簇度量 + 方向 + 缺字标记。
// 簇度量必须一起缓存：它由"字形是否缺字"决定（规则 6），只缓存字形不缓存簇，
// 命中时就得重新算一遍宽度，等于把缓存的意义抹掉一半。
struct CachedShape {
    std::vector<GlyphInfo> glyphs;
    std::vector<ClusterInfo> clusters;
    Direction direction = Direction::LeftToRight;
    bool missing_glyphs = false;
};

class TERMCHART_API ShapeCache {
public:
    explicit ShapeCache(std::size_t capacity = 1024);
    ~ShapeCache();

    ShapeCache(const ShapeCache&) = delete;
    ShapeCache& operator=(const ShapeCache&) = delete;

    // 键的稳定编码（公开 static：测试与诊断要能独立算，不靠内部状态）。
    [[nodiscard]] static std::string make_key(const ShapeInput& input);

    // 命中返回内部引用（下一次 store/find 可能使其失效，不要长期持有）；
    // 未命中返回 nullptr 并把 misses 加一。
    [[nodiscard]] const CachedShape* find(const ShapeInput& input);
    void store(const ShapeInput& input, CachedShape value);

    void set_capacity(std::size_t capacity);
    [[nodiscard]] std::size_t size() const noexcept;
    [[nodiscard]] std::size_t capacity() const noexcept;
    [[nodiscard]] std::uint64_t hits() const noexcept;
    [[nodiscard]] std::uint64_t misses() const noexcept;

    // 主动清理某字体的全部条目（字体 unloading 时调；不调也正确）。
    void purge_font(std::uint64_t font_identity) noexcept;
    void clear() noexcept;

private:
    struct Entry {
        CachedShape value;
        std::list<std::string>::iterator lru_position;
    };

    void touch(std::list<std::string>::iterator it);

    std::size_t capacity_;
    std::unordered_map<std::string, Entry> entries_{};
    std::list<std::string> lru_{};  // front = 最近使用
    std::uint64_t hits_ = 0;
    std::uint64_t misses_ = 0;
};

}  // namespace termchart::text_shaping

#endif  // TERMCHART_TEXT_SHAPING_SHAPE_CACHE_HPP
