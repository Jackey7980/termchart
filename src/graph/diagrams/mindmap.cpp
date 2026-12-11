// mindmap.cpp —— 节点-连线视图与思维导图
#include "termchart/graph/diagrams/mindmap.hpp"

#include <algorithm>
#include <cmath>
#include <map>
#include <string_view>
#include <utility>
#include <vector>

#include "termchart/canvas/canvas.hpp"
#include "termchart/graph/port.hpp"
#include "termchart/util/wcwidth.hpp"
#include "internal.hpp"

namespace termchart::graph {

namespace {

Point center_of(const Rect& box) noexcept {
    return Point{box.x + box.w / 2.0, box.y + box.h / 2.0};
}

// 弧形连线：父节点一侧伸出，拐点按**子节点登记序号**逐条外移，再横向进入子节点。
// 于是同一父节点的分支不会挤在同一条干线上（那是"梯子"），而是嵌套成扇形——
// 这才是思维导图的样子。与正交路由的差别是允许复用格子，因此不走 WireGrid。
//
// 无边框节点的 box 仍按"标签 + 左右各一格、上下各一行"量出来（`node_box_for`
// 统一这么算），标签本身在框内居中。锚到框边时距文字还隔着 1~2 格空白——
// 看起来就是"线没连上标签"。因此无边框时把锚点定到**标签自身的包围盒**，
// 再外扩一格：线正好停在文字旁边，不留空档。
Rect text_box(const Node& node) noexcept {
    const Rect box = node.box();
    const std::string_view label = node.label();
    if (label.find('\n') != std::string_view::npos) {
        return box;  // 多行标签罕见于思维导图，退回按框处理
    }
    const double w = static_cast<double>(util::display_width(label));
    // 与 draw_text 的居中口径一致：差值向下取整，不能四舍五入，否则锚点会整体
    // 偏到下一行/下一列，连线看起来和标签错开一行。
    const double x = box.x + std::floor((box.w - w) / 2.0);
    const double y = box.y + std::floor((box.h - 1.0) / 2.0);
    return Rect{x, y, w, 1.0};
}

Rect anchor_box(const Node& node, bool borderless) noexcept {
    const Rect box = borderless ? text_box(node) : node.box();
    if (!borderless) {
        return box;
    }
    return Rect{box.x - 1.0, box.y - 1.0, box.w + 2.0, box.h + 2.0};
}

void route_fan(Graph& graph, bool borderless, double canvas_w) {
    // 同一父节点同一侧的分支共用一条干线（距父框 1 格），横向段各自接到干线上。
    // 若每条边各自再外移一格，两条竖线会并排相邻，在父框入口处渲染成 `┬─┴`
    // 这种看不懂的怪相；共用干线后是一个干净的 `├` 分叉，既像思维导图的括号，
    // 也不会出现"线跑到标签旁边"的错觉。
    std::map<std::pair<NodeId, PortSide>, double> trunk;
    const auto trunk_offset = [&trunk](NodeId parent, PortSide side,
                                       double gap) -> double {
        const auto key = std::make_pair(parent, side);
        const auto it = trunk.find(key);
        if (it != trunk.end()) {
            return it->second;
        }
        // 空隙不足 2 格时（标签又长又挤）取半格，别把干线推进子节点里。
        const double offset = gap >= 2.0 ? 1.0 : std::max(0.0, std::floor(gap / 2.0));
        trunk.emplace(key, offset);
        return offset;
    };
    for (Edge& edge : graph.edges()) {
        const Node* from = graph.find(edge.from());
        const Node* to = graph.find(edge.to());
        if (from == nullptr || to == nullptr) {
            continue;
        }
        const Rect from_box = anchor_box(*from, borderless);
        const Rect to_box = anchor_box(*to, borderless);
        const PortSide leave = side_towards(center_of(from_box), center_of(to_box));
        const Point a = port_anchor(from_box, leave);
        const Point b = port_anchor(to_box, opposite(leave));
        if (leave == PortSide::East || leave == PortSide::West) {
            const bool east = leave == PortSide::East;
            const double gap = east ? (to_box.x - from_box.right())
                                    : (from_box.x - to_box.right());
            const double offset = trunk_offset(edge.from(), leave, gap);
            const double elbow_x = a.x + (east ? offset : -offset);
            edge.set_route({a, Point{elbow_x, a.y}, Point{elbow_x, b.y}, b});
        } else {
            // 两个节点在同一列（同一侧的分支之间、或子节点与父节点同列）时，
            // 直插会退化成一条贴着中线的短竖线，分不清是"一条边"还是"贯穿的
            // 网格线"——这就是「chart 与 render 之间的线看不出来」的成因。
            // 改为从两者右侧绕出去再接回来，形成一条明显的方括号（更长、可读）。
            if (std::abs(a.x - b.x) < 1.0 && std::abs(from_box.y - to_box.y) > 1.0) {
                const double x_out = std::max(from_box.right(), to_box.right()) + 3.0;
                if (x_out + 1.0 < canvas_w) {
                    const Point p0 = port_anchor(from_box, PortSide::East);
                    const Point p1 = port_anchor(to_box, PortSide::East);
                    edge.set_route({p0, Point{x_out, p0.y}, Point{x_out, p1.y}, p1});
                    continue;
                }
            }
            const bool south = leave == PortSide::South;
            const double gap = south ? (to_box.y - from_box.bottom())
                                     : (from_box.y - to_box.bottom());
            const double offset = trunk_offset(edge.from(), leave, gap);
            const double elbow_y = a.y + (south ? offset : -offset);
            edge.set_route({a, Point{a.x, elbow_y}, Point{b.x, elbow_y}, b});
        }
    }
}

}  // namespace

void render_node_link(Graph& graph, canvas::Canvas& canvas,
                      const NodeLinkOptions& opts) {
    detail::DiagramStyle style;
    style.route = opts.route;
    style.route_style = opts.route_style;
    style.shape = ShapeKind::Box;
    style.node_style = opts.node_style;
    style.edge_style = opts.edge_style;
    style.node_border = opts.node_border;
    style.arrows = opts.arrows;
    style.edge_labels = opts.edge_labels;
    style.connector = opts.connector;
    detail::draw_diagram(graph, canvas, style);
}

Rect render_mindmap(Graph& graph, canvas::Canvas& canvas, const MindmapOptions& opts) {
    if (graph.nodes().empty()) {
        return Rect{};
    }
    // 一级分支的横向距离：h_gap 是"列间距"，思维导图的读者把它当"分支线的长度"。
    // 给一个下限，免得列宽被短标签撑小后分支线只剩一两格（"线不够长"）。
    TreeOptions tree = opts.tree;
    if (opts.branch_gap > 0.0) {
        tree.layout.h_gap = std::max(tree.layout.h_gap, opts.branch_gap);
    }
    Rect bounds = layout_tree(graph, tree);

    // 整棵树在画布里居中：布局以 margin 为左上角摆放，右侧标签短时整图会挤在左上。
    // 用节点框的实测并集算边界（layout_tree 返回的矩形含预留带，不能直接当内容框）。
    if (opts.center && !graph.nodes().empty()) {
        Rect content = graph.nodes().front().box();
        for (const Node& node : graph.nodes()) {
            const Rect box = node.box();
            const double x0 = std::min(content.x, box.x);
            const double y0 = std::min(content.y, box.y);
            content = Rect{x0, y0, std::max(content.right(), box.right()) - x0,
                           std::max(content.bottom(), box.bottom()) - y0};
        }
        const double dx =
            std::floor((static_cast<double>(canvas.width()) - content.w) / 2.0 - content.x);
        const double dy =
            std::floor((static_cast<double>(canvas.height()) - content.h) / 2.0 - content.y);
        if (dx > 0.0 || dy > 0.0) {
            const double mx = std::max(0.0, dx);
            const double my = std::max(0.0, dy);
            for (const Node& node : graph.nodes()) {
                const Rect box = node.box();
                graph.find(node.id())->set_box(Rect{box.x + mx, box.y + my, box.w, box.h});
            }
            bounds = Rect{bounds.x + mx, bounds.y + my, bounds.w, bounds.h};
        }
    }

    route_fan(graph, !opts.node_border,
              static_cast<double>(canvas.width()));  // 扇形连线：同父分支错开拐点

    detail::DiagramStyle style;
    style.shape = opts.shape;
    style.node_style = opts.topic_style;
    style.edge_style = opts.branch_style;
    style.node_border = opts.node_border;
    style.arrows = false;      // 思维导图分支不带箭头
    style.edge_labels = false;
    style.connector = opts.connector;
    style.auto_route = false;  // 折线已写好，别再路由一遍
    detail::draw_diagram(graph, canvas, style);
    return bounds;
}

}  // namespace termchart::graph
