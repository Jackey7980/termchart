// @concept C-02 C-07
// store.hpp —— 路径寻址的状态仓库与三级作用域（规格 1.21.0–1.21.5，header-only）
//
// store 只存"是什么"（值 / 真值 / 订阅 / 失效），不存"请求做什么"。
// 请求走 Intent，两者唯一联系是 StorePath。一个路径只有一个 owner（writer），
// 读者任意多——多写者必然要仲裁，仲裁必然有一方"以为写成功"。
#ifndef TERMCHART_WIDGET_STORE_HPP
#define TERMCHART_WIDGET_STORE_HPP

#include <cstdint>
#include <functional>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "termchart/widget/intent.hpp"
#include "termchart/widget/state_slot.hpp"

namespace termchart::widget {

// 三级作用域：CellSlot（组件私有，不进 store）/ Store（全局路径）/ Scope（路径前缀）。
// StateSlot 本身就是 CellSlot 级；本类覆盖后两级。
template <class T>
class Store {
public:
    struct ChangeHook {
        IntentKind kind = IntentKind::Invalidate;
        IntentDirection direction = IntentDirection::Broadcast;
        ScopeId scope = 0;
        std::vector<StorePath> targets;
    };

    StateSlot<T>& slot(const StorePath& path, Authority authority = Authority::Local) {
        auto it = entries_.find(path);
        if (it == entries_.end()) {
            Entry entry;
            entry.slot.set_authority(authority);
            entry.slot.mount();
            it = entries_.emplace(path, std::move(entry)).first;
        }
        return it->second.slot;
    }
    [[nodiscard]] const StateSlot<T>* find(const StorePath& path) const noexcept {
        const auto it = entries_.find(path);
        return it == entries_.end() ? nullptr : &it->second.slot;
    }

    // 组件侧写入：Local 同帧生效，External 只提提议。钩子只在真值 version 变化时触发。
    void propose(const StorePath& path, const T& value) {
        StateSlot<T>& s = slot(path);
        const std::uint32_t before = s.version;
        const PropState prop_before = s.prop;
        s.propose(value);
        note_change(path, before, s, prop_before);
    }

    // owner 侧回写（唯一写者）；seq 用于拒绝路径对号。
    void set_value(const StorePath& path, const T& value, std::uint32_t seq = 0) {
        StateSlot<T>& s = slot(path);
        const std::uint32_t before = s.version;
        const PropState prop_before = s.prop;
        s.set_value(value, seq);
        if (s.version != before) {
            note_change(path, before, s, prop_before);
        }
    }

    void reject(const StorePath& path, std::uint32_t seq) {
        StateSlot<T>& s = slot(path);
        const PropState before = s.prop;
        s.reject(seq);
        if (s.prop != before) {
            bump_content_version(path);  // prop 状态变化同样影响显示尺寸/错误态
        }
    }

    [[nodiscard]] T get(const StorePath& path) const noexcept {
        const StateSlot<T>* s = find(path);
        return s ? s->get() : T{};
    }
    [[nodiscard]] T committed(const StorePath& path) const noexcept {
        const StateSlot<T>* s = find(path);
        return s ? s->committed() : T{};
    }

    // 槽变 → content_version++（治"文字变了宽度没变"）。
    [[nodiscard]] std::uint32_t content_version(const StorePath& path) const noexcept {
        const auto it = content_versions_.find(path);
        return it == content_versions_.end() ? 0u : it->second;
    }

    // 订阅用于读：版本真的变化才通知，propose 未确认不触发。
    void subscribe(const StorePath& path, std::function<void(const T&, std::uint32_t)> fn) {
        (void)slot(path);
        entries_[path].subs.push_back(std::move(fn));
    }
    // Scope 级订阅：前缀匹配，任意子路径变化都通知。
    void subscribe_scope(const StorePath& prefix,
                         std::function<void(const StorePath&, const T&, std::uint32_t)> fn) {
        scope_subs_.push_back(ScopeSub{prefix, std::move(fn)});
    }

    // 声明式钩子必须写在 store 定义处，不许散落在组件里。
    void on_change(const StorePath& path, ChangeHook hook) {
        hooks_[path].push_back(std::move(hook));
    }

    // 复用池：清提议但不碰 version（S5.6，滚动 + 异步受控的串行 bug）。
    void clear_proposals_for_reuse(const StorePath& path) noexcept {
        if (StateSlot<T>* s = const_cast<StateSlot<T>*>(find(path))) {
            const PropState before = s->prop;
            s->clear_for_reuse();
            if (before != PropState::None) {
                bump_content_version(path);
            }
        }
    }

    // 帧末队列：钩子产出的 Intent 不同步发送，避免"改值 → 发 Intent → 又改值"重入。
    [[nodiscard]] std::size_t pending_intents() const noexcept { return frame_queue_.size(); }
    void flush_intents(IntentDispatcher& dispatcher, const IntentTree& tree) noexcept {
        auto pending = std::move(frame_queue_);
        frame_queue_.clear();
        for (const Intent& intent : pending) {
            (void)dispatcher.dispatch(intent, tree);
        }
    }
    void clear_intents() noexcept { frame_queue_.clear(); }

private:
    struct Entry {
        StateSlot<T> slot;
        std::vector<std::function<void(const T&, std::uint32_t)>> subs;
    };
    struct ScopeSub {
        StorePath prefix;
        std::function<void(const StorePath&, const T&, std::uint32_t)> fn;
    };

    std::unordered_map<StorePath, Entry> entries_;
    std::unordered_map<StorePath, std::uint32_t> content_versions_;
    std::unordered_map<StorePath, std::vector<ChangeHook>> hooks_;
    std::vector<ScopeSub> scope_subs_;
    std::vector<Intent> frame_queue_;
    std::uint32_t intent_seq_ = 0;

    void bump_content_version(const StorePath& path) noexcept {
        ++content_versions_[path];
    }

    void note_change(const StorePath& path, std::uint32_t version_before,
                     const StateSlot<T>& slot, PropState prop_before) noexcept {
        if (slot.version != version_before || slot.prop != prop_before) {
            bump_content_version(path);
        }
        // 只有真值落值才触发钩子；未确认提议不触发（21.4）。
        if (slot.version == version_before) {
            return;
        }
        for (auto& sub : entries_[path].subs) {
            sub(slot.value, slot.version);
        }
        for (const ScopeSub& sub : scope_subs_) {
            if (path.rfind(sub.prefix, 0) == 0) {
                sub.fn(path, slot.value, slot.version);
            }
        }
        const auto hook_it = hooks_.find(path);
        if (hook_it == hooks_.end()) {
            return;
        }
        for (const ChangeHook& hook : hook_it->second) {
            Intent intent;
            intent.kind = hook.kind;
            intent.direction = hook.direction;
            intent.scope = hook.scope;
            intent.origin = NodeHandle{};
            intent.targets = hook.targets;
            intent.seq = ++intent_seq_;
            frame_queue_.push_back(std::move(intent));
        }
    }
};

// Bind 的声明入口：钩子写在 store 定义处，产出走帧末队列（1.21.5）。
template <class T>
inline void bind_on_change(Store<T>& store, const StorePath& path,
                           typename Store<T>::ChangeHook hook) {
    store.on_change(path, std::move(hook));
}

}  // namespace termchart::widget

#endif  // TERMCHART_WIDGET_STORE_HPP
