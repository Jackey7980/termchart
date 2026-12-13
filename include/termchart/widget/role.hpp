// @concept C-12
// role.hpp —— 无障碍角色与标签来源（header-only）
//
// Role 是 catalog 契约卡的必填字段：读屏靠它决定"这是个按钮还是菜单项"，
// 门禁靠它断言"可聚焦的组件必须写明为何可聚焦"。默认 `None` 表示**未声明**，
// 不是"普通控件"——真需要中性角色时显式写 `Generic`，这样门禁能区分
// "忘了填" 与 "刻意填了泛型"。
//
// LabelSource 回答"名字从哪来"，因为读屏不能自己去猜：
//   Text         —— 取控件自己的文本（按钮标题、输入框值）
//   Value        —— 取当前值（滑块 42%）
//   ChildrenText —— 拼接子件文本（容器/列表项）
//   None         —— 纯装饰，**必须同时 hit=none**，否则读屏会念一个空名字
#ifndef TERMCHART_WIDGET_ROLE_HPP
#define TERMCHART_WIDGET_ROLE_HPP

#include <cstdint>

namespace termchart::widget {

enum class Role : std::uint8_t {
    None = 0,  // 未声明（catalog 门禁会红）
    Generic,
    Group,
    Button,
    ToggleButton,
    Checkbox,
    Radio,
    Switch,
    TextBox,
    SearchBox,
    List,
    ListItem,
    Tree,
    TreeItem,
    Grid,
    GridCell,
    Menu,
    MenuItem,
    MenuBar,
    Tab,
    TabPanel,
    Dialog,
    Alert,
    ProgressBar,
    Separator,
    ScrollBar,
    Image,
    Link,
};

enum class LabelSource : std::uint8_t {
    None = 0,      // 无名字（必须 hit=none）
    Text,          // 控件自身文本
    Value,         // 当前值
    ChildrenText,  // 子件文本拼接
};

[[nodiscard]] constexpr const char* role_name(Role r) noexcept {
    switch (r) {
        case Role::None: return "none";
        case Role::Generic: return "generic";
        case Role::Group: return "group";
        case Role::Button: return "button";
        case Role::ToggleButton: return "toggle-button";
        case Role::Checkbox: return "checkbox";
        case Role::Radio: return "radio";
        case Role::Switch: return "switch";
        case Role::TextBox: return "text-box";
        case Role::SearchBox: return "search-box";
        case Role::List: return "list";
        case Role::ListItem: return "list-item";
        case Role::Tree: return "tree";
        case Role::TreeItem: return "tree-item";
        case Role::Grid: return "grid";
        case Role::GridCell: return "grid-cell";
        case Role::Menu: return "menu";
        case Role::MenuItem: return "menu-item";
        case Role::MenuBar: return "menu-bar";
        case Role::Tab: return "tab";
        case Role::TabPanel: return "tab-panel";
        case Role::Dialog: return "dialog";
        case Role::Alert: return "alert";
        case Role::ProgressBar: return "progress-bar";
        case Role::Separator: return "separator";
        case Role::ScrollBar: return "scroll-bar";
        case Role::Image: return "image";
        case Role::Link: return "link";
        default: return "unknown";
    }
}

[[nodiscard]] constexpr const char* label_source_name(LabelSource s) noexcept {
    switch (s) {
        case LabelSource::Text: return "text";
        case LabelSource::Value: return "value";
        case LabelSource::ChildrenText: return "children-text";
        case LabelSource::None:
        default: return "none";
    }
}

// 装饰性内容（分隔线、背景、图标）必须同时满足：role 无名字 + hit=none。
[[nodiscard]] constexpr bool is_decorative(Role r, LabelSource s) noexcept {
    return r != Role::None && s == LabelSource::None;
}

}  // namespace termchart::widget

#endif  // TERMCHART_WIDGET_ROLE_HPP
