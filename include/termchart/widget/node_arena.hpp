// @concept C-02 C-03 C-05
// node_arena.hpp —— 组件树所有权与生命周期（规格 1.19.2–1.19.9，header-only）
//
// 三条纪律一起才成立，缺任何一条都会有悬空：
//   1. **块不搬迁**：固定 64 槽 chunk，记录数组一次分配永不 realloc —— Widget*
//      在一次调用栈内地址稳定，既有指针 API 零改动；
//   2. **销毁延迟到帧末**：请求入队，flush_destroy() 统一执行 —— 事件回调里删自己
//      不会让回调返回后的兄弟遍历踩到已释放对象；
//   3. **跨帧只许 NodeHandle**：长期持有句柄，deref 失败返回 nullptr 而不是 UB。
//
// 单一所有权：owner / parent 都是句柄，没有 unique_ptr 的第二套所有权，也没有
// 引用计数。浮层 owner 指向 overlay root（而不是触发按钮），触发按钮回收不会陪葬。
//
// 线程边界：**UI 线程独占**，不承诺线程安全。后台任务只许持"数据 id + 版本号"，
// 回主线程后再解析；本类不提供锁，构造线程之外的调用属于契约违反。
#ifndef TERMCHART_WIDGET_NODE_ARENA_HPP
#define TERMCHART_WIDGET_NODE_ARENA_HPP

#include <algorithm>
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string_view>
#include <thread>
#include <type_traits>
#include <vector>

#include "termchart/core/node_handle.hpp"
#include "termchart/core/sub_rect.hpp"
#include "termchart/widget/widget.hpp"

namespace termchart::widget {

// 节点记录：widget 是块内地址，owner / parent 是句柄。
// 0 号槽永不分配，kNullNode 即"由树根拥有 / 无父"。
struct NodeRecord {
    Widget* widget = nullptr;  // @allow-raw-pointer: arena 块内记录，由 arena 独占管理，地址在存活期内稳定
    NodeHandle owner;
    NodeHandle parent;
    std::uint32_t version = 0;       // 与句柄比对；slot 回收 +1
    std::uint32_t type_id = 0;       // catalog type id，deref_as 校验
    std::uint32_t content_version = 0;
    std::uint32_t child_index = 0;   // 在父 children 中的原位置（a11y Removed 需要）
    bool alive = false;
};

// 销毁七步里需要外部系统参与的四步。默认空实现：arena 不依赖 damage / 焦点 /
// a11y 子系统（那些是上层模块，widget 不能反向依赖），由宿主注入适配器。
class DestroyObserver {
public:
    virtual ~DestroyObserver() = default;
    // 第 2 步：摘除前拿到旧 box，否则 damage 会漏一块残影。
    virtual void record_old_box(NodeHandle, SubRect) noexcept {}
    // 第 3 步：焦点回收（scope.restore 或树序首个可聚焦）。
    virtual void reclaim_focus(NodeHandle) noexcept {}
    // 第 4 步：intrinsic 缓存按 content_version 失效。
    virtual void invalidate_intrinsic(NodeHandle) noexcept {}
    // 第 5 步：读屏 Removed 事件必须带父句柄与原索引，所以早于第 6 步。
    virtual void a11y_removed(NodeHandle, NodeHandle parent, std::uint32_t index) noexcept {}
    // 第 6 步：真正从父的 children 摘除。宿主若维护自己的子树，在这里同步。
    virtual void detach_from_parent(NodeHandle, NodeHandle parent) noexcept {}
};

class NodeArena {
public:
    static constexpr std::size_t kChunkSlots = 64;

    NodeArena() : owner_thread_(std::this_thread::get_id()) {}
    NodeArena(const NodeArena&) = delete;
    NodeArena& operator=(const NodeArena&) = delete;
    NodeArena(NodeArena&&) = delete;
    NodeArena& operator=(NodeArena&&) = delete;

    // catalog type id 的最小真身：用每个 T 的模板函数地址做稳定整数 id。
    // 不用 typeid —— 它依赖 RTTI，而本库承诺 -fno-rtti 可构建。
    template <class T>
    [[nodiscard]] static std::uint32_t type_id() noexcept {
        static const std::uint32_t id = next_type_id();
        return id;
    }

    // 把已经构造好的 Widget 交给 arena 托管。类型 id 由调用方给（deref_as 校验用）。
    // 槽从 1 起；空槽先入 free list，因此第一次 alloc 不会碰到 kNullNode。
    [[nodiscard]] NodeHandle adopt(Widget* widget, std::uint32_t type,
                                   NodeHandle owner = kNullNode,
                                   NodeHandle parent = kNullNode,
                                   std::uint32_t child_index = 0) {
        assert_on_ui_thread();
        if (widget == nullptr) {
            return kNullNode;
        }
        const std::uint32_t slot = take_slot();
        if (slot == 0) {
            return kNullNode;
        }
        NodeRecord& rec = at(slot);
        rec.widget = widget;
        rec.owner = owner;
        rec.parent = parent;
        rec.type_id = type;
        rec.content_version = 0;
        rec.child_index = child_index;
        rec.alive = true;
        widget->set_handle(NodeHandle{slot, rec.version});
        ++live_count_;
        ++alloc_count_;
        return widget->handle();
    }

    [[nodiscard]] NodeRecord* record(NodeHandle h) noexcept {
        assert_on_ui_thread();
        if (!h || h.index >= next_slot_) {
            return nullptr;
        }
        NodeRecord& rec = at(h.index);
        if (!rec.alive || rec.version != h.version) {
            return nullptr;  // 旧代句柄：不是 UB，是明确的失败
        }
        return &rec;
    }
    [[nodiscard]] const NodeRecord* record(NodeHandle h) const noexcept {
        return const_cast<NodeArena*>(this)->record(h);
    }

    [[nodiscard]] Widget* deref(NodeHandle h) noexcept {
        const NodeRecord* rec = record(h);
        return rec ? rec->widget : nullptr;
    }

    // 类型校验在 debug 与 release 都做：一次整数比较，不值得为性能关掉。
    template <class T>
    [[nodiscard]] T* deref_as(NodeHandle h) noexcept {
        const NodeRecord* rec = record(h);
        if (!rec) {
            return nullptr;
        }
        // Widget 是所有节点的根类型：派生节点按基类取是合法的 is-a 转换；
        // 其余类型必须精确匹配 catalog type id（无 RTTI，不做动态判断）。
        const bool root_type = std::is_same_v<T, Widget> && rec->type_id != 0;
        if (rec->type_id != type_id<T>() && !root_type) {
            return nullptr;
        }
        return static_cast<T*>(rec->widget);  // 单一继承；多继承请用适配器包装
    }

    [[nodiscard]] bool alive(NodeHandle h) const noexcept { return record(h) != nullptr; }

    // 复用 ≠ 重建：句柄与代际不变，只换数据并 bump content_version。
    // 把复用写成 release + alloc 会让焦点/a11y/展开状态持有的句柄全部失效。
    bool reuse(NodeHandle h, Widget* next_widget) noexcept {
        assert_on_ui_thread();
        NodeRecord* rec = record(h);
        if (!rec || next_widget == nullptr) {
            return false;
        }
        rec->widget = next_widget;
        ++rec->content_version;
        next_widget->set_handle(h);
        return true;
    }

    // 请求入队；flush_destroy() 之前对象仍然有效，故回调内遍历兄弟是安全的。
    void queue_destroy(NodeHandle h) noexcept {
        assert_on_ui_thread();
        if (alive(h)) {
            pending_.push_back(h);
        }
    }

    [[nodiscard]] std::size_t pending_count() const noexcept { return pending_.size(); }

    // 帧末统一执行七步。owner 被销毁时其浮层必须同帧关闭（例外一），因此先把
    // owner 链闭包收齐，再按"子先父后"的顺序逐个销毁。
    void flush_destroy(DestroyObserver* observer = nullptr) noexcept {
        assert_on_ui_thread();
        if (pending_.empty()) {
            return;
        }
        std::vector<NodeHandle> batch = expand_owners(std::move(pending_));
        pending_.clear();
        for (NodeHandle h : batch) {
            destroy_one(h, observer);
        }
    }

    // 例外二：app 退出整块清空，不必逐节点入队。
    void clear() noexcept {
        assert_on_ui_thread();
        for (auto& chunk : chunks_) {
            if (!chunk) {
                continue;
            }
            for (std::size_t i = 0; i < kChunkSlots; ++i) {
                NodeRecord& rec = chunk->records[i];
                // 必须推进代际并**保留**：否则 clear 后同槽重新 adopt，旧句柄会复活。
                if (rec.alive && rec.version != UINT32_MAX) {
                    ++rec.version;
                }
                const std::uint32_t next_version = rec.version;
                rec = NodeRecord{};
                rec.version = next_version;
            }
        }
        free_.clear();
        // 倒序压栈 → back() 是槽 1；槽 0 永不分配，始终是空句柄。
        for (std::size_t slot = next_slot_; slot > 0; --slot) {
            free_.push_back(static_cast<std::uint32_t>(slot));
        }
        pending_.clear();
        live_count_ = 0;
    }

    // 例外三：事务性批量替换，整块换 arena。旧块直接丢弃，不逐节点入队。
    void reset() noexcept { clear(); alloc_count_ = 0; }

    // 7.21 的分配断言用：滚动 100 次后 alloc_count 不得超过 (可见 + overscan) × 2。
    [[nodiscard]] std::size_t alloc_count() const noexcept { return alloc_count_; }
    [[nodiscard]] std::size_t live_count() const noexcept { return live_count_; }

    void set_observer(DestroyObserver* observer) noexcept { default_observer_ = observer; }

private:
    struct Chunk {
        std::unique_ptr<NodeRecord[]> records;
        explicit Chunk(std::size_t n) : records(std::make_unique<NodeRecord[]>(n)) {}
    };

    [[nodiscard]] static std::uint32_t next_type_id() noexcept {
        static std::uint32_t counter = 0;
        return ++counter;  // 进程内唯一；无需跨进程稳定（不进序列化格式）
    }

    void assert_on_ui_thread() const noexcept {
        // 契约违反是 bug，不是可恢复错误：debug 直接断，release 留文档约束。
        assert(std::this_thread::get_id() == owner_thread_ &&
               "NodeArena 归 UI 线程独占；后台任务只许持数据 id + 版本号");
    }

    [[nodiscard]] NodeRecord& at(std::uint32_t slot) noexcept {
        return chunks_[static_cast<std::size_t>((slot - 1) / kChunkSlots)]
            ->records[static_cast<std::size_t>((slot - 1) % kChunkSlots)];
    }

    [[nodiscard]] std::uint32_t take_slot() {
        if (free_.empty()) {
            const std::size_t chunk_index = chunks_.size();
            chunks_.push_back(std::make_unique<Chunk>(kChunkSlots));
            // 倒序压栈，让首次分配拿到小下标；free list 始终是升序可用序列。
            for (std::size_t i = kChunkSlots; i > 0; --i) {
                free_.push_back(static_cast<std::uint32_t>(chunk_index * kChunkSlots + i));
            }
            next_slot_ = static_cast<std::uint32_t>((chunk_index + 1) * kChunkSlots);
        }
        const std::uint32_t slot = free_.back();
        free_.pop_back();
        return slot;
    }

    [[nodiscard]] std::vector<NodeHandle> expand_owners(std::vector<NodeHandle> seeds) noexcept {
        // 浮层 owner 必须在同帧关闭：沿 owner == h 的链把后代一并收进来。
        bool changed = true;
        while (changed) {
            changed = false;
            for (const NodeHandle seed : seeds) {
                for (std::uint32_t slot = 1; slot < next_slot_; ++slot) {
                    const NodeRecord& rec = at(slot);
                    if (!rec.alive || rec.owner != seed) {
                        continue;
                    }
                    const NodeHandle child{slot, rec.version};
                    if (std::find(seeds.begin(), seeds.end(), child) == seeds.end()) {
                        seeds.push_back(child);
                        changed = true;
                    }
                }
            }
        }
        // 子先父后：浮层先关，锚点后删，避免一帧"浮层挂在已消失的锚点上"。
        std::reverse(seeds.begin(), seeds.end());
        return seeds;
    }

    void destroy_one(NodeHandle h, DestroyObserver* observer) noexcept {
        NodeRecord* rec = record(h);
        if (!rec) {
            return;  // 同一批里已被 owner 闭包处理
        }
        DestroyObserver* obs = observer ? observer : default_observer_;

        // 1. 标 dying：此后 alive()/deref() 一律失败。
        const SubRect old_box = rec->widget ? rec->widget->bounds_sub() : SubRect{};
        const NodeHandle parent = rec->parent;
        rec->alive = false;

        // 2. 旧 box 必须在第 6 步摘除前拿到，否则 damage 漏残影。
        if (obs) {
            obs->record_old_box(h, old_box);
        }
        // 3. 焦点回收必须早于槽归还（第 7 步），否则焦点落在已复用的槽上。
        if (obs) {
            obs->reclaim_focus(h);
        }
        // 4. intrinsic 缓存失效。
        if (obs) {
            obs->invalidate_intrinsic(h);
        }
        // 5. a11y Removed 带父句柄与原索引，必须早于摘除。
        if (obs) {
            // 原索引在 adopt 时记录：摘除后 children 已变，事后再算必然是错的。
            obs->a11y_removed(h, parent, rec->child_index);
        }
        // 6. 摘除。
        if (obs) {
            obs->detach_from_parent(h, parent);
        }
        // 7. 槽归还：version +1（代际让旧句柄立即失效），交互态由 observer 清，
        //    选中与展开按 1.12.7 保留（不在这里动）。
        if (rec->version != UINT32_MAX) {
            ++rec->version;
        }
        rec->widget = nullptr;
        rec->type_id = 0;
        rec->content_version = 0;
        free_.push_back(h.index);
        if (live_count_ > 0) {
            --live_count_;
        }
    }

    std::vector<std::unique_ptr<Chunk>> chunks_;
    std::vector<std::uint32_t> free_;
    std::vector<NodeHandle> pending_;
    std::uint32_t next_slot_ = 0;
    std::size_t alloc_count_ = 0;
    std::size_t live_count_ = 0;
    DestroyObserver* default_observer_ = nullptr;
    std::thread::id owner_thread_;
};

}  // namespace termchart::widget

#endif  // TERMCHART_WIDGET_NODE_ARENA_HPP
