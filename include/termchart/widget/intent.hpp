// @concept C-07 —— 本文件落地：意图通道：可序列化、不改值、按 route 三段式传播（规格 1.21.2–1.21.9，header-only）
// intent.hpp —— 意图通道：可序列化、不改值、按 route 三段式传播（规格 1.21.2–1.21.9，header-only）
//   调用：IntentCodec::id()/encode()/decode()/instance()/add()/find()（按 z 序**从顶往下**给出浮层；数组顺序即消费顺序）；返回是否完整派发；未注册 kind 在 debug 断言、release 返回 false。
//   拒绝：条件不满足返回 false；空输入走早退分支；未命中返回空结果/空指针。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_WIDGET_INTENT_HPP
#define TERMCHART_WIDGET_INTENT_HPP

#include <algorithm>
#include <array>
#include <cassert>
#include <cstdint>
#include <functional>
#include <span>
#include <string>
#include <unordered_map>
#include <variant>
#include <vector>

#include "termchart/core/node_handle.hpp"
#include "termchart/core/rect.hpp"

namespace termchart::widget {

using ScopeId = std::uint32_t;
using StorePath = std::string;

enum class IntentKind : std::uint8_t {
    Dismiss = 0,        // 关浮层（Broadcast，z 序顶往下）
    FocusRequest = 1,   // 焦点跳转（Up/Down）
    CommitRequest = 2,  // 表单提交（Form scope）
    Invalidate = 3,     // 失效通知
    Custom = 4,         // 业务自定义：必须带已注册 codec
};
inline constexpr std::uint8_t kIntentKindCount = 5;

enum class IntentScope : std::uint8_t { Any, Form, Subtree, Overlay };
enum class IntentDirection : std::uint8_t { Up, Down, Broadcast };
enum class IntentResult : std::uint8_t { Ignored, Handled, Stop };

struct IntentPayload {
    using Value = std::variant<std::monostate, std::int64_t, NodeHandle, termchart::Rect,
                               std::vector<std::uint8_t>>;
    Value value;
    [[nodiscard]] bool operator==(const IntentPayload&) const noexcept = default;
};

struct Intent {
    IntentKind kind = IntentKind::Dismiss;
    IntentDirection direction = IntentDirection::Broadcast;
    ScopeId scope = 0;
    NodeHandle origin{};
    std::vector<StorePath> targets;  // 提示，不是命令：接收者可以完全无视
    std::uint32_t seq = 0;
    IntentPayload payload;

    [[nodiscard]] bool operator==(const Intent&) const noexcept = default;
};

// 编译期常量注册表，零运行期开销。只有五个顶层 kind；业务一律走 Custom + codec。
struct IntentRegistration {
    IntentKind kind;
    const char* name;
    IntentScope scope;
    bool payload_codec_required;
};
inline constexpr std::array<IntentRegistration, kIntentKindCount> kIntentRegistry{{
    {IntentKind::Dismiss, "Dismiss", IntentScope::Overlay, false},
    {IntentKind::FocusRequest, "FocusRequest", IntentScope::Any, false},
    {IntentKind::CommitRequest, "CommitRequest", IntentScope::Form, false},
    {IntentKind::Invalidate, "Invalidate", IntentScope::Any, false},
    {IntentKind::Custom, "Custom", IntentScope::Any, true},
}};

[[nodiscard]] constexpr bool is_registered(IntentKind kind) noexcept {
    return static_cast<std::uint8_t>(kind) < kIntentKindCount;
}
[[nodiscard]] constexpr const char* intent_name(IntentKind kind) noexcept {
    const auto i = static_cast<std::size_t>(kind);
    return i < kIntentRegistry.size() ? kIntentRegistry[i].name : "<unregistered>";
}

// 业务自定义 Intent 的载荷编解码：只挂在注册表上，**不是 Intent 成员**
// （Intent 里不许有 std::function / 裸指针）。前 4 字节是 codec id。
class IntentCodec {
public:
    virtual ~IntentCodec() = default;
    [[nodiscard]] virtual std::uint32_t id() const noexcept = 0;
    [[nodiscard]] virtual std::vector<std::uint8_t> encode(const Intent&) const noexcept = 0;
    [[nodiscard]] virtual Intent decode(std::span<const std::uint8_t>) const noexcept = 0;
};

class IntentCodecRegistry {
public:
    static IntentCodecRegistry& instance() noexcept {
        static IntentCodecRegistry registry;
        return registry;
    }
    void add(const IntentCodec* codec) noexcept {
        if (codec) {
            codecs_[codec->id()] = codec;
        }
    }
    [[nodiscard]] const IntentCodec* find(std::uint32_t id) const noexcept {
        const auto it = codecs_.find(id);
        return it == codecs_.end() ? nullptr : it->second;
    }
    void clear() noexcept { codecs_.clear(); }

private:
    std::unordered_map<std::uint32_t, const IntentCodec*> codecs_;
};

[[nodiscard]] inline std::uint32_t custom_codec_id(const Intent& intent) noexcept {
    if (!std::holds_alternative<std::vector<std::uint8_t>>(intent.payload.value)) {
        return 0;
    }
    const auto& bytes = std::get<std::vector<std::uint8_t>>(intent.payload.value);
    if (bytes.size() < 4) {
        return 0;
    }
    return static_cast<std::uint32_t>(bytes[0]) |
           (static_cast<std::uint32_t>(bytes[1]) << 8) |
           (static_cast<std::uint32_t>(bytes[2]) << 16) |
           (static_cast<std::uint32_t>(bytes[3]) << 24);
}

// 只读探测：测试用它验证"未注册 codec 不许派发"，不触发 debug 断言。
[[nodiscard]] inline bool can_dispatch(const Intent& intent) noexcept {
    if (!is_registered(intent.kind)) {
        return false;
    }
    if (intent.kind == IntentKind::Custom &&
        IntentCodecRegistry::instance().find(custom_codec_id(intent)) == nullptr) {
        return false;
    }
    return true;
}

// 处理者接口：没有直接句柄引用时才走这里；父子有引用就直接函数调用（1.21.6）。
struct IntentHandler {
    virtual ~IntentHandler() = default;
    [[nodiscard]] virtual IntentResult on_intent(const Intent&) noexcept = 0;
};

// 树适配器：dispatcher 不持有树，只从外部拿 parent/children/overlay z 序。
// 这样 interaction 层不必认识 widget 类型，也没有 RTTI。
class IntentTree {
public:
    virtual ~IntentTree() = default;
    [[nodiscard]] virtual NodeHandle parent(NodeHandle) const noexcept = 0;
    [[nodiscard]] virtual std::vector<NodeHandle> children(NodeHandle) const noexcept = 0;
    [[nodiscard]] virtual NodeHandle scope_root(ScopeId) const noexcept = 0;
    // 按 z 序**从顶往下**给出浮层；数组顺序即消费顺序。
    [[nodiscard]] virtual std::vector<NodeHandle> overlays(ScopeId) const noexcept = 0;
    [[nodiscard]] virtual IntentHandler* handler(NodeHandle) const noexcept = 0;
};

class IntentDispatcher {
public:
    // 返回是否完整派发；未注册 kind 在 debug 断言、release 返回 false。
    bool dispatch(const Intent& intent, const IntentTree& tree) noexcept {
        assert(is_registered(intent.kind) &&
               "未注册 Intent kind 必须断言，不允许静默丢弃");
        if (!is_registered(intent.kind)) {
            return false;
        }
        if (intent.kind == IntentKind::Custom && !can_dispatch(intent)) {
            assert(false && "Custom Intent 缺已注册 codec 载荷");
            return false;
        }
        ++depth_;
        struct Guard {
            std::uint8_t& d;
            ~Guard() { --d; }
        } guard{depth_};
        if (depth_ > 8) {
            assert(false && "Intent 处理链深度 > 8：A↔B 死循环会在 UI 线程卡死");
            return false;
        }

        switch (intent.direction) {
            case IntentDirection::Up:
                return dispatch_up(intent, tree);
            case IntentDirection::Down:
                return dispatch_down(intent, tree);
            case IntentDirection::Broadcast:
                return dispatch_broadcast(intent, tree);
        }
        return false;
    }

    [[nodiscard]] std::uint8_t depth() const noexcept { return depth_; }

private:
    std::uint8_t depth_ = 0;

    static IntentResult deliver(const IntentTree& tree, NodeHandle h,
                                const Intent& intent) noexcept {
        IntentHandler* handler = tree.handler(h);
        return handler ? handler->on_intent(intent) : IntentResult::Ignored;
    }

    bool dispatch_up(const Intent& intent, const IntentTree& tree) noexcept {
        std::vector<NodeHandle> chain;
        NodeHandle cur = intent.origin;
        const NodeHandle root = tree.scope_root(intent.scope);
        while (cur && chain.size() <= 8) {
            chain.push_back(cur);
            if (cur == root) {
                break;
            }
            const NodeHandle next = tree.parent(cur);
            if (!next || next == cur) {
                break;
            }
            cur = next;
        }
        // 捕获：从根降到 origin，全部经过，谁也不许停。
        for (auto it = chain.rbegin(); it != chain.rend(); ++it) {
            (void)deliver(tree, *it, intent);
        }
        // 目标：origin 第一个 Handled 即停。
        if (!chain.empty() && deliver(tree, chain.front(), intent) == IntentResult::Handled) {
            return true;
        }
        // 冒泡：默认继续，Stop 才停。
        for (std::size_t i = 1; i < chain.size(); ++i) {
            if (deliver(tree, chain[i], intent) == IntentResult::Stop) {
                break;
            }
        }
        return true;
    }

    bool dispatch_down(const Intent& intent, const IntentTree& tree) noexcept {
        std::vector<NodeHandle> queue{tree.scope_root(intent.scope)};
        for (std::size_t i = 0; i < queue.size(); ++i) {
            for (NodeHandle child : tree.children(queue[i])) {
                queue.push_back(child);
            }
        }
        for (NodeHandle h : queue) {
            if (h == intent.origin) {
                continue;  // origin 跳过自己，不需要处理者自己判
            }
            if (deliver(tree, h, intent) == IntentResult::Handled) {
                break;
            }
        }
        return true;
    }

    bool dispatch_broadcast(const Intent& intent, const IntentTree& tree) noexcept {
        // z 序顶往下：最上层先处理，返回 Handled 后下面的收不到 → 只关最上面一层。
        for (NodeHandle h : tree.overlays(intent.scope)) {
            if (h == intent.origin) {
                continue;
            }
            if (deliver(tree, h, intent) == IntentResult::Handled) {
                break;
            }
        }
        return true;
    }
};

}  // namespace termchart::widget

#endif  // TERMCHART_WIDGET_INTENT_HPP
