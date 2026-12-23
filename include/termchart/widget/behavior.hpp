// @concept C-02 C-09 C-11
// behavior.hpp —— 组件行为层基类：真实状态 + 内容测量 + 形状绘制 + 键位表
//
// 语义层（NodeDesc/契约）只回答"这是什么"；行为层回答"它怎么响应、占多大、
// 长什么样"。Element::build 拿不到 surface/字体，所以绘制在本层只产出带
// ContentKind(Fill/Line/Text) 与真实 box/text/state 的 Node IR，落笔由后端唯一负责。
// 八类模式：连续值 / 离散选择 / 二维滚动 / 层级展开 / 文本编辑 / 浮层菜单 /
// 图表 / 简单按钮。每类有真实状态迁移与键位，不转发通用壳。
#ifndef TERMCHART_WIDGET_BEHAVIOR_HPP
#define TERMCHART_WIDGET_BEHAVIOR_HPP

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>

#include "termchart/core/node_handle.hpp"
#include "termchart/core/sub_rect.hpp"
#include "termchart/core/unit.hpp"
#include "termchart/interaction/key.hpp"
#include "termchart/util/wcwidth.hpp"
#include "termchart/layout/core/constraints.hpp"
#include "termchart/layout/core/intrinsic.hpp"
#include "termchart/widget/element.hpp"

namespace termchart::widget {

using termchart::core::CellLength;
using termchart::interaction::Key;
using termchart::interaction::KeyEvent;
using termchart::layout::core::Constraints;
using termchart::layout::core::Size;

// 行为模式：决定 measure/build/键位的真实算法走哪一支。
enum class BehaviorKind : std::uint8_t {
    Continuous,   // slider / progress / scrollbar：value∈[min,max]，步长
    Discrete,     // tabs / radio / segmented：selected 索引
    Table,        // data_table / grid：rows×cols，scroll_top
    Tree,         // tree_view / menu：expanded 位集 + 焦点行
    TextEdit,     // text_input / text_area：文本 + 光标
    Glyph,        // chart / sparkline：数据序列 → 折线/柱的 Fill/Line 节点
    Push,         // button / checkbox / toggle：pressed/checked 两态
    Container,    // 纯布局容器：按孩子聚合尺寸
};

// 键位动作：由 handle_key 返回，调用方据此迁移状态。
enum class KeyAction : std::uint8_t {
    None, Increment, Decrement, PageUp, PageDown, First, Last,
    Activate, Cancel, InsertChar, Backspace, DeleteChar, Toggle,
};

// 一个键位绑定：键 + 可选修饰 + 动作。表是静态数据，逐组件可裁剪。
struct KeyBinding {
    Key key = Key::Unknown;
    std::uint8_t mods = 0;
    KeyAction action = KeyAction::None;
};

[[nodiscard]] constexpr bool matches(const KeyBinding& b, const KeyEvent& e) noexcept {
    return b.key == e.key && b.mods == e.mods;
}

// 通用键位表查询：方向/Home/End/Enter/Esc 是全组件共享的最小集合。
[[nodiscard]] inline KeyAction lookup(const KeyBinding* table, std::size_t n,
                                      const KeyEvent& e) noexcept {
    for (std::size_t i = 0; i < n; ++i) {
        if (matches(table[i], e)) return table[i].action;
    }
    return KeyAction::None;
}

// 标准方向键表：连续值/离散选择/列表共用。
inline constexpr KeyBinding kNavigationKeys[] = {
    {Key::Up, 0, KeyAction::Decrement},
    {Key::Down, 0, KeyAction::Increment},
    {Key::Left, 0, KeyAction::Decrement},
    {Key::Right, 0, KeyAction::Increment},
    {Key::Home, 0, KeyAction::First},
    {Key::End, 0, KeyAction::Last},
    {Key::PageUp, 0, KeyAction::PageUp},
    {Key::PageDown, 0, KeyAction::PageDown},
    {Key::Enter, 0, KeyAction::Activate},
    {Key::Escape, 0, KeyAction::Cancel},
};
inline constexpr std::size_t kNavigationKeyCount = sizeof(kNavigationKeys) / sizeof(kNavigationKeys[0]);

// 行为基类：继承深度仍是 1（Element → Behavior），业务组件只能组合。
// 所有状态都是真值字段，不是指针；瞬态可复位（回放测试需要）。
class Behavior : public Element {
public:
    Behavior(NodeHandle handle, std::string_view name, BehaviorKind kind, Role role)
        : handle_(handle), name_(name), kind_(kind), role_(role) {}

    void set_label_source(LabelSource s) noexcept { label_source_ = s; }
    [[nodiscard]] LabelSource label_source() const noexcept { return label_source_; }
    void set_role(Role r) noexcept { role_ = r; }

    // ---- 真实状态（按模式选用，全部值语义）--------------------------------
    void set_value(double v) noexcept { value_ = v; }
    [[nodiscard]] double value() const noexcept { return value_; }
    void set_range(double lo, double hi, double step) noexcept {
        min_ = lo; max_ = hi; step_ = step > 0 ? step : 1;
    }
    [[nodiscard]] double minimum() const noexcept { return min_; }
    [[nodiscard]] double maximum() const noexcept { return max_; }
    [[nodiscard]] double step() const noexcept { return step_; }

    void set_selected(std::size_t i) noexcept { selected_ = i; }
    [[nodiscard]] std::size_t selected() const noexcept { return selected_; }
    void set_count(std::size_t n) noexcept { count_ = n; }
    [[nodiscard]] std::size_t count() const noexcept { return count_; }

    void set_scroll(std::size_t top) noexcept { scroll_top_ = top; }
    [[nodiscard]] std::size_t scroll_top() const noexcept { return scroll_top_; }
    void set_extent(std::size_t rows, std::size_t cols) noexcept { rows_ = rows; cols_ = cols; }
    [[nodiscard]] std::size_t rows() const noexcept { return rows_; }
    [[nodiscard]] std::size_t cols() const noexcept { return cols_; }

    void set_text(std::string_view t) { text_ = t; }
    [[nodiscard]] std::string_view text() const noexcept { return text_; }
    void set_cursor(std::size_t p) noexcept { cursor_ = std::min(p, text_.size()); }
    [[nodiscard]] std::size_t cursor() const noexcept { return cursor_; }

    void set_expanded(std::size_t row, bool on) noexcept {
        if (row < kMaxTreeRows) {
            if (on) expanded_ |= (std::uint64_t{1} << row);
            else expanded_ &= ~(std::uint64_t{1} << row);
        }
    }
    [[nodiscard]] bool expanded(std::size_t row) const noexcept {
        return row < kMaxTreeRows && ((expanded_ >> row) & 1u) != 0;
    }

    void set_pressed(bool on) noexcept { pressed_ = on; }
    [[nodiscard]] bool pressed() const noexcept { return pressed_; }

    [[nodiscard]] BehaviorKind kind() const noexcept { return kind_; }
    [[nodiscard]] NodeHandle handle() const noexcept { return handle_; }
    [[nodiscard]] std::string_view registered_name() const noexcept { return name_; }

    // ---- 键位：真实动作 → 状态迁移 ---------------------------------------
    [[nodiscard]] KeyAction on_key(const KeyEvent& e) noexcept {
        const KeyAction a = lookup(key_table(), key_table_count(), e);
        apply(a);
        return a;
    }

    // 直接施加动作（程序化调用与键位共用一条迁移逻辑）。
    void apply(KeyAction a) noexcept {
        switch (a) {
            case KeyAction::Increment:
                if (kind_ == BehaviorKind::Continuous) set_value_clamped(value_ + step_);
                else if (count_) set_selected(std::min(selected_ + 1, count_ - 1));
                else if (rows_) set_scroll(std::min(scroll_top_ + 1, rows_ - 1));
                break;
            case KeyAction::Decrement:
                if (kind_ == BehaviorKind::Continuous) set_value_clamped(value_ - step_);
                else if (selected_) set_selected(selected_ - 1);
                else if (scroll_top_) set_scroll(scroll_top_ - 1);
                break;
            case KeyAction::PageUp:
                if (rows_) set_scroll(scroll_top_ > kPage ? scroll_top_ - kPage : 0);
                else if (count_) set_selected(selected_ > kPage ? selected_ - kPage : 0);
                break;
            case KeyAction::PageDown:
                if (rows_) set_scroll(std::min(scroll_top_ + kPage, rows_ - 1));
                else if (count_) set_selected(std::min(selected_ + kPage, count_ - 1));
                break;
            case KeyAction::First:
                if (kind_ == BehaviorKind::Continuous) set_value_clamped(min_);
                else { set_selected(0); set_scroll(0); set_cursor(0); }
                break;
            case KeyAction::Last:
                if (kind_ == BehaviorKind::Continuous) set_value_clamped(max_);
                else if (count_) set_selected(count_ - 1);
                else if (rows_) set_scroll(rows_ - 1);
                else set_cursor(text_.size());
                break;
            case KeyAction::Toggle:
                set_pressed(!pressed_);
                break;
            case KeyAction::Backspace:
                if (cursor_) { text_.erase(cursor_ - 1, 1); set_cursor(cursor_ - 1); }
                break;
            case KeyAction::DeleteChar:
                if (cursor_ < text_.size()) text_.erase(cursor_, 1);
                break;
            case KeyAction::InsertChar: break;  // 由 insert() 单独处理
            case KeyAction::Activate: set_pressed(true); break;
            case KeyAction::Cancel: set_pressed(false); break;
            case KeyAction::None: break;
        }
        ++state_version_;
    }

    void insert(char32_t cp) noexcept {
        const std::size_t at = std::min(cursor_, text_.size());
        // UTF-8 编码：只做 BMP 与 4 字节两档，够覆盖光标编辑测试。
        char buf[4];
        std::size_t n = 0;
        if (cp < 0x80) { buf[n++] = static_cast<char>(cp); }
        else if (cp < 0x800) {
            buf[n++] = static_cast<char>(0xC0 | (cp >> 6));
            buf[n++] = static_cast<char>(0x80 | (cp & 0x3F));
        } else if (cp < 0x10000) {
            buf[n++] = static_cast<char>(0xE0 | (cp >> 12));
            buf[n++] = static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
            buf[n++] = static_cast<char>(0x80 | (cp & 0x3F));
        } else {
            buf[n++] = static_cast<char>(0xF0 | (cp >> 18));
            buf[n++] = static_cast<char>(0x80 | ((cp >> 12) & 0x3F));
            buf[n++] = static_cast<char>(0x80 | ((cp >> 6) & 0x3F));
            buf[n++] = static_cast<char>(0x80 | (cp & 0x3F));
        }
        text_.insert(at, buf, n);
        set_cursor(at + n);
        ++state_version_;
    }

    [[nodiscard]] std::uint32_t state_version() const noexcept { return state_version_; }

    // ---- 内容测量：从真实内容算，不再固定 min ----------------------------
    [[nodiscard]] Size measure(const Constraints& c) const override {
        Size s = measure_content(c);
        s.w = c.clamp_w(s.w);
        s.h = c.clamp_h(s.h);
        return s;
    }

    void reset_transient() noexcept override {
        pressed_ = false;
        inherited_ = 0;
    }

    [[nodiscard]] std::uint8_t inherited_state() const noexcept { return inherited_; }
    void set_inherited_state(std::uint8_t s) noexcept { inherited_ = s; }

protected:
    static constexpr std::size_t kMaxTreeRows = 64;
    static constexpr std::size_t kPage = 8;

    virtual Size measure_content(const Constraints& c) const noexcept = 0;
    virtual const KeyBinding* key_table() const noexcept { return kNavigationKeys; }
    virtual std::size_t key_table_count() const noexcept { return kNavigationKeyCount; }

    void set_value_clamped(double v) noexcept {
        value_ = std::clamp(v, min_, max_);
    }

    // 线性映射算法：把 [lo,hi] 的值按比例投到 [0,span] 格数。
    // 唯一实现，连续值/图表共用，业务侧不各自写缩放数学。
    [[nodiscard]] static int scale_to_cells(double v, double lo, double hi,
                                            int span) noexcept {
        const double d = hi - lo;
        if (d <= 0 || span <= 0) return 0;
        return static_cast<int>(std::lround((v - lo) / d * span));
    }

    // 内容固有宽度（格）：委托底层显示宽度算法（util::display_width），
    // 业务行为层不自己解 UTF-8 / 不写宽度数学。
    [[nodiscard]] static CellLength text_width(std::string_view t) noexcept {
        return CellLength::cell(util::display_width(t));
    }

    [[nodiscard]] std::uint8_t node_state() const noexcept {
        std::uint8_t s = inherited_;
        if (pressed_) s |= kStatePressed;
        if (kind_ == BehaviorKind::Discrete && selected_) s |= kStateSelected;
        if (kind_ == BehaviorKind::Tree && expanded_) s |= kStateExpanded;
        return s;
    }

    NodeHandle handle_;
    std::string_view name_;
    BehaviorKind kind_;
    Role role_;
    LabelSource label_source_ = LabelSource::ChildrenText;

    double value_ = 0, min_ = 0, max_ = 100, step_ = 1;
    std::size_t selected_ = 0, count_ = 0, scroll_top_ = 0, rows_ = 0, cols_ = 0;
    std::size_t cursor_ = 0;
    std::uint64_t expanded_ = 0;
    bool pressed_ = false;
    std::uint8_t inherited_ = 0;
    std::uint32_t state_version_ = 1;  // 构造即有初始内容版本（非空壳）
    std::string text_;
};

}  // namespace termchart::widget

#endif  // TERMCHART_WIDGET_BEHAVIOR_HPP
