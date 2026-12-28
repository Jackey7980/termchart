// 89.cpp —— Mermaid 架构流程图示例：文本 -> AST -> Graph -> 终端

#include <cstdint>
#include <cstdio>
#include <string>
#include <string_view>

#include "termchart/api/print.hpp"
#include "termchart/api/quick.hpp"
#include "termchart/canvas/canvas.hpp"
#include "termchart/core/style.hpp"
#include "termchart/dsl/ast.hpp"
#include "termchart/dsl/mermaid.hpp"
#include "termchart/graph/diagrams/flowchart.hpp"
#include "termchart/render/renderer.hpp"
#include "termchart/term/size.hpp"

namespace {

#include <string_view>
#include "termchart/dsl/mermaid.hpp"
#include "termchart/graph/diagrams/flowchart.hpp"

constexpr std::string_view kMermaid = R"(flowchart LR
    subgraph S1[接入与交互]
        ENTRY((工作台入口))
        CLI[[CLI 模板与脚本]]
        GUIIN[GUI 画布与面板]
        CSV[(CSV 表格数据)]
        JSON[/JSON 与参数配置/]
        DSL[/Mermaid 图文本/]
        FORMULA{{公式与结构描述}}
    end

    subgraph S2[数据接入与清洗]
        SNIFF[格式嗅探与编码识别]
        CHECK{数据质量检查}
        CLEAN[缺失值插值与对齐]
        DF[(DataFrame 与 DataArray)]
        STATS[聚合分箱与时间序列]
        INGEST[统一 Ingest 适配器]
    end

    subgraph S3[语义编译与布局]
        AST[DSL 语法树解析]
        BUILD[图构建与环路检测]
        LAYOUT[分层与力导向布局]
        COORD[2D 3D 4D 坐标投影]
        AXIS[坐标轴与刻度求解]
        THEME[主题 Token 与样式表]
        SKETCH[手绘描边与装饰原语]
        IR{{Scene IR 设备无关真源}}
    end

    subgraph S4[多端渲染与导出]
        RASTER[终端字符光栅]
        BRAILLE[盲文 2x4 子像素]
        QUAD[象限与半块降级]
        PIXEL[GUI 像素与虚拟列表]
        VECTOR[SVG 与 PDF 矢量]
        BITMAP[PNG 与 WebP 位图]
        VIDEO[H.265 与 AV1 视频]
        A11Y[焦点路由与无障碍树]
    end

    subgraph S5[质量门禁与发布]
        GOLDEN[Golden 对拍与契约卡]
        DAGCHECK[22 层 DAG 依赖检查]
        CROSS[跨端语义指纹对比]
        GATE{全门禁通过}
        FIX[缺陷定位与基线重录]
        SINGLE[单头文件生成]
        PACKAGE[离线可执行发布包]
        DEMO[教学与比赛演示]
    end

    ENTRY --> CLI
    ENTRY --> GUIIN
    CLI --> CSV
    CLI --> JSON
    CLI --> DSL
    GUIIN --> FORMULA

    CSV --> INGEST
    JSON --> INGEST
    DSL --> AST
    FORMULA --> COORD

    INGEST --> SNIFF
    SNIFF --> CHECK
    CHECK -->|脏数据| CLEAN
    CHECK -->|结构完整| DF
    CLEAN --> DF
    DF --> STATS
    STATS --> COORD

    AST --> BUILD
    BUILD --> LAYOUT
    LAYOUT --> IR
    COORD --> AXIS
    AXIS --> IR
    THEME --> IR
    SKETCH --> IR

    IR --> RASTER
    IR --> PIXEL
    IR --> VECTOR
    IR --> BITMAP
    IR --> VIDEO
    IR --> A11Y

    RASTER --> BRAILLE
    RASTER --> QUAD
    BRAILLE --> GOLDEN
    QUAD --> GOLDEN
    PIXEL --> GOLDEN
    VECTOR --> GOLDEN
    BITMAP --> GOLDEN
    VIDEO --> GOLDEN
    A11Y --> CROSS

    GOLDEN --> GATE
    DAGCHECK --> GATE
    CROSS --> GATE
    GATE -->|通过| SINGLE
    SINGLE --> PACKAGE
    PACKAGE --> DEMO
    GATE -->|失败| FIX
    FIX -.-> CLEAN
    FIX -.-> LAYOUT
    FIX -.-> GOLDEN
)";

}  // namespace

int main() {
    // ── 1. 解析：文本 -> AST ──────────────────────────────────────────
    termchart::dsl::ParseDiagnostic diagnostic;
    const auto ast = termchart::dsl::parse_mermaid(kMermaid, {}, &diagnostic);
    if (!ast.has_value()) {
        std::fprintf(stderr, "解析失败（%s）: 第 %zu 行第 %zu 列: %s\n",
                     termchart::to_string(ast.error()), diagnostic.line, diagnostic.column,
                     diagnostic.message.c_str());
        return 1;
    }

    // ── 2. AST -> Graph ───────────────────────────────────────────────
    auto graph = termchart::dsl::to_graph(*ast);
    if (!graph.has_value()) {
        std::fprintf(stderr, "AST 转 Graph 失败: %s\n",
                     termchart::to_string(graph.error()));
        return 1;
    }

    // ── 3. 画布尺寸随终端（无终端时退回 80×24） ───────────────────────
    const termchart::term::TerminalSize size = termchart::term::query_size();
    const int cols = size.cols == 0 ? 80 : static_cast<int>(size.cols);
    const int rows = size.rows == 0 ? 24 : static_cast<int>(size.rows);
    const std::uint32_t canvas_height =
        static_cast<std::uint32_t>(rows > 6 ? rows - 2 : rows);
    termchart::canvas::Canvas canvas(static_cast<std::uint32_t>(cols), canvas_height);

    // ── 4. 渲染到画布 ─────────────────────────────────────────────────
    termchart::graph::FlowchartOptions render_options;
    render_options.layout.min_width = 10.0;
    render_options.layout.h_gap = 3.0;
    render_options.node_style = termchart::Style{}.set_fg(termchart::Color::ansi16(6));
    render_options.edge_style = termchart::Style{}.set_fg(termchart::Color::ansi16(8));
    (void)termchart::graph::render_flowchart(*graph, canvas, render_options);

    const termchart::Status header = termchart::api::print_line(
        "mermaid flowchart -> graph -> canvas -> stdout",
        termchart::Style{}.set_fg(termchart::Color::rgb(86, 197, 154))
            .set_attr(termchart::Attr::Bold));

    // ── 5. 输出到 stdout ──────────────────────────────────────────────
    termchart::render::Renderer renderer;
    const std::string bytes = renderer.render_full(canvas.to_buffer());
    const termchart::Status status = termchart::api::write_stdout(bytes);
    (void)termchart::api::flush_stdout();
    return (header == termchart::ErrorCode::Ok && status == termchart::ErrorCode::Ok) ? 0 : 1;
}
