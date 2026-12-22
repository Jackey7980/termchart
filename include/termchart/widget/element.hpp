// @concept C-11 C-12
// element.hpp —— 唯一基类 Element（继承深度固定 1）与组件 IR Node（规格 3.0.10–3.0.12 / 6.32）
//
// build(ctx, node) 拿不到 surface / 字体 / 像素密度 / 颜色深度——想在 build 里画东西
// 编译期就做不到。它只消费 arrange 给好的 box，不产出布局结果。
#ifndef TERMCHART_WIDGET_ELEMENT_HPP
#define TERMCHART_WIDGET_ELEMENT_HPP

#include <cstdint>
#include <ostream>
#include <string_view>
#include <vector>

#include "termchart/core/point.hpp"
#include "termchart/core/rect.hpp"
#include "termchart/core/sub_rect.hpp"
#include "termchart/layout/core/constraints.hpp"
#include "termchart/layout/core/intrinsic.hpp"
#include "termchart/widget/node_desc.hpp"

namespace termchart::widget {

// Node.state 全局 7 位，不允许每组件自定义状态枚举（跨端语义必须一致）。
inline constexpr std::uint8_t kStateDisabled = 1u << 0;
inline constexpr std::uint8_t kStateFocusWithin = 1u << 1;
inline constexpr std::uint8_t kStateHover = 1u << 2;
inline constexpr std::uint8_t kStatePressed = 1u << 3;
inline constexpr std::uint8_t kStateSelected = 1u << 4;
inline constexpr std::uint8_t kStateDirty = 1u << 5;
inline constexpr std::uint8_t kStateExpanded = 1u << 6;
[[nodiscard]] constexpr bool propagates_down(std::uint8_t flag) noexcept {
    return flag == kStateDisabled || flag == kStateFocusWithin;
}

// 六种可画内容，封闭集合；能用 Frame 属性表达就不许加第七种。
enum class ContentKind : std::uint8_t {
    None, Text, Fill, Line, Glyph, Bitmap, Children,
};
inline constexpr std::uint8_t kContentKindCount = 7;

// 组件 IR：可快照、可导出、可复位。不持有任何设备资源。
struct Node {
    SubRect box{};
    std::uint8_t state = 0;
    ContentKind content = ContentKind::None;
    std::string_view text;
    Role role = Role::None;
    LabelSource label_source = LabelSource::None;
    std::uint32_t content_version = 0;
    std::vector<Node> children;
};

[[nodiscard]] inline std::string_view state_name(std::uint8_t flag) noexcept {
    switch (flag) {
        case kStateDisabled: return "disabled";
        case kStateFocusWithin: return "focus-within";
        case kStateHover: return "hover";
        case kStatePressed: return "pressed";
        case kStateSelected: return "selected";
        case kStateDirty: return "dirty";
        case kStateExpanded: return "expanded";
        default: return "none";
    }
}

inline void dump_node(std::ostream& os, const Node& node, int depth = 0) {
    for (int i = 0; i < depth; ++i) os << "  ";
    os << "content=" << static_cast<int>(node.content)
       << " box=" << node.box.x << "," << node.box.y << ","
       << node.box.w << "," << node.box.h
       << " state=" << static_cast<int>(node.state)
       << " version=" << node.content_version << "\n";
    for (const Node& child : node.children) {
        dump_node(os, child, depth + 1);
    }
}

// build 的上下文只含主题/状态/约束等语义，不含设备参数（6.25 的硬约束）。
// constraints 是布局语义（非 surface/字体/像素密度），让 build 与 measure 看到
// 同一套宽度/高度上限，避免"测得一个尺寸、画出另一个尺寸"。
struct BuildContext {
    std::uint64_t theme_generation = 0;
    std::uint8_t inherited_state = 0;
    termchart::layout::core::Constraints constraints{};
};

// 唯一基类：只能被继承，不能被直接实例化；继承深度固定 1。
class Element {
public:
    virtual ~Element() = default;
    virtual void build(const BuildContext& ctx, Node& out) = 0;
    // 默认 measure 是纯函数：不读 Node、不调 build。
    [[nodiscard]] virtual termchart::layout::core::Size measure(
        const termchart::layout::core::Constraints& c) const {
        return termchart::layout::core::Size{c.min_w, c.min_h};
    }
    // 默认命中：局部坐标按盒矩形；hover/pressed 不向下传播。
    [[nodiscard]] virtual Element* hit(termchart::Point /*local*/) noexcept { return this; }
    // 瞬态必须可复位，否则回放测试做不了（3.0.9）。
    virtual void reset_transient() noexcept {}

protected:
    Element() = default;
};

}  // namespace termchart::widget

#endif  // TERMCHART_WIDGET_ELEMENT_HPP
