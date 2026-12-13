// container.cpp —— 容器基类实现
#include "termchart/widget/container.hpp"

namespace termchart::widget {

Container::Container(std::string id) : Widget(std::move(id)) {}
Container::~Container() = default;

void Container::add(Widget& child) { add(&child); }

void Container::add(Widget* child) {
    if (!child) {
        return;
    }
    for (auto* c : children_) {
        if (c == child) {
            return;  // 去重
        }
    }
    children_.push_back(child);
    set_dirty();
}

bool Container::remove(Widget& child) noexcept {
    for (auto it = children_.begin(); it != children_.end(); ++it) {
        if (*it == &child) {
            children_.erase(it);
            set_dirty();
            return true;
        }
    }
    return false;
}

void Container::clear() noexcept {
    children_.clear();
    set_dirty();
}

bool Container::hit_test(Point p) const noexcept {
    if (!visible() || !enabled()) {
        return false;
    }
    for (auto* c : children_) {
        if (c && c->visible() && c->hit_test(p)) {
            return true;
        }
    }
    return bounds().contains(p);
}

std::vector<Widget*> Container::path_to_nodes(NodeHandle target) const {
    if (!target.valid()) {
        return {};
    }
    if (target == handle()) {
        return {const_cast<Container*>(this)};
    }
    // 递归由各节点自己的 path_to_nodes 完成，基类不做 RTTI——容器不需要知道
    // 子件是不是容器，`c->path_to_nodes()` 空则说明不在该子树。
    for (auto* c : children_) {
        if (!c) {
            continue;
        }
        std::vector<Widget*> sub = c->path_to_nodes(target);
        if (sub.empty()) {
            continue;
        }
        std::vector<Widget*> path;
        path.reserve(sub.size() + 1);
        path.push_back(const_cast<Container*>(this));
        path.insert(path.end(), sub.begin(), sub.end());
        return path;
    }
    return {};
}

void Container::collect_tab_stops(std::vector<TabStop>& out) const {
    Widget::collect_tab_stops(out);
    for (auto* c : children_) {
        if (c) {
            c->collect_tab_stops(out);
        }
    }
}

void Container::relayout() noexcept {
    layout();
    set_dirty(false);
    for (auto* c : children_) {
        if (c) {
            c->relayout();
        }
    }
}

}  // namespace termchart::widget
