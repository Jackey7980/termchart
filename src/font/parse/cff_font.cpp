// cff_font.cpp —— CFF 表解析 + Type2 CharString 解释 + 共享光栅化
#include "src/font/parse/cff_font.hpp"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

#include "src/font/parse/cff_common.hpp"
#include "src/font/parse/charstring_vm.hpp"
#include "src/font/parse/glyph_rasterizer.hpp"
#include "src/font/parse/variation_font.hpp"

namespace termchart::font::parse::detail {
namespace {

constexpr std::uint32_t kCffTag = 0x43464620u;  // 'CFF '
constexpr std::uint32_t kCff2Tag = 0x43464632u; // 'CFF2'

// 跨 subr 共享的解释器预算：步数与 hint stem 计数不能被递归重置。
struct InterpretContext {
    std::size_t steps = 0;
    int stems = 0;
    std::uint32_t vsindex = 0;
};

void push_point(std::vector<std::vector<Point>>& contours, double x, double y_up) noexcept {
    if (contours.empty()) {
        contours.emplace_back();
    }
    contours.back().push_back(Point{x, -y_up});
}

void append_line(std::vector<std::vector<Point>>& contours, double x, double y) noexcept {
    push_point(contours, x, y);
}

void append_cubic(std::vector<std::vector<Point>>& contours, double x0, double y0, double cx1,
                  double cy1, double cx2, double cy2, double x3, double y3,
                  int depth = 0) noexcept {
    const double dx = x3 - x0;
    const double dy = y3 - y0;
    const double len = std::sqrt(dx * dx + dy * dy);
    const double d1 = len > 0.0 ? std::abs(dx * (cy1 - y0) - dy * (cx1 - x0)) / len : 0.0;
    const double d2 = len > 0.0 ? std::abs(dx * (cy2 - y0) - dy * (cx2 - x0)) / len : 0.0;
    if (depth >= 12 || (d1 <= 1.0 && d2 <= 1.0)) {
        push_point(contours, x3, y3);
        return;
    }
    const double ax = (x0 + cx1) / 2.0, ay = (y0 + cy1) / 2.0;
    const double bx = (cx1 + cx2) / 2.0, by = (cy1 + cy2) / 2.0;
    const double cx = (cx2 + x3) / 2.0, cy = (cy2 + y3) / 2.0;
    const double mx = (ax + bx) / 2.0, my = (ay + by) / 2.0;
    const double nx = (bx + cx) / 2.0, ny = (by + cy) / 2.0;
    const double px = (mx + nx) / 2.0, py = (my + ny) / 2.0;
    append_cubic(contours, x0, y0, ax, ay, mx, my, px, py, depth + 1);
    append_cubic(contours, px, py, nx, ny, cx, cy, x3, y3, depth + 1);
}

// 曲线收集器：保留原始贝塞尔段（y 向上，字体单位），与展平输出并行收集。
struct CurveSink {
    GlyphCurve* curve = nullptr;
    bool open = false;
};

void curve_close(CurveSink& sink) noexcept {
    if (sink.curve == nullptr || !sink.open || sink.curve->contours.empty()) {
        return;
    }
    CurveSegment close;
    close.kind = CurveSegmentKind::Close;
    sink.curve->contours.back().segments.push_back(close);
    sink.open = false;
}

void curve_move(CurveSink& sink, double x, double y) noexcept {
    if (sink.curve == nullptr) {
        return;
    }
    curve_close(sink);
    CurveContour contour;
    CurveSegment move;
    move.kind = CurveSegmentKind::Move;
    move.x = x;
    move.y = y;
    contour.segments.push_back(move);
    sink.curve->contours.push_back(std::move(contour));
    sink.open = true;
}

void curve_ensure_open(CurveSink& sink, double x, double y) noexcept {
    if (sink.curve != nullptr && !sink.open) {
        curve_move(sink, x, y);
    }
}

void curve_line(CurveSink& sink, double px, double py, double x, double y) noexcept {
    if (sink.curve == nullptr) {
        return;
    }
    curve_ensure_open(sink, px, py);
    CurveSegment line;
    line.kind = CurveSegmentKind::Line;
    line.x = x;
    line.y = y;
    sink.curve->contours.back().segments.push_back(line);
}

void curve_cubic(CurveSink& sink, double px, double py, double cx1, double cy1, double cx2,
                 double cy2, double x, double y) noexcept {
    if (sink.curve == nullptr) {
        return;
    }
    curve_ensure_open(sink, px, py);
    CurveSegment cubic;
    cubic.kind = CurveSegmentKind::Cubic;
    cubic.x1 = cx1;
    cubic.y1 = cy1;
    cubic.x2 = cx2;
    cubic.y2 = cy2;
    cubic.x = x;
    cubic.y = y;
    sink.curve->contours.back().segments.push_back(cubic);
}

// 解释器状态跨递归共享：当前点与曲线收集器必须在 callsubr/callgsubr 间延续。
struct InterpretState {
    double x = 0.0;
    double y = 0.0;
    CurveSink sink;
};

bool interpret(const std::vector<std::uint8_t>& cs,
               const std::vector<std::vector<std::uint8_t>>& local_subrs,
               const std::vector<std::vector<std::uint8_t>>& global_subrs,
               std::vector<std::vector<Point>>& out, InterpretContext& ctx,
               bool cff2 = false, const ItemVariationStore* var_store = nullptr,
               const std::vector<double>* coords = nullptr, int depth = 0,
               InterpretState* state = nullptr) noexcept {
    if (depth > kMaxSubrDepth) {
        return false;
    }
    InterpretState local_state;
    InterpretState& st = state != nullptr ? *state : local_state;
    double& x = st.x;
    double& y = st.y;
    std::vector<double> stack;
    const auto pop = [&]() -> double {
        if (stack.empty()) return 0.0;
        const double v = stack.back();
        stack.pop_back();
        return v;
    };
    const auto emit_cubic = [&](double x0, double y0, double cx1, double cy1, double cx2,
                                double cy2, double x3, double y3) {
        append_cubic(out, x0, y0, cx1, cy1, cx2, cy2, x3, y3);
        curve_cubic(st.sink, x0, y0, cx1, cy1, cx2, cy2, x3, y3);
        x = x3;
        y = y3;
    };
    const auto emit_line = [&](double dx, double dy) {
        const double px = x, py = y;
        x += dx;
        y += dy;
        append_line(out, x, y);
        curve_line(st.sink, px, py, x, y);
    };
    std::size_t pos = 0;
    while (pos < cs.size()) {
        if (++ctx.steps > kMaxInstructions) {
            return false;
        }
        const std::uint8_t b = cs[pos++];
        if (b == 12) {
            if (pos >= cs.size()) return false;
            const std::uint8_t sub = cs[pos++];
            switch (sub) {
                case 34: {  // hflex：两条水平三次曲线
                    if (stack.size() != 7) return false;
                    const double dx1 = stack[0], dx2 = stack[1], dy2 = stack[2], dx3 = stack[3];
                    const double dx4 = stack[4], dx5 = stack[5], dx6 = stack[6];
                    const double x0 = x, y0 = y;
                    const double e1x = x0 + dx1 + dx2 + dx3;
                    const double e1y = y0 + dy2;
                    emit_cubic(x0, y0, x0 + dx1, y0, x0 + dx1 + dx2, y0 + dy2, e1x, e1y);
                    emit_cubic(e1x, e1y, e1x + dx4, e1y, e1x + dx4 + dx5, y0, e1x + dx4 + dx5 + dx6, y0);
                    stack.clear();
                    break;
                }
                case 35: {  // flex：两条三次曲线 + flex depth（忽略 fd）
                    if (stack.size() != 13) return false;
                    const double x0 = x, y0 = y;
                    const double c1x = x0 + stack[0], c1y = y0 + stack[1];
                    const double c2x = c1x + stack[2], c2y = c1y + stack[3];
                    const double e1x = c2x + stack[4], e1y = c2y + stack[5];
                    const double c3x = e1x + stack[6], c3y = e1y + stack[7];
                    const double c4x = c3x + stack[8], c4y = c3y + stack[9];
                    const double e2x = c4x + stack[10], e2y = c4y + stack[11];
                    emit_cubic(x0, y0, c1x, c1y, c2x, c2y, e1x, e1y);
                    emit_cubic(e1x, e1y, c3x, c3y, c4x, c4y, e2x, e2y);
                    stack.clear();
                    break;
                }
                case 36: {  // hflex1：两条三次曲线，首尾为水平切线，终点回到起始 y
                    if (stack.size() != 9) return false;
                    const double x0 = x, y0 = y;
                    const double dx1 = stack[0], dy1 = stack[1], dx2 = stack[2], dy2 = stack[3];
                    const double dx3 = stack[4], dx4 = stack[5], dx5 = stack[6], dy5 = stack[7];
                    const double dx6 = stack[8];
                    const double c1x = x0 + dx1, c1y = y0 + dy1;
                    const double c2x = c1x + dx2, c2y = c1y + dy2;
                    const double e1x = c2x + dx3, e1y = c2y;
                    const double c3x = e1x + dx4, c3y = e1y;
                    const double c4x = c3x + dx5, c4y = c3y + dy5;
                    const double e2x = c4x + dx6;
                    emit_cubic(x0, y0, c1x, c1y, c2x, c2y, e1x, e1y);
                    emit_cubic(e1x, e1y, c3x, c3y, c4x, c4y, e2x, y0);
                    stack.clear();
                    break;
                }
                case 37: {  // flex1：两条三次曲线，末点在较大位移轴上由 d6 决定
                    if (stack.size() != 11) return false;
                    const double x0 = x, y0 = y;
                    const double dx1 = stack[0], dy1 = stack[1], dx2 = stack[2], dy2 = stack[3];
                    const double dx3 = stack[4], dy3 = stack[5], dx4 = stack[6], dy4 = stack[7];
                    const double dx5 = stack[8], dy5 = stack[9], d6 = stack[10];
                    const double c1x = x0 + dx1, c1y = y0 + dy1;
                    const double c2x = c1x + dx2, c2y = c1y + dy2;
                    const double e1x = c2x + dx3, e1y = c2y + dy3;
                    const double c3x = e1x + dx4, c3y = e1y + dy4;
                    const double c4x = c3x + dx5, c4y = c3y + dy5;
                    const double dx = dx1 + dx2 + dx3 + dx4 + dx5;
                    const double dy = dy1 + dy2 + dy3 + dy4 + dy5;
                    double e2x = x0, e2y = y0;
                    if (std::abs(dx) > std::abs(dy)) {
                        e2x = c4x + d6;
                        e2y = y0;
                    } else {
                        e2x = x0;
                        e2y = c4y + d6;
                    }
                    emit_cubic(x0, y0, c1x, c1y, c2x, c2y, e1x, e1y);
                    emit_cubic(e1x, e1y, c3x, c3y, c4x, c4y, e2x, e2y);
                    stack.clear();
                    break;
                }
                default:
                    return false;  // 其余双字节算子（and/or/dotsection 等）暂不支持。
            }
            continue;
        }
        if (b <= 21) {
            switch (b) {
                case 1: case 3: case 18: case 23:  // stem hints：只计数、不执行
                    ctx.stems += static_cast<int>(stack.size() / 2);
                    stack.clear();
                    break;
                case 4: {  // vmoveto
                    if (stack.size() == 1) stack.clear();
                    y += pop();
                    if (!out.empty() && out.back().size() < 2) out.pop_back();
                    out.emplace_back();
                    push_point(out, x, y);
                    curve_move(st.sink, x, y);
                    break;
                }
                case 5:  // rlineto：操作数按 (dx,dy) 顺序自栈底取
                    for (std::size_t i = 0; i + 1 < stack.size(); i += 2) {
                        const double px = x;
                        const double py = y;
                        x += stack[i];
                        y += stack[i + 1];
                        append_line(out, x, y);
                        curve_line(st.sink, px, py, x, y);
                    }
                    stack.clear();
                    break;
                case 6:  // hlineto
                    for (std::size_t i = 0; i < stack.size(); ++i) {
                        const double px = x;
                        const double py = y;
                        if (i % 2 == 0) x += stack[i]; else y += stack[i];
                        append_line(out, x, y);
                        curve_line(st.sink, px, py, x, y);
                    }
                    stack.clear();
                    break;
                case 7:  // vlineto
                    for (std::size_t i = 0; i < stack.size(); ++i) {
                        const double px = x;
                        const double py = y;
                        if (i % 2 == 0) y += stack[i]; else x += stack[i];
                        append_line(out, x, y);
                        curve_line(st.sink, px, py, x, y);
                    }
                    stack.clear();
                    break;
                case 8: {  // rrcurveto：多组按栈底到栈顶顺序依次应用
                    for (std::size_t i = 0; i + 5 < stack.size(); i += 6) {
                        const double x0 = x, y0 = y;
                        const double dx1 = stack[i], dy1 = stack[i + 1];
                        const double dx2 = stack[i + 2], dy2 = stack[i + 3];
                        const double dx3 = stack[i + 4], dy3 = stack[i + 5];
                        const double c1x = x0 + dx1, c1y = y0 + dy1;
                        const double c2x = c1x + dx2, c2y = c1y + dy2;
                        emit_cubic(x0, y0, c1x, c1y, c2x, c2y, c2x + dx3, c2y + dy3);
                    }
                    stack.clear();
                    break;
                }
                case 24: {  // rcurveline：若干三次曲线后接一条直线
                    if (stack.size() < 8) return false;
                    std::size_t i = 0;
                    while (stack.size() - i >= 8) {
                        const double x0 = x, y0 = y;
                        const double dx1 = stack[i], dy1 = stack[i + 1];
                        const double dx2 = stack[i + 2], dy2 = stack[i + 3];
                        const double dx3 = stack[i + 4], dy3 = stack[i + 5];
                        i += 6;
                        const double c1x = x0 + dx1, c1y = y0 + dy1;
                        const double c2x = c1x + dx2, c2y = c1y + dy2;
                        emit_cubic(x0, y0, c1x, c1y, c2x, c2y, c2x + dx3, c2y + dy3);
                    }
                    emit_line(stack[i], stack[i + 1]);
                    stack.clear();
                    break;
                }
                case 25: {  // rlinecurve：若干直线后接一条三次曲线
                    if (stack.size() < 8) return false;
                    std::size_t i = 0;
                    while (stack.size() - i >= 8) {
                        emit_line(stack[i], stack[i + 1]);
                        i += 2;
                    }
                    const double x0 = x, y0 = y;
                    const double dx1 = stack[i], dy1 = stack[i + 1];
                    const double dx2 = stack[i + 2], dy2 = stack[i + 3];
                    const double dx3 = stack[i + 4], dy3 = stack[i + 5];
                    const double c1x = x0 + dx1, c1y = y0 + dy1;
                    const double c2x = c1x + dx2, c2y = c1y + dy2;
                    emit_cubic(x0, y0, c1x, c1y, c2x, c2y, c2x + dx3, c2y + dy3);
                    stack.clear();
                    break;
                }
                case 26: {  // vvcurveto：可选首 dx1，其后 {dya dxb dyb dyc}+
                    std::size_t i = 0;
                    double dx1 = 0.0;
                    if (stack.size() % 4 == 1) {
                        dx1 = stack[0];
                        i = 1;
                    }
                    for (; i + 3 < stack.size(); i += 4) {
                        const double x0 = x, y0 = y;
                        const double c1x = x0 + dx1, c1y = y0 + stack[i];
                        const double c2x = c1x + stack[i + 1], c2y = c1y + stack[i + 2];
                        emit_cubic(x0, y0, c1x, c1y, c2x, c2y, c2x, c2y + stack[i + 3]);
                        dx1 = 0.0;
                    }
                    stack.clear();
                    break;
                }
                case 27: {  // hhcurveto：可选首 dy1，其后 {dxa dxb dyb dxc}+
                    std::size_t i = 0;
                    double dy1 = 0.0;
                    if (stack.size() % 4 == 1) {
                        dy1 = stack[0];
                        i = 1;
                    }
                    for (; i + 3 < stack.size(); i += 4) {
                        const double x0 = x, y0 = y;
                        const double c1x = x0 + stack[i], c1y = y0 + dy1;
                        const double c2x = c1x + stack[i + 1], c2y = c1y + stack[i + 2];
                        emit_cubic(x0, y0, c1x, c1y, c2x, c2y, c2x + stack[i + 3], c2y);
                        dy1 = 0.0;
                    }
                    stack.clear();
                    break;
                }
                case 30:
                case 31: {  // vhcurveto / hvcurveto：水平与垂直曲线交替，末尾可带额外分量
                    std::size_t n = stack.size() & ~static_cast<std::size_t>(2);
                    if (n < 4) return false;
                    bool horizontal = (b == 31);
                    std::size_t i = 0;
                    while (n >= 4) {
                        n -= 4;
                        const double x0 = x, y0 = y;
                        if (horizontal) {
                            const double c1x = x0 + stack[i], c1y = y0;
                            const double c2x = c1x + stack[i + 1], c2y = c1y + stack[i + 2];
                            double ex = c2x, ey = c2y + stack[i + 3];
                            if (n == 1) ex += stack[i + 4];
                            emit_cubic(x0, y0, c1x, c1y, c2x, c2y, ex, ey);
                        } else {
                            const double c1x = x0, c1y = y0 + stack[i];
                            const double c2x = c1x + stack[i + 1], c2y = c1y + stack[i + 2];
                            double ex = c2x + stack[i + 3], ey = c2y;
                            if (n == 1) ey += stack[i + 4];
                            emit_cubic(x0, y0, c1x, c1y, c2x, c2y, ex, ey);
                        }
                        i += 4;
                        horizontal = !horizontal;
                    }
                    stack.clear();
                    break;
                }
                case 10: {  // callsubr
                    const int idx = static_cast<int>(pop()) + subr_bias(local_subrs.size());
                    if (idx < 0 || static_cast<std::size_t>(idx) >= local_subrs.size()) return false;
                    if (!interpret(local_subrs[static_cast<std::size_t>(idx)], local_subrs, global_subrs, out, ctx, cff2,
                                   var_store, coords, depth + 1, &st)) return false;
                    break;
                }
                case 11:
                    return true;
                case 14:  // endchar；4/5 个操作数是旧 seac 组合字形，本层不静默吞掉
                    if (stack.size() == 4 || stack.size() == 5) {
                        return false;
                    }
                    curve_close(st.sink);
                    return true;
                case 15:  // CFF2 vsindex
                    if (!cff2) return false;
                    ctx.vsindex = static_cast<std::uint32_t>(pop());
                    stack.clear();
                    if (var_store == nullptr || ctx.vsindex >= var_store->data_count()) return false;
                    break;
                case 16: {  // CFF2 blend
                    if (!cff2 || var_store == nullptr || coords == nullptr) return false;
                    const int n = static_cast<int>(pop());
                    if (n <= 0 || n > 512) return false;
                    std::vector<double> scalars;
                    if (!var_store->scalars(ctx.vsindex, *coords, scalars)) return false;
                    const std::size_t k = scalars.size();
                    const std::size_t need = static_cast<std::size_t>(n) * (k + 1);
                    if (stack.size() < need) return false;
                    const std::size_t start = stack.size() - need;
                    std::vector<double> blended;
                    blended.reserve(static_cast<std::size_t>(n));
                    for (int i = 0; i < n; ++i) {
                        double value = stack[start + static_cast<std::size_t>(i)];
                        for (std::size_t j = 0; j < k; ++j) {
                            value += scalars[j] * stack[start + static_cast<std::size_t>(n) +
                                                        static_cast<std::size_t>(i) * k + j];
                        }
                        blended.push_back(value);
                    }
                    stack.resize(start);
                    stack.insert(stack.end(), blended.begin(), blended.end());
                    break;
                }
                case 19: case 20: {  // hintmask / cntrmask
                    stack.clear();
                    const std::size_t bytes = static_cast<std::size_t>((ctx.stems + 7) / 8);
                    if (bytes > cs.size() - pos) return false;
                    pos += bytes;
                    break;
                }
                case 21: {  // rmoveto
                    if (stack.size() == 3) stack.erase(stack.begin());
                    const double dy = pop(), dx = pop();
                    x += dx; y += dy;
                    if (!out.empty() && out.back().size() < 2) out.pop_back();
                    out.emplace_back();
                    push_point(out, x, y);
                    curve_move(st.sink, x, y);
                    break;
                }
                case 22: {  // hmoveto
                    if (stack.size() == 2) stack.erase(stack.begin());
                    x += pop();
                    if (!out.empty() && out.back().size() < 2) out.pop_back();
                    out.emplace_back();
                    push_point(out, x, y);
                    curve_move(st.sink, x, y);
                    break;
                }
                case 29: {  // callgsubr
                    const int idx = static_cast<int>(pop()) + subr_bias(global_subrs.size());
                    if (idx < 0 || static_cast<std::size_t>(idx) >= global_subrs.size()) return false;
                    if (!interpret(global_subrs[static_cast<std::size_t>(idx)], local_subrs, global_subrs, out, ctx, cff2,
                                   var_store, coords, depth + 1, &st)) return false;
                    break;
                }
                default:
                    return false;  // flex/hvcurveto 等未实现算子，明确 Unsupported。
            }
            continue;
        }
        double value = 0.0;
        std::size_t operand_pos = pos - 1;
        if (!read_number(cs.data(), cs.size(), operand_pos, value)) {
            return false;
        }
        pos = operand_pos;
        if (stack.size() >= (cff2 ? 513u : kMaxOperandStack)) {
            return false;
        }
        stack.push_back(value);
    }
    return true;
}

}  // namespace

CffBackend::CffBackend(SfntReader reader, const LoadOptions& options) noexcept
    : reader_(std::move(reader)) {
    const SfntTable table = reader_.has(kCffTag) ? reader_.table(kCffTag) : reader_.table(kCff2Tag);
    if (!table.valid() || table.length < 4) {
        error_ = ErrorCode::Unsupported;
        return;
    }
    const std::uint8_t* d = table.data;
    const std::size_t size = table.length;
    if (reader_.has(kCff2Tag)) {
        cff2_ = true;
        if (size < 5 || d[0] != 2 || d[2] != 5) {
            error_ = ErrorCode::ParseError;
            return;
        }
        const std::size_t top_size = rd16(d + 3);
        const std::size_t globals_off = 5 + top_size;
        if (globals_off > size) {
            error_ = ErrorCode::ParseError;
            return;
        }
        auto top_dict = parse_dict(d + 5, top_size);
        if (!top_dict) {
            error_ = top_dict.error();
            return;
        }
        double charstrings_off = 0.0;
        double fdarray_off = 0.0;
        double fdselect_off = 0.0;
        double varstore_off = 0.0;
        if (!dict_value(*top_dict, 17, 0, charstrings_off) ||
            !dict_value(*top_dict, 1236, 0, fdarray_off)) {
            error_ = ErrorCode::ParseError;
            return;
        }
        const bool has_fdselect = dict_value(*top_dict, 1237, 0, fdselect_off);
        const bool has_varstore = dict_value(*top_dict, 24, 0, varstore_off);
        auto globals_index = parse_index_cff2(d, size, globals_off);
        auto charstrings_index = parse_index_cff2(d, size, static_cast<std::size_t>(charstrings_off));
        auto fd_index = parse_index_cff2(d, size, static_cast<std::size_t>(fdarray_off));
        if (!globals_index || !charstrings_index || !fd_index || fd_index->items.empty()) {
            error_ = ErrorCode::ParseError;
            return;
        }
        for (const auto& item : charstrings_index->items) {
            charstrings_.push_back(std::vector<std::uint8_t>(d + item.offset, d + item.offset + item.length));
        }
        for (const auto& item : globals_index->items) {
            global_subrs_.push_back(std::vector<std::uint8_t>(d + item.offset, d + item.offset + item.length));
        }
        for (const auto& item : fd_index->items) {
            auto fd_dict = parse_dict(d + item.offset, item.length);
            if (!fd_dict) {
                error_ = fd_dict.error();
                return;
            }
            double psize = 0.0;
            double poff = 0.0;
            std::vector<std::vector<std::uint8_t>> subs;
            std::uint32_t fd_vsindex = 0;
            if (dict_value(*fd_dict, 18, 0, psize) && dict_value(*fd_dict, 18, 1, poff)) {
                const std::size_t off = static_cast<std::size_t>(poff);
                const std::size_t len = static_cast<std::size_t>(psize);
                if (off > size || len > size - off) {
                    error_ = ErrorCode::ParseError;
                    return;
                }
                auto priv = parse_dict(d + off, len);
                if (!priv) {
                    error_ = priv.error();
                    return;
                }
                double subrs_off = 0.0;
                if (dict_value(*priv, 19, 0, subrs_off)) {
                    auto subrs_index = parse_index_cff2(d + off, len, static_cast<std::size_t>(subrs_off));
                    if (!subrs_index) {
                        error_ = subrs_index.error();
                        return;
                    }
                    for (const auto& s : subrs_index->items) {
                        subs.push_back(std::vector<std::uint8_t>(d + off + s.offset,
                                                                 d + off + s.offset + s.length));
                    }
                }
                double vi = 0.0;
                if (dict_value(*priv, 22, 0, vi)) {
                    fd_vsindex = static_cast<std::uint32_t>(vi);
                }
            }
            local_subrs_.push_back(std::move(subs));
            fd_vsindex_.push_back(fd_vsindex);
        }
        if (has_fdselect) {
            if (!parse_fd_select(d, size, static_cast<std::size_t>(fdselect_off),
                                 reader_.glyph_count(), fd_select_) ||
                fd_select_.size() != reader_.glyph_count()) {
                error_ = ErrorCode::ParseError;
                return;
            }
            for (std::uint8_t fd : fd_select_) {
                if (fd >= local_subrs_.size()) {
                    error_ = ErrorCode::OutOfRange;
                    return;
                }
            }
        } else {
            fd_select_.assign(reader_.glyph_count(), 0);
        }
        if (has_varstore) {
            const std::size_t off = static_cast<std::size_t>(varstore_off);
            if (off + 2 > size) {
                error_ = ErrorCode::ParseError;
                return;
            }
            const std::size_t len = rd16(d + off);
            if (off + 2 + len > size) {
                error_ = ErrorCode::ParseError;
                return;
            }
            std::size_t consumed = 0;
            auto parsed = ItemVariationStore::parse(d + off + 2, len, consumed);
            if (!parsed) {
                error_ = parsed.error();
                return;
            }
            var_store_ = std::move(*parsed);
            auto variation = VariationStore::load(reader_, options);
            if (!variation) {
                error_ = variation.error();
                return;
            }
            coords_ = variation->coords();
        }
        valid_ = true;
        identity_ = next_backend_identity();
        return;
    }
    const std::size_t hdr = d[2];
    if (hdr < 4 || hdr > size) {
        error_ = ErrorCode::ParseError;
        return;
    }
    auto names = parse_index(d, size, hdr);
    if (!names) {
        error_ = names.error();
        return;
    }
    auto tops = parse_index(d, size, names->next);
    if (!tops) {
        error_ = tops.error();
        return;
    }
    auto strings = parse_index(d, size, tops->next);
    if (!strings) {
        error_ = strings.error();
        return;
    }
    auto globals_index = parse_index(d, size, strings->next);
    if (!globals_index) {
        error_ = globals_index.error();
        return;
    }
    if (tops->items.empty()) {
        error_ = ErrorCode::ParseError;
        return;
    }
    auto top_dict = parse_dict(d + tops->items[0].offset, tops->items[0].length);
    if (!top_dict) {
        error_ = top_dict.error();
        return;
    }
    double charstrings_off = 0.0;
    if (!dict_value(*top_dict, 17, 0, charstrings_off)) {
        error_ = ErrorCode::ParseError;
        return;
    }
    auto charstrings_index = parse_index(d, size, static_cast<std::size_t>(charstrings_off));
    if (!charstrings_index) {
        error_ = ErrorCode::ParseError;
        return;
    }
    for (const auto& item : charstrings_index->items) {
        charstrings_.push_back(std::vector<std::uint8_t>(d + item.offset, d + item.offset + item.length));
    }
    for (const auto& item : globals_index->items) {
        global_subrs_.push_back(std::vector<std::uint8_t>(d + item.offset, d + item.offset + item.length));
    }
    const auto parse_private_subrs = [&](double psize, double poff,
                                         std::vector<std::vector<std::uint8_t>>& subs) -> bool {
        if (psize < 0.0 || poff < 0.0) {
            return false;
        }
        const std::size_t off = static_cast<std::size_t>(poff);
        const std::size_t len = static_cast<std::size_t>(psize);
        if (off > size || len > size - off) {
            return false;
        }
        auto priv = parse_dict(d + off, len);
        if (!priv) {
            return false;
        }
        double subrs_off = 0.0;
        if (dict_value(*priv, 19, 0, subrs_off)) {
            // Local Subrs INDEX 位于 Private DICT 之后，上界必须是整个 CFF 表剩余空间。
            auto subrs_index = parse_index(d + off, size - off, static_cast<std::size_t>(subrs_off));
            if (!subrs_index) {
                return false;
            }
            for (const auto& item : subrs_index->items) {
                subs.push_back(std::vector<std::uint8_t>(d + off + item.offset,
                                                         d + off + item.offset + item.length));
            }
        }
        return true;
    };

    double ros = 0.0;
    double fdarray_off = 0.0;
    double fdselect_off = 0.0;
    const bool has_ros = dict_value(*top_dict, 1230 /* ROS = 12 30 */, 0, ros);
    const bool has_fd = dict_value(*top_dict, 1236 /* FDArray */, 0, fdarray_off) &&
                        dict_value(*top_dict, 1237 /* FDSelect */, 0, fdselect_off);
    if (has_ros && has_fd) {
        cid_keyed_ = true;
        auto fd_index = parse_index(d, size, static_cast<std::size_t>(fdarray_off));
        if (!fd_index) {
            error_ = fd_index.error();
            return;
        }
        local_subrs_.clear();
        for (const auto& item : fd_index->items) {
            auto fd_dict = parse_dict(d + item.offset, item.length);
            if (!fd_dict) {
                error_ = fd_dict.error();
                return;
            }
            std::vector<std::vector<std::uint8_t>> subs;
            double psize = 0.0;
            double poff = 0.0;
            if (dict_value(*fd_dict, 18, 0, psize) && dict_value(*fd_dict, 18, 1, poff)) {
                if (!parse_private_subrs(psize, poff, subs)) {
                    error_ = ErrorCode::ParseError;
                    return;
                }
            }
            local_subrs_.push_back(std::move(subs));
        }
        const bool fd_select_ok = parse_fd_select(d, size, static_cast<std::size_t>(fdselect_off),
                                                  reader_.glyph_count(), fd_select_);
        if (local_subrs_.empty() || !fd_select_ok ||
            fd_select_.size() != reader_.glyph_count()) {
            error_ = ErrorCode::ParseError;
            return;
        }
        for (std::uint8_t fd : fd_select_) {
            if (fd >= local_subrs_.size()) {
                error_ = ErrorCode::OutOfRange;
                return;
            }
        }
    } else {
        double private_size = 0.0;
        double private_off = 0.0;
        if (dict_value(*top_dict, 18, 0, private_size) &&
            dict_value(*top_dict, 18, 1, private_off)) {
            std::vector<std::vector<std::uint8_t>> subs;
            if (!parse_private_subrs(private_size, private_off, subs)) {
                error_ = ErrorCode::ParseError;
                return;
            }
            local_subrs_.push_back(std::move(subs));
        }
    }
    if (local_subrs_.empty()) {
        local_subrs_.emplace_back();
    }
    valid_ = true;
    identity_ = next_backend_identity();
}

TtfMetrics CffBackend::metrics(double pixel_size) const noexcept {
    if (!valid_ || !(pixel_size > 0.0)) {
        return TtfMetrics{};
    }
    const TtfMetrics em = reader_.metrics();
    const double s = pixel_size / reader_.units_per_em();
    return TtfMetrics{em.ascent * s, em.descent * s, em.line_gap * s};
}

Result<std::vector<std::vector<Point>>> CffBackend::contours(std::uint16_t glyph) const noexcept {
    if (!valid_) {
        return Unexpected<ErrorCode>(ErrorCode::NotInitialized);
    }
    const auto cached = outline_cache_.find(glyph);
    if (cached != outline_cache_.end()) {
        return cached->second;
    }
    if (glyph >= charstrings_.size()) {
        return Unexpected<ErrorCode>(ErrorCode::OutOfRange);
    }
    const std::size_t fd = fd_select_.empty() ? 0 : (glyph < fd_select_.size() ? fd_select_[glyph] : 0);
    if (fd >= local_subrs_.size()) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    std::vector<std::vector<Point>> out;
    InterpretContext ctx;
    if (cff2_) {
        ctx.vsindex = fd < fd_vsindex_.size() ? fd_vsindex_[fd] : 0;
    }
    if (!interpret(charstrings_[glyph], local_subrs_[fd], global_subrs_, out, ctx, cff2_,
                   cff2_ ? &var_store_ : nullptr, cff2_ ? &coords_ : nullptr)) {
        return Unexpected<ErrorCode>(ErrorCode::Unsupported);
    }
    for (auto& contour : out) {
        if (contour.size() < 2) {
            contour.clear();
        }
    }
    out.erase(std::remove_if(out.begin(), out.end(),
                             [](const std::vector<Point>& c) { return c.empty(); }),
              out.end());
    // 非空 CharString 却零轮廓：几乎总是 seac / 未实现算子被静默吞掉。
    // 宁可 Unsupported 也不要假装空格，避免"加载成功但整页空白"。
    if (!charstrings_[glyph].empty() && out.empty()) {
        return Unexpected<ErrorCode>(ErrorCode::Unsupported);
    }
    outline_cache_[glyph] = out;
    return out;
}

Result<GlyphCurve> CffBackend::outline_curve(std::uint16_t glyph) const noexcept {
    if (!valid_) {
        return Unexpected<ErrorCode>(ErrorCode::NotInitialized);
    }
    if (glyph >= charstrings_.size()) {
        return Unexpected<ErrorCode>(ErrorCode::OutOfRange);
    }
    const std::size_t fd = fd_select_.empty() ? 0 : (glyph < fd_select_.size() ? fd_select_[glyph] : 0);
    if (fd >= local_subrs_.size()) {
        return Unexpected<ErrorCode>(ErrorCode::ParseError);
    }
    std::vector<std::vector<Point>> flat;
    InterpretContext ctx;
    if (cff2_) {
        ctx.vsindex = fd < fd_vsindex_.size() ? fd_vsindex_[fd] : 0;
    }
    GlyphCurve curve;
    InterpretState st;
    st.sink.curve = &curve;
    if (!interpret(charstrings_[glyph], local_subrs_[fd], global_subrs_, flat, ctx, cff2_,
                   cff2_ ? &var_store_ : nullptr, cff2_ ? &coords_ : nullptr, 0, &st)) {
        return Unexpected<ErrorCode>(ErrorCode::Unsupported);
    }
    curve_close(st.sink);
    curve.contours.erase(
        std::remove_if(curve.contours.begin(), curve.contours.end(),
                       [](const CurveContour& c) {
                           for (const auto& seg : c.segments) {
                               if (seg.kind == CurveSegmentKind::Line ||
                                   seg.kind == CurveSegmentKind::Quadratic ||
                                   seg.kind == CurveSegmentKind::Cubic) {
                                   return false;
                               }
                           }
                           return true;
                       }),
        curve.contours.end());
    return curve;
}

Result<TtfGlyph> CffBackend::glyph(char32_t cp, double pixel_size) const noexcept {
    return glyph_id(glyph_index(cp), pixel_size);
}

Result<TtfGlyph> CffBackend::glyph_id(std::uint16_t gid, double pixel_size) const noexcept {
    const std::uint64_t key = (static_cast<std::uint64_t>(gid) << 32) |
                              (static_cast<std::uint64_t>(static_cast<std::uint32_t>(pixel_size * 4.0 + 0.5)));
    const auto cached = bitmap_cache_.find(key);
    if (cached != bitmap_cache_.end()) {
        return cached->second;
    }
    auto path = contours(gid);
    if (!path) {
        return Unexpected<ErrorCode>(path.error());
    }
    const double s = valid_ && pixel_size > 0.0 ? pixel_size / reader_.units_per_em() : 0.0;
    const double advance_px = static_cast<double>(advance_units(gid)) * s;
    auto raster = rasterize_contours(*path, s > 0.0 ? s : 1.0, advance_px);
    if (!raster) {
        return raster;
    }
    bitmap_cache_[key] = *raster;
    return *raster;
}

Result<GlyphOutline> CffBackend::glyph_outline(char32_t cp, double pixel_size) const noexcept {
    return glyph_outline_id(glyph_index(cp), pixel_size);
}

Result<GlyphOutline> CffBackend::glyph_outline_id(std::uint16_t gid,
                                                  double pixel_size) const noexcept {
    auto path = contours(gid);
    if (!path) {
        return Unexpected<ErrorCode>(path.error());
    }
    GlyphOutline out;
    const double s = valid_ && pixel_size > 0.0 ? pixel_size / reader_.units_per_em() : 0.0;
    out.advance_x = static_cast<double>(advance_units(gid)) * s;
    out.contours = std::move(*path);
    for (auto& contour : out.contours) {
        for (Point& p : contour) {
            p.x *= s;
            p.y *= s;
        }
    }
    return out;
}

}  // namespace termchart::font::parse::detail
