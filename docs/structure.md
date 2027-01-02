
# structure.md

### 列约定

| 列 | 含义 |
| --- | --- |
| HO | header-only（○ 是，空否） |
| 依赖 | 该文件可 include 的模块 |
| 说明 | 职责与关键约束 |

### 一、根目录

| 文件 | 类型 | 说明 |
| --- | --- | --- |
| CMakeLists.txt | 构建 | 顶层：项目声明、C++20、子目录、安装与导出 |
| CMakePresets.json | 构建 | debug/release/relwithdebinfo/asan/tsan/coverage 六套 |
| vcpkg.json | 构建 | 零依赖；可选依赖只走 find_package |
| conanfile.txt | 构建 | 零 requires |
| LICENSE | 法务 | 许可证全文 |
| ROADMAP.md | 文档 | v0.1–v0.7 垂直切片 + 实验检查点 + GUI 登记 |
| SECURITY.md | 文档 | 漏洞报告渠道、响应时限、支持版本 |
| README.md / README_zh.md | 文档 | 定位、30 秒示例、特性表、构建三步 |
| CHANGELOG.md | 文档 | Keep a Changelog 格式 |
| CONTRIBUTING.md | 文档 | 分支模型、提交规范、PR 清单 |
| CODE_OF_CONDUCT.md | 文档 | 社区准则 |
| AUTHORS.md | 文档 | 作者与贡献者 |
| ABI_POLICY.md | 文档 | 只承诺 PIMPL 门面稳定 |
| ERROR_POLICY.md | 文档 | 异常 / expected 边界 |
| .gitignore | 配置 | 忽略 build/；single_include/* 加 !single_include/.gitkeep |
| .gitattributes | 配置 | 统一 LF、标记二进制、linguist |
| .editorconfig | 配置 | 缩进 4 空格、UTF-8、LF |
| .clang-format | 配置 | 格式化规则 |
| .clang-tidy | 配置 | 静态检查规则 |
| .cmake-format.yaml | 配置 | CMake 格式化 |
| .pre-commit-config.yaml | 配置 | 提交前钩子 |
| Doxyfile | 配置 | 输出到 build/doxygen |
| mkdocs.yml | 配置 | 引用 build/doxygen |

### 二、cmake/

| 文件 | 说明 |
| --- | --- |
| CompilerWarnings.cmake | 警告开关：GCC/Clang/MSVC |
| Sanitizers.cmake | ASan/UBSan/TSan 开关 |
| TermchartOptions.cmake | 模块编译开关；PNG 依赖链 |
| TermchartModules.cmake | 唯一源：LAYER + NARROW_EDGES + FORBIDDEN_EDGES |
| TermchartGenerate.cmake | 数据表生成规则，CI 校验 diff |
| TermchartSingleHeader.cmake | 单头生成：去重、拓扑排序、匿名命名空间隔离 |
| TermchartConfig.cmake.in | termchartConfig.cmake 模板 |
| TermchartAbiVersion.cmake | ABI 版本与 soname |
| FindTermchartDeps.cmake | 查 libpng / zlib / utf8proc |
| header_only.txt | header-only 唯一源；附四据此校验 |

### 三、include/termchart/ 顶层

| 文件 | 层 | HO | 依赖 | 说明 |
| --- | --- | --- | --- | --- |
| termchart.hpp | L0 |  | core api | 伞形头（极简） |
| termchart_full.hpp | L0 |  | 全模块 | 伞形头（全量） |
| version.hpp | L0 |  | — | 版本宏 |
| export.hpp | L0 |  | — | 符号可见性宏 |
| deprecate.hpp | L0 |  | — | 弃用标记宏 |
| fwd.hpp | L0 |  | — | 公开类型前向声明 |

### 四、core/ —— L0

| 文件 | 层 | HO | 依赖 | 说明 |
| --- | --- | --- | --- | --- |
| rgb.hpp | L0 | ○ | — | Rgb{r,g,b} POD，十六进制构造、相等比较 |
| color_depth.hpp | L0 | ○ | — | ColorDepth：None/Ansi16/Ansi256/TrueColor |
| attr.hpp | L0 | ○ | — | 属性位：Bold/Dim/Italic/Underline/Reverse |
| style.hpp | L0 |  | — | 语义样式：attr 位 + 前景 + 背景；与后端无关 |
| cell.hpp | L0 |  | — | 单主码点 char32_t + 前后景 + 属性；逐字段 operator== |
| grapheme.hpp | L0 |  | — | 组合序列结构：主码点 + 侧面列表；只定义不分割 |
| buffer.hpp | L0 |  | — | CellBuffer：连续网格 + 稀疏侧面表；对外 `span<Cell>` |
| point.hpp | L0 | ○ | — | Point{x,y} 浮点坐标 |
| rect.hpp | L0 | ○ | — | Rect{x,y,w,h}，相交、包含、中心 |
| span_utils.hpp | L0 | ○ | — | span 安全切片、边界访问 |
| error.hpp | L0 |  | — | Error 枚举与类别 |
| expected.hpp | L0 |  | — | Expected<T,E> 与 Result<T> 别名 |
| arena.hpp | L0 |  | — | 帧分配器；持有堆资源的类型禁止进 arena |

### 五、util/ —— L1

| 文件 | 层 | HO | 依赖 | 说明 |
| --- | --- | --- | --- | --- |
| utf8.hpp | L1 |  | core | UTF-8 编解码、非法序列容错 |
| grapheme.hpp | L1 |  | core | grapheme cluster 边界检测（UAX #29 简化） |
| wcwidth.hpp | L1 |  | core | 显示宽度：东亚宽、零宽、控制字符 |
| text.hpp | L1 |  | core | 截断、对齐、换行、填充 |
| bits.hpp | L1 | ○ | — | popcount、掩码、位域打包 |
| math.hpp | L1 | ○ | — | clamp、lerp、smoothstep、角度换算 |
| geom.hpp | L1 |  | core | 点线距离、线段相交、多边形面积、凸包 |
| random.hpp | L1 | ○ | — | 可复现伪随机 |
| timer.hpp | L1 |  | core | 单调时钟、帧计时、超时判断 |
| scheduler.hpp | L1 |  | core | 单线程定时任务调度器 |
| task.hpp | L1 |  | core | 可取消任务句柄 |
| logging.hpp | L1 |  | core | 分级日志，编译期可关 |
| format.hpp | L1 |  | core | 轻量整数浮点格式化 |
| assert.hpp | L1 | ○ | — | 断言宏 |

### 六、color/ —— L1

| 文件 | 层 | HO | 依赖 | 说明 |
| --- | --- | --- | --- | --- |
| palette.hpp | L1 |  | core util | 命名调色板 |
| colormap.hpp | L1 |  | core util | viridis/turbo/magma/inferno |
| named_colors.hpp | L1 | ○ | — | CSS 颜色名查找表 |
| quantize.hpp | L1 |  | core util | 真彩→256→16 降级 |
| gradient.hpp | L1 |  | core util | 线性、多段渐变生成 |

### 七、term/ —— L2

| 文件 | 层 | HO | 依赖 | 说明 |
| --- | --- | --- | --- | --- |
| terminal.hpp | L2 |  | core util color | Terminal RAII 门面 |
| caps.hpp | L2 |  | core util | 能力探测；优先级在 terminal_capabilities.md 定死 |
| raw_mode.hpp | L2 |  | core util | 原始模式 RAII |
| size.hpp | L2 |  | core util | 尺寸查询与 SIGWINCH |
| ansi.hpp | L2 |  | core util | ANSI 序列常量与生成 |
| mouse_mode.hpp | L2 |  | core util | 鼠标上报开关 |
| clipboard.hpp | L2 |  | core util | OSC 52 剪贴板 |
| hyperlink.hpp | L2 |  | core util | OSC 8 超链接 |
| signal.hpp | L2 |  | core util | SIGWINCH 经 waker 转发主线程 |
| waker.hpp | L2 |  | core util | 跨线程唤醒；POSIX self-pipe / Windows event |
| capability_query.hpp | L2 |  | core util | DA1/DA2 主动探测 |
| color_fallback.hpp | L2 |  | core util color | 颜色降级：TerminalCaps→ColorDepth |
| daemon_safe.hpp | L2 |  | core util | 非 tty 安全模式 |

### 八、image/ —— L2

| 文件 | 层 | HO | 依赖 | 说明 |
| --- | --- | --- | --- | --- |
| bitmap.hpp | L2 |  | core util | 宽高、通道、像素数组、行对齐 |
| decoder.hpp | L2 |  | core util | 魔数识别与分发 |
| png.hpp | L2 |  | core util | PNG 解码，可选 libpng |
| png_encode.hpp | L2 |  | core util | PNG 编码，可选 zlib；zlib 只在此引入 |

### 九、raster/ —— L2

| 文件 | 层 | HO | 依赖 | 说明 |
| --- | --- | --- | --- | --- |
| rasterizer.hpp | L2 |  | core util color | Rasterizer 基类与 Packed 结果 |
| braille.hpp | L2 |  | core util color | 盲文 2×4 子像素，单色 |
| halfblock.hpp | L2 |  | core util color | 半块 1×2，上下双色 |
| quadrant.hpp | L2 |  | core util color | 象限块 2×2 |
| sextant.hpp | L2 |  | core util color | 六分块 2×3 |
| ascii.hpp | L2 |  | core util | 密度字符 .:-=+*#%@ |
| block.hpp | L2 |  | core util color | 方块字符 ▁▂▃▄▅▆▇█ |
| registry.hpp | L2 |  | core util color | RasterRegistry；instance() 用 function-local static |
| auto_select.hpp | L2 |  | core util color | 按能力自动选光栅器 |

### 十、scale/ —— L2

| 文件 | 层 | HO | 依赖 | 说明 |
| --- | --- | --- | --- | --- |
| scale.hpp | L2 |  | core util | Scale 抽象基类 |
| linear.hpp | L2 |  | core util | 线性映射 |
| log.hpp | L2 |  | core util | 对数映射 |
| time.hpp | L2 |  | core util | 时间轴映射 |
| category.hpp | L2 |  | core util | 分类轴 |
| band.hpp | L2 |  | core util | 带状轴，柱状图用 |
| ticks.hpp | L2 |  | core util | 刻度生成 |
| nice.hpp | L2 |  | core util | nice number 算法 |
| auto_domain.hpp | L2 |  | core util | 自动值域 |
| registry.hpp | L2 |  | core util | ScaleRegistry；instance() 用 function-local static |

### 十一、scene/ —— L2

| 文件 | 层 | HO | 依赖 | 说明 |
| --- | --- | --- | --- | --- |
| scene.hpp | L2 |  | core util color | 绘制指令序列；终端渲染前的矢量指令缓冲 |
| command.hpp | L2 | ○ | core | MoveTo/LineTo/Arc/Fill/Text/Image |
| builder.hpp | L2 |  | core util color | 流式构建辅助 |
| visitor.hpp | L2 |  | core util color | 指令访问者接口 |

### 十二、document/ —— L3

| 文件 | 层 | HO | 依赖 | 说明 |
| --- | --- | --- | --- | --- |
| document.hpp | L3 |  | core util scene | Document：blocks 容器 |
| block.hpp | L3 |  | core util scene | Kind{Paragraph,Table,Heading,Code,Chart}；Chart 持有 Scene |
| span.hpp | L3 |  | core util | 带样式的文本片段，引用 core/style.hpp |
| table_model.hpp | L3 |  | core util | 表格行列结构（语义，非像素） |

### 十三、canvas/ —— L3

| 文件 | 层 | HO | 依赖 | 说明 |
| --- | --- | --- | --- | --- |
| canvas.hpp | L3 |  | core…scene | 浮点坐标画布；to_buffer() 输出 CellBuffer |
| primitives.hpp | L3 |  | core…scene | 点、线、折线、矩形、圆、弧、扇形、贝塞尔 |
| fill.hpp | L3 |  | core…scene | 扫描线填充、超采样 |
| path.hpp | L3 |  | core…scene | 路径对象 |
| layer.hpp | L3 |  | core…scene | 图层合成 |
| transform.hpp | L3 |  | core…scene | 坐标变换，含宽高比补偿 |
| clip.hpp | L3 |  | core…scene | 裁剪区域 |
| scene_renderer.hpp | L3 |  | core…scene | Scene→Canvas；终端路径唯一桥接点 |

### 十四、layout/ —— L3

| 文件 | 层 | HO | 依赖 | 说明 |
| --- | --- | --- | --- | --- |
| layout.hpp | L3 |  | core…canvas | 公共头：常量、通用工具 |
| box.hpp | L3 |  | core…canvas | 绘图区矩形 |
| axis.hpp | L3 |  | core…canvas | 坐标轴 |
| grid.hpp | L3 |  | core…canvas | 网格线 |
| legend.hpp | L3 |  | core…canvas | 图例 |
| title.hpp | L3 |  | core…canvas | 标题 |
| label.hpp | L3 |  | core…canvas | 数据标签与轴标签 |
| annotation.hpp | L3 |  | core…canvas | 参考线、标注、区域高亮 |
| facet.hpp | L3 |  | core…canvas | 纯几何矩形划分，禁止建/绘 chart |
| auto_margin.hpp | L3 |  | core…canvas | 自动边距 |
| label_avoid.hpp | L3 |  | core…canvas | 标签避让 |

### 十五、protocol/ —— L3

| 文件 | 层 | HO | 依赖 | 说明 |
| --- | --- | --- | --- | --- |
| protocol.hpp | L3 |  | core util color term image | 协议抽象基类 |
| sixel.hpp | L3 |  | core…image | Sixel 编码器 |
| kitty_graphics.hpp | L3 |  | core…image | Kitty 图形协议 |
| iterm2_inline.hpp | L3 |  | core…image | iTerm2 内联图像 |
| halfblock_image.hpp | L3 |  | core…image | Bitmap 转半块字符，复用 image/bitmap |
| fallback.hpp | L3 |  | core…image | 图像协议降级：TerminalCaps→ProtocolKind |
| detect.hpp | L3 |  | core…image | 协议探测 |

### 十六、chart/ —— L4

###### 根

| 文件 | 层 | 依赖 | 说明 |
| --- | --- | --- | --- |
| chart.hpp | L4 | core…layout | Chart 基类；接口设计不堵死 to_document() |
| registry.hpp | L4 | core…layout | ChartRegistry；instance() 用 function-local static |
| context.hpp | L4 | core…layout | DrawContext |
| series.hpp | L4 | core…layout | 数据系列 |
| dataset.hpp | L4 | core…layout | 数据集容器 |
| hit_region.hpp | L4 | core…layout | 通用 HitRegion；interaction 不解释 payload |

###### cartesian/（23）

| 文件 | 说明 |
| --- | --- |
| line.hpp | 折线：多系列、平滑、阶梯 |
| area.hpp | 面积：堆叠、百分比堆叠、流图变体 |
| bar.hpp | 柱状：分组、堆叠、水平、正负 |
| scatter.hpp | 散点：大小、抖动、蜂群 |
| bubble.hpp | 气泡：散点 + 第三维大小 |
| hist.hpp | 直方：分箱、累积、密度 |
| candlestick.hpp | K 线：OHLC、美国线、Heikin-Ashi |
| boxplot.hpp | 箱线：四分位、须、离群点 |
| violin.hpp | 小提琴：核密度轮廓 |
| heatmap.hpp | 热力图：矩阵色块 |
| contour.hpp | 等高线 |
| step.hpp | 阶梯图 |
| errorbar.hpp | 误差棒 |
| waterfall.hpp | 瀑布图 |
| gantt.hpp | 甘特图 |
| dumbbell.hpp | 哑铃图 |
| ridgeline.hpp | 山脊图 |
| parallel.hpp | 平行坐标 |
| mosaic.hpp | 马赛克：唯一实现，含 marimekko 与残差着色 |
| qq.hpp | QQ 图 |
| bullet.hpp | 子弹图 |
| sparkline.hpp | 迷你图 |
| streamgraph.hpp | 流图 |

###### polar/（8）

| 文件 | 说明 |
| --- | --- |
| pie.hpp | 饼图 |
| donut.hpp | 环形图 |
| rose.hpp | 南丁格尔玫瑰 |
| radar.hpp | 雷达图 |
| gauge.hpp | 整幅仪表盘，含刻度与指针 |
| polar_bar.hpp | 极坐标柱 |
| polar_line.hpp | 极坐标折线 |
| polar_heat.hpp | 极坐标热力 |

###### statistical/（11）

| 文件 | 说明 |
| --- | --- |
| distribution.hpp | 分布曲线 |
| ecdf.hpp | 经验分布 |
| corr.hpp | 相关矩阵 |
| pca.hpp | 主成分投影 |
| regression.hpp | 回归 + 残差 |
| roc.hpp | ROC/PR + AUC |
| forest.hpp | 森林图 |
| survival.hpp | 生存曲线 |
| autocorr.hpp | 自相关 |
| seasonal.hpp | 季节分解 |
| bland_altman.hpp | 一致性图 |

###### hierarchical/（6）

| 文件 | 说明 |
| --- | --- |
| treemap.hpp | 树图 |
| sunburst.hpp | 旭日图 |
| dendrogram.hpp | 树状图 |
| pack.hpp | 圆堆积 |
| icicle.hpp | 冰柱图 |
| tree_view.hpp | 树形视图 |

###### financial/（7）

| 文件 | 说明 |
| --- | --- |
| depth.hpp | 深度图 |
| volume.hpp | 成交量 |
| renko.hpp | 砖形图 |
| kagi.hpp | 卡吉图 |
| point_figure.hpp | 点数图 |
| yield_curve.hpp | 收益率曲线 |
| drawdown.hpp | 回撤图 |

###### flow/（2）

| 文件 | 说明 |
| --- | --- |
| funnel.hpp | 漏斗图 |
| stream.hpp | 流向语义包装，转发 cartesian/streamgraph；同层 L4 转发 |

###### geo/（4）

| 文件 | 说明 |
| --- | --- |
| choropleth.hpp | 分级统计图 |
| tile_grid.hpp | 瓦片网格 |
| hexbin.hpp | 六边形分箱 |
| dot_density.hpp | 点密度 |

###### text/（4）

| 文件 | 说明 |
| --- | --- |
| wordcloud.hpp | 词云：螺旋布局 |
| tag_cloud.hpp | 标签云 |
| table.hpp | 数据表格 |
| progress.hpp | 进度条组 |

###### indicator/（5）

| 文件 | 说明 |
| --- | --- |
| gauge_kpi.hpp | KPI 卡片：紧凑数字面板 |
| progress_ring.hpp | 进度环：单值环形 |
| status_light.hpp | 状态灯 |
| star_rating.hpp | 星级评分 |
| thermometer.hpp | 温度计 |

### 十七、graph/ —— L4

###### 根

| 文件 | 说明 |
| --- | --- |
| graph.hpp | 节点、边、方向 |
| node.hpp | ID、标签、形状、样式 |
| edge.hpp | 源、目标、标签、权重 |
| attributes.hpp | 通用属性字典 |
| wiregrid.hpp | 制表符掩码网格 |
| arrow.hpp | 箭头绘制与掩码调整 |
| port.hpp | 节点连接端口 |
| label_place.hpp | 边标签放置与避让 |
| crossing.hpp | 交叉点处理 |

###### layout/（10）

| 文件 | 说明 |
| --- | --- |
| layout.hpp | 抽象基类 |
| sugiyama.hpp | 四步分层布局 |
| tree_layout.hpp | Reingold-Tilford |
| radial.hpp | 径向树 |
| force.hpp | 力导向 |
| kamada_kawai.hpp | 能量最小化 |
| circular.hpp | 环形 |
| grid.hpp | 网格 |
| metro.hpp | 地铁 45° |
| cluster.hpp | 聚类 |

###### route/（7）

| 文件 | 说明 |
| --- | --- |
| route.hpp | 抽象基类 |
| orthogonal.hpp | 正交路由 |
| straight.hpp | 直线 |
| spline.hpp | 样条 |
| arc.hpp | 弧线 |
| bundling.hpp | 边捆绑 |
| obstacle.hpp | 障碍避让 |

###### shape/（8）

| 文件 | 说明 |
| --- | --- |
| shape.hpp | 抽象基类与注册表 |
| box.hpp | 矩形/圆角 |
| ellipse.hpp | 椭圆 |
| diamond.hpp | 菱形 |
| hexagon.hpp | 六边形 |
| stadium.hpp | 胶囊形 |
| cylinder.hpp | 圆柱 |
| icon.hpp | 图标节点 |

###### diagrams/（21）

| 文件 | 说明 |
| --- | --- |
| flowchart.hpp | 流程图 |
| state_machine.hpp | 状态机图 |
| mindmap.hpp | 思维导图 |
| orgchart.hpp | 组织架构图 |
| uml_class.hpp | UML 类图 |
| uml_sequence.hpp | UML 时序图 |
| uml_usecase.hpp | UML 用例图 |
| uml_activity.hpp | UML 活动图 |
| er_diagram.hpp | ER 图 |
| dag.hpp | 有向无环图 |
| dependency.hpp | 依赖图 |
| knowledge_graph.hpp | 知识图谱 |
| social_network.hpp | 社交网络图 |
| petri_net.hpp | Petri 网 |
| circuit.hpp | 电路图 |
| metro_map.hpp | 地铁线路图 |
| sankey.hpp | 桑基图 |
| chord.hpp | 和弦图 |
| arc_diagram.hpp | 弧线图 |
| adjacency_matrix.hpp | 邻接矩阵 |
| syntax_tree.hpp | 语法树 |

### 十八、render/ —— L4

| 文件 | 依赖 | 说明 |
| --- | --- | --- |
| renderer.hpp | core…canvas | 终端实时渲染管线：CellBuffer → 增量字节流；带 diff/damage、逐帧刷屏、有 prev 状态；终端实时路径的输出点 |
| diff.hpp | core…canvas | 差分重绘 |
| sgr.hpp | core…canvas | SGR 生成与缓存；唯一 SGR 序列生成点 |
| damage.hpp | core…canvas | 脏区域跟踪 |
| compositor.hpp | core…canvas | 多 CellBuffer 叠加 |

### 十九、interaction/ —— L4

| 文件 | 依赖 | 说明 |
| --- | --- | --- |
| event.hpp | core…graph | Event 变体 |
| input.hpp | core…graph | 输入读取封装 |
| input_parser.hpp | core…graph | 字节流状态机 |
| key.hpp | core…graph | 按键定义 |
| mouse.hpp | core…graph | 鼠标事件 |
| focus.hpp | core…graph | 焦点管理 |
| hit_test.hpp | core…graph | 只 switch HitRegion::Shape，禁图表名 |
| tooltip.hpp | core…graph | 悬停浮层 |
| crosshair.hpp | core…graph | 十字准线 |
| highlight.hpp | core…graph | 高亮放大 |
| zoom.hpp | core…graph | 缩放 |
| pan.hpp | core…graph | 平移 |
| select.hpp | core…graph | 框选 |
| brush.hpp | core…graph | 刷选 |
| legend_toggle.hpp | core…graph | 图例点击切换 |
| dispatcher.hpp | core…graph | 事件分发 |
| immediate.hpp | core…graph | 即时模式绑定 |

### 二十、backend/ —— L4（三物种）

###### 根

| 文件 | 说明 |
| --- | --- |
| backend.hpp | 抽象基类：begin/end 生命周期 |

###### snapshot/ ← CellBuffer → bytes

| 文件 | 说明 |
| --- | --- |
| backend.hpp | SnapshotBackend 子接口 |
| ansi_backend.hpp | 导出后端：CellBuffer → 完整字节流；一次性、无 diff、无 prev 状态、可重入；复用 render/sgr，不自建 SGR；导出路径的输出点 |
| text_backend.hpp | 纯文本 |
| html_pre_backend.hpp | `<pre>` 包装的 HTML |
| json_backend.hpp | CellBuffer + attrs 结构化序列化 |
| png_screenshot.hpp | CellBuffer 字体渲染成位图 |

###### vector/ ← Scene → bytes

| 文件 | 说明 |
| --- | --- |
| backend.hpp | VectorBackend 子接口 |
| svg_backend.hpp | Scene→SVG 元素（基础图元版） |
| svg_entities.hpp | SVG 转义表，从 detail/ 迁来 |
| latex_backend.hpp | TikZ 基础图元版 |
| png_native.hpp | 原生位图渲染，Scene 直连 |

###### structured/ ← Document → bytes

| 文件 | 说明 |
| --- | --- |
| backend.hpp | StructuredBackend 子接口 |
| html_backend.hpp | 带 `<table><span style>` |
| markdown_backend.hpp | Markdown |
| latex_backend.hpp | LaTeX tabular |

### 二十一、dsl/ —— L5

| 文件 | 说明 |
| --- | --- |
| parser_base.hpp | 解析框架基类 |
| lexer.hpp | 词法分析器 |
| ast.hpp | 抽象语法树 |
| mermaid.hpp | Mermaid 总入口 |
| mermaid_flow.hpp | flowchart 语法 |
| mermaid_sequence.hpp | sequenceDiagram 语法 |
| mermaid_class.hpp | classDiagram 语法 |
| mermaid_state.hpp | stateDiagram 语法 |
| graphviz_dot.hpp | DOT 解析 |
| plantuml.hpp | PlantUML 解析 |
| d2.hpp | D2 解析 |
| table_markdown.hpp | Markdown 表格→表格图 |
| csv_sniff.hpp | CSV 列类型识别 |
| dsl_registry.hpp | DslRegistry；instance() 用 function-local static |

### 二十二、widget/ —— L5

| 文件 | 说明 |
| --- | --- |
| widget.hpp | Widget 基类 |
| container.hpp | 容器基类 |
| vbox.hpp | 垂直布局 |
| hbox.hpp | 水平布局 |
| grid_layout.hpp | 网格布局 |
| dock.hpp | 停靠布局 |
| panel.hpp | 面板 |
| border.hpp | 边框绘制 |
| scroll.hpp | 滚动容器 |
| styles.hpp | 样式属性值类型 |
| style_sheet.hpp | 类 CSS 样式表 |
| theme.hpp | 主题注册表 |
| theme_dark.hpp | 深色主题 |
| theme_light.hpp | 浅色主题 |
| theme_mono.hpp | 单色主题 |
| immediate_widget.hpp | 无状态组件 |
| reactive.hpp | 响应式值变更通知 |

### 二十三、app/ —— L6

| 文件 | 说明 |
| --- | --- |
| app.hpp | App 类；构造时拷贝注册表快照；不依赖 widget |
| loop.hpp | 主事件循环 |
| animation.hpp | 动画与缓动 |
| config.hpp | 全局配置 |
| post.hpp | 跨线程数据投递 |
| immediate_app.hpp | 即时模式主循环 |
| headless.hpp | 无终端模式 |

### 二十四、plugin/ —— L6

| 文件 | 说明 |
| --- | --- |
| plugin.hpp | 插件基类 |
| loader.hpp | 静态插件注册 |
| dynamic.hpp | 动态库加载 |
| manifest.hpp | 插件元数据 |

### 二十五、api/ —— L6

| 文件 | 说明 |
| --- | --- |
| quick.hpp | 总入口；首次调用 std::call_once 守卫 init_core() |
| quick_line.hpp | tc::plot(xs, ys) |
| quick_bar.hpp | tc::bars(vals) |
| quick_spark.hpp | tc::spark(vals) |
| quick_table.hpp | tc::table(rows) |
| opts.hpp | Opts 链式配置 |
| print.hpp | stdout 输出封装 |

### 二十六、detail/ —— L0 以下横切

| 文件 | 说明 |
| --- | --- |
| box_chars.hpp | 制表符掩码→字符映射 |
| block_chars.hpp | 块字符码点表 |
| braille_table.hpp | 盲文点阵→码点映射 |
| unicode_tables.hpp | East Asian Width 等属性表 |
| grapheme_tables.hpp | grapheme cluster 边界规则表 |
| ansi_tables.hpp | ANSI 序列查表 |
| sixel_table.hpp | Sixel 编码字符表 |
| sort_network.hpp | 小数组排序网络 |

### 二十七、src/ 实现层

与 include 严格同路径同名，每个头一个 .cpp（header_only.txt 除外）。基类都有 cpp 放虚表锚点。

| 目录 | 文件数 | 备注 |
| --- | --- | --- |
| src/ 根 | 2 | termchart.cpp / termchart_full.cpp |
| src/core/ | 7 | style/cell/grapheme/buffer/error/expected/arena |
| src/util/ | 10 | utf8/grapheme/wcwidth/text/geom/timer/scheduler/task/logging/format |
| src/color/ | 4 | colormap/quantize/palette/gradient |
| src/term/ | 17 | 含 terminal_posix/win32、waker_win32 |
| src/media/image/ | 4 | bitmap/decoder/png/png_encode |
| src/raster/ | 9 | 基类 + 7 光栅器 + registry + auto_select |
| src/scale/ | 10 | 基类 + 8 + registry |
| src/scene/ | 3 | scene/builder/visitor |
| src/document/ | 4 | document/block/span/table_model |
| src/canvas/ | 8 | canvas…scene_renderer |
| src/layout/ | 11 | layout…label_avoid |
| src/protocol/ | 7 | 基类 + 6 |
| src/chart/ | 6 | 根 + 9 子目录 cartesian 23 / polar 8 / statistical 11 / hierarchical 6 / financial 7 / flow 2 / geo 4 / text 4 / indicator 5 |
| src/graph/ | 9 | 根 + 4 子目录 layout 10 / route 7 / shape 8 / diagrams 21 |
| src/render/ | 5 | renderer/diff/sgr/damage/compositor |
| src/interaction/ | 17 | event…immediate |
| src/backend/ | 1 | 根 + 3 子目录 snapshot 6 / vector 5 / structured 4 |
| src/dsl/ | 14 | parser_base…dsl_registry |
| src/widget/ | 17 | widget…reactive |
| src/app/ | 7 | app…headless |
| src/plugin/ | 4 | plugin/loader/dynamic/manifest |
| src/api/ | 3 | quick/opts/print |

### 二十八、GUI 栈（平行项目）

###### include/termchart_gui/

| 文件 | 说明 |
| --- | --- |
| gui.hpp | GUI 栈伞形头 |
| version.hpp | 版本宏 |
| fwd.hpp | 前向声明 |
| render/scene_renderer.hpp | Scene → tk canvas primitives |
| render/style_map.hpp | core::Style → GUI 样式 |
| widget_tree/node.hpp | 控件树节点 |
| widget_tree/widget.hpp | 控件基类 |
| widget_tree/container.hpp | 容器 |
| widget_tree/mount.hpp | 挂载 |
| widget_tree/reconcile.hpp | 差异更新 |
| native_loop/loop.hpp | 原生事件循环 |
| native_loop/event.hpp | 原生事件 |
| native_loop/dispatcher.hpp | 分发 |
| native_loop/invalidate.hpp | 无效区域重绘 |
| native_loop/timer.hpp | 定时器 |
| layout/layout.hpp | GUI 布局 |
| layout/constraint.hpp | 约束 |
| layout/flex.hpp | 弹性布局 |
| layout/grid.hpp | 网格布局 |
| backend_tk/backend.hpp | tk 后端接口 |
| backend_tk/tk_window.hpp | 窗口封装 |
| backend_tk/tk_canvas.hpp | 画布封装 |
| backend_tk/tk_event_map.hpp | 事件映射 |

复用 termchart 的 scene（L2）及以下；layout / widget / interaction / app 四层在 GUI 下重写（设计选择，非待解耦，见 docs/design/gui_stack.md）。

###### src_gui/

| 路径 | 说明 |
| --- | --- |
| src_gui/ | 与 include 同路径同名，一一对应。 |

### 二十九、examples/

| 文件 | 说明 |
| --- | --- |
| 01_hello_color.cpp | 终端上色并正常退出 |
| 02_sine_wave.cpp | 盲文绘制动态正弦波 |
| 03_line_chart.cpp | 带坐标轴的折线图 |
| 04_bar_chart.cpp | 柱状图分组与堆叠 |
| 05_pie_chart.cpp | 饼图与环形图 |
| 06_scatter.cpp | 散点与气泡 |
| 07_heatmap.cpp | 热力图与色阶 |
| 08_candlestick.cpp | K 线 |
| 09_radar.cpp | 雷达 |
| 10_gauge.cpp | 仪表盘 |
| 11_wordcloud.cpp | 词云 |
| 12_treemap.cpp | 树图 |
| 13_sankey.cpp | 桑基图 |
| 14_flowchart.cpp | Graph API 画流程图 |
| 15_state_machine.cpp | 状态机图 |
| 16_mindmap.cpp | 思维导图 |
| 17_uml_class.cpp | UML 类图 |
| 18_uml_sequence.cpp | UML 时序图 |
| 19_metro_map.cpp | 地铁线路图 |
| 20_force_graph.cpp | 力导向网络图 |
| 21_hover_tooltip.cpp | 悬停数据标签 |
| 22_zoom_pan.cpp | 滚轮缩放 + 拖拽平移 |
| 23_multi_chart_dashboard.cpp | 多图联动仪表盘 |
| 24_theme_switching.cpp | 运行时切主题 |
| 25_animation.cpp | 动画与缓动 |
| 26_realtime_stream.cpp | 实时数据流 |
| 27_background_thread.cpp | 后台线程投递 |
| 28_ascii_mode.cpp | 降级纯 ASCII |
| 29_256color_mode.cpp | 256 色降级 |
| 30_legend_toggle.cpp | 图例点击切换 |
| 31_plugin_custom_chart.cpp | 注册自定义图表 |
| 32_quick_text.cpp | 零配置文本输出 |
| 33_mermaid_flowchart.cpp | Mermaid 转流程图 |
| 34_export_svg.cpp | 导出 SVG（vector） |
| 35_export_html.cpp | 导出 HTML（html_pre / html） |
| 36_export_json.cpp | 导出 JSON（snapshot） |
| 37_export_latex.cpp | 导出 LaTeX TikZ（vector） |
| 38_image_sixel.cpp | 终端内显示图片 |
| 39_headless_render.cpp | CI 无终端渲染 |
| 40_immediate_mode.cpp | 即时模式组件 |
| 41_reactive_dashboard.cpp | 响应式仪表盘 |
| 42_single_header_usage.cpp | 单头用法 |
| 43_contour.cpp | 等高线 |
| 44_violin.cpp | 小提琴 |
| 45_ridgeline.cpp | 山脊 |
| 46_parallel.cpp | 平行坐标 |
| 47_gantt.cpp | 甘特 |
| 48_forest.cpp | 森林图 |
| 49_ecdf.cpp | 经验分布 |
| 50_qq.cpp | QQ 图 |
| 51_hexbin.cpp | 六边形分箱 |
| 52_chord.cpp | 和弦图 |
| 53_er_diagram.cpp | ER 图 |
| 54_dag.cpp | 有向无环图 |
| single/sparkline_demo.cpp | 单文件 sparkline |
| single/line_demo.cpp | 单文件折线 |
| single/bar_demo.cpp | 单文件柱状 |
| single/flow_demo.cpp | 单文件流程图 |
| single/table_demo.cpp | 单文件表格 |
| single/meter_demo.cpp | 单文件仪表 |

### 三十、tests/

###### 顶层

| 文件 | 说明 |
| --- | --- |
| CMakeLists.txt | 测试构建 |
| main.cpp | doctest 主入口 |

###### unit/（按主题分组）

| 分组 | 文件 |
| --- | --- |
| core | test_core.cpp test_grapheme.cpp test_expected.cpp |
| util | test_utf8.cpp test_wcwidth.cpp test_text.cpp test_util_misc.cpp |
| color | test_color.cpp |
| raster | test_raster_braille.cpp test_raster_halfblock.cpp test_raster_quadrant.cpp test_raster_sextant.cpp test_raster_ascii.cpp |
| canvas | test_canvas_primitives.cpp test_canvas_fill.cpp test_transform.cpp |
| scale | test_scale.cpp test_ticks.cpp test_nice.cpp |
| scene | test_scene.cpp |
| document | test_doc_ir.cpp |
| 分层 | test_layering.cpp |
| layout | test_layout_axis.cpp test_layout_legend.cpp test_layout_margin.cpp test_layout_label.cpp test_layout_facet.cpp |
| chart | test_chart_registry.cpp test_chart_series.cpp test_chart_hit_region.cpp test_chart_cartesian.cpp test_chart_polar.cpp test_chart_statistical.cpp test_chart_hierarchical.cpp test_chart_financial.cpp test_chart_flow.cpp test_chart_geo.cpp test_chart_text.cpp test_chart_indicator.cpp |
| graph | test_graph_layout.cpp test_graph_route.cpp test_wiregrid.cpp test_graph_shape.cpp test_diagrams_uml.cpp test_diagrams_flow.cpp test_diagrams_net.cpp |
| interaction | test_interaction_input.cpp test_interaction_hit.cpp test_interaction_tooltip.cpp |
| render | test_render.cpp |
| backend | test_backend_snapshot.cpp test_backend_vector.cpp test_backend_structured.cpp |
| protocol | test_protocol_sixel.cpp test_protocol_kitty.cpp test_protocol_fallback.cpp |
| image | test_image_png_encode.cpp |
| dsl | test_dsl_mermaid.cpp test_dsl_dot.cpp test_dsl_plantuml.cpp test_dsl_csv.cpp |
| widget | test_widget_layout.cpp test_widget_style.cpp |
| 其他 | test_plugin.cpp test_capability.cpp |

###### golden/

| 目录/文件 | 说明 |
| --- | --- |
| golden_runner.hpp / .cpp | 快照框架 |
| text/ | 主对比来源 |
| svg/ | 主对比来源 |
| json/ | 主对比来源 |
| html/ | 次对比 |
| ansi_props/ | 解析成属性后比对，不直接比字节 |

###### fuzz/（7 + corpus + dict）

| 文件 | 目标 |
| --- | --- |
| fuzz_utf8.cpp | UTF-8 解码 |
| fuzz_grapheme.cpp | grapheme 分割 |
| fuzz_input_parser.cpp | 输入解析 |
| fuzz_colormap.cpp | 色表 |
| fuzz_mermaid.cpp | Mermaid |
| fuzz_sixel.cpp | Sixel |
| fuzz_dsl_lexer.cpp | 词法分析 |

###### integration/（10）

| 文件 | 说明 |
| --- | --- |
| test_full_render.cpp | 端到端渲染 |
| test_resize.cpp | 窗口缩放 |
| test_terminal_restore.cpp | 异常退出后终端恢复 |
| test_app_loop.cpp | 主循环 |
| test_thread_post.cpp | 跨线程投递 |
| test_roundtrip_scene.cpp | Scene→SVG 再解析 |
| test_headless_pipeline.cpp | 无终端管线 |
| replace_backend_html_pre.cpp | 实验 A：新增 backend，核心零改动 |
| replace_chart_radial.cpp | 实验 B：新增 chart，核心零改动 |
| replace_raster_sextant.cpp | 实验 C：新增光栅器，核心零改动 |

###### fixtures/

| 文件 | 说明 |
| --- | --- |
| sample_data.hpp | 数值数据 |
| sample_graph.hpp | 图结构 |
| sample_mermaid.txt | Mermaid 文本 |
| sample_dot.txt | DOT 文本 |
| sample_plantuml.txt | PlantUML 文本 |
| sample.csv | CSV 数据 |
| sample_grapheme.txt | 组合序列文本 |

### 三十一、bench/

| 文件 | 说明 |
| --- | --- |
| bench_render.cpp | 差分重绘吞吐 |
| bench_raster.cpp | 各光栅器速度 |
| bench_buffer.cpp | CellBuffer 遍历与比较 |
| bench_grapheme.cpp | 分割与侧面表开销 |
| bench_diff.cpp | 差分算法 |
| bench_sugiyama.cpp | 分层布局扩展性 |
| bench_force.cpp | 力导向收敛 |
| bench_utf8.cpp | UTF-8 编解码 |
| bench_fill.cpp | 扫描线填充 |
| bench_scene.cpp | Scene 构建与遍历 |
| bench_svg_backend.cpp | SVG 输出 |
| bench_mermaid_parse.cpp | DSL 解析 |
| baseline.json | 历史基线 |

### 三十二、docs/

###### 顶层

| 文件 | 说明 |
| --- | --- |
| index.md | 文档首页 |
| getting_started.md | 入门 |
| installation.md | 各平台安装 |
| architecture.md | 架构总览 |

###### design/（18）

| 文件 | 说明 |
| --- | --- |
| layering.md | 七层、同层规则、detail 例外、interaction>chart 条款 |
| rasterization.md | 光栅化原理 |
| aspect_ratio.md | 宽高比补偿 |
| diff_rendering.md | 差分重绘 |
| utf8_handling.md | UTF-8、宽度、主码点+侧面序列 |
| emoji_width.md | emoji 宽度策略 |
| color_pipeline.md | 颜色管线与降级 |
| event_system.md | 事件系统 |
| scene_ir.md | Scene 边界：非完备图形 IR |
| document_ir.md | Document IR 设计 |
| backend_abstraction.md | 三物种；跨渲染模型非 backend |
| modularity.md | 分层与编译裁剪 |
| concurrency.md | 单线程循环、投递、waker、SIGWINCH |
| memory_model.md | arena 约束 |
| abi_policy.md | ABI 稳定性 |
| error_handling.md | 错误处理边界 |
| registry.md | 注册表模型；初始化协议、快照语义、scale 注册表 |
| gui_stack.md | GUI 栈定位；复用边界与重写边界 |

###### guide/（18）

| 文件 | 说明 |
| --- | --- |
| first_chart.md | 画第一张图 |
| choosing_chart.md | 如何选图表 |
| theming.md | 主题与配色 |
| interaction.md | 交互开发 |
| graph_diagrams.md | 图可视化指南 |
| custom_chart.md | 写自定义图表 |
| custom_rasterizer.md | 写自定义光栅器 |
| custom_backend.md | 写自定义后端（区分三物种） |
| performance.md | 性能优化 |
| quickstart_30s.md | 30 秒上手 |
| single_header.md | 单头用法与代价 |
| dsl_reference.md | DSL 语法参考 |
| exporting.md | 导出 SVG/HTML/JSON/LaTeX |
| images.md | 终端显示图片 |
| plugins.md | 插件开发 |
| background_data.md | 后台线程投递 |
| app_and_widget.md | app 与 widget 组装 |
| minimal_build.md | 最小构建 |

###### charts/（10）

| 文件 | 说明 |
| --- | --- |
| cartesian.md | 直角坐标目录 |
| polar.md | 极坐标；gauge vs gauge_kpi |
| statistical.md | 统计 |
| hierarchical.md | 层次 |
| financial.md | 金融 |
| flow.md | 流向；stream vs streamgraph |
| geo.md | 地理 |
| text.md | 文本；progress vs progress_ring |
| indicator.md | 指标；gauge_kpi vs polar/gauge |
| gallery.md | 自动生成画廊 |

###### graph/（8）

| 文件 | 说明 |
| --- | --- |
| overview.md | 总览 |
| flowchart.md | 流程图 |
| state_machine.md | 状态机 |
| mindmap.md | 思维导图 |
| uml.md | UML 各图 |
| dag.md | DAG 与依赖图 |
| network.md | 网络与关系图 |
| layouts.md | 布局算法对比 |

###### reference/（10）

| 文件 | 说明 |
| --- | --- |
| ansi_sequences.md | ANSI 序列速查 |
| box_drawing.md | 制表符速查 |
| braille_table.md | 盲文点阵表 |
| terminal_matrix.md | 终端能力对照 |
| terminal_capabilities.md | 能力来源与优先级 |
| module_matrix.md | 模块依赖矩阵；内容同附一，由脚本生成 |
| compile_options.md | 编译选项 |
| backend_comparison.md | 后端对比 + 三物种说明 |
| performance_targets.md | 性能目标 |
| faq.md | 常见问题 |

###### contrib/（5）

| 文件 | 说明 |
| --- | --- |
| build.md | 从源码构建 |
| testing.md | 测试指南 |
| style.md | 代码风格 |
| deprecation.md | 弃用流程 |
| release.md | 发布流程 |

###### api/

| 文件 | 说明 |
| --- | --- |
| .gitkeep | Doxygen 输出占位 |

### 三十三、tools/ scripts/

###### tools/

| 文件 | 说明 |
| --- | --- |
| gen_unicode_tables.py | 宽度表 |
| gen_grapheme_tables.py | grapheme 边界表 |
| gen_braille_table.py | 盲文码点表 |
| gen_colormap.py | 色表提取 |
| gen_golden.py | golden 快照 |
| gen_gallery.py | 图表画廊 |
| gen_single_header.py | 单头生成 |
| gen_module_graph.py | 生成附一 / reference/module_matrix.md（读 cmake LAYER） |
| gen_api_docs.py | API 文档 |
| check_layers.py | 分层校验：FORBIDDEN_EDGES → NARROW_EDGES → 层号，逐条判定 include |

###### scripts/

| 文件 | 说明 |
| --- | --- |
| build.sh / build.ps1 | 通用构建 |
| test.sh | 全部测试 |
| format.sh | clang-format |
| lint.sh | clang-tidy |
| coverage.sh | 覆盖率 |
| sanitize.sh | Sanitizer 构建与测试 |
| fuzz.sh | 模糊测试 |
| release.sh | 发布 |
| build_minimal.sh | 最小核心 |
| build_full.sh | 全量 |
| check_headers.sh | 每头独立可编译 |
| check_generated.sh | 生成物无 diff（含附一、附四） |
| check_license.sh | 许可扫描 |
| ci/linux.sh ci/macos.sh ci/windows.ps1 | CI 步骤 |

### 三十四、third_party/ LICENSES/ assets/ single_include/

| 路径 | 说明 |
| --- | --- |
| third_party/doctest/doctest.h | vendored 测试框架，唯一来源 |
| third_party/stb/ | vendored 可选图像解码（stb_image / stb_image_write，public domain） |
| third_party/utf8proc/ | 可选依赖：完整 Unicode |
| third_party/README.md | 来源、版本、许可 |
| LICENSES/MIT.txt | 项目 + doctest + utf8proc |
| LICENSES/CC0-1.0.txt | colormap 数据（viridis/magma/inferno，公共领域） |
| LICENSES/Apache-2.0.txt | Turbo 配色（Google, Anton Mikhailov） |
| assets/logo.txt | ASCII logo |
| assets/banner.txt | README 横幅 |
| assets/colormaps/viridis.dat | CC0 |
| assets/colormaps/turbo.dat | Apache-2.0 |
| assets/colormaps/magma.dat | CC0 |
| assets/colormaps/inferno.dat | CC0 |
| assets/maps/world.tiles | 世界地图 |
| assets/maps/china.tiles | 中国地图 |
| assets/demos/demo.gif | 演示动图 |
| single_include/.gitkeep | 生成物占位 |

### 三十五、.github/

| 路径 | 说明 |
| --- | --- |
| workflows/ci.yml | 三平台构建、测试、分层检查、diff 校验 |
| workflows/release.yml | 打标签、生成单头、上传 |
| workflows/docs.yml | 文档构建与 Pages |
| workflows/sanitizers.yml | ASan/UBSan/TSan |
| workflows/fuzzing.yml | 模糊测试定期 |
| workflows/license.yml | REUSE 扫描 |
| ISSUE_TEMPLATE/bug_report.md | Bug 模板 |
| ISSUE_TEMPLATE/feature_request.md | 功能请求模板 |
| PULL_REQUEST_TEMPLATE.md | PR 模板 |

### 附一、模块层号表（由 TermchartModules.cmake 生成，禁手改）

| 层号 | 模块 | 允许 include（层号更低的全部模块） |
| --- | --- | --- |
| 0 | core | — |
| 1 | util | ≤0 |
| 1 | math | ≤0 |
| 2 | color | ≤1 |
| 2 | io | ≤1 |
| 3 | ingest | ≤2 |
| 3 | scale | ≤2 |
| 4 | scene | ≤3 |
| 4 | data | ≤3 |
| 5 | media | ≤4 |
| 6 | raster | ≤5 |
| 6 | font | ≤5 |
| 7 | term | ≤6 |
| 7 | network | ≤6 |
| 8 | document | ≤7 |
| 8 | text_shaping | ≤7 |
| 9 | protocol | ≤8 |
| 10 | canvas | ≤9 |
| 11 | layout | ≤10 |
| 12 | chart | ≤11 |
| 12 | animation | ≤11 |
| 13 | graph | ≤12 |
| 14 | render | ≤13 |
| 15 | interaction | ≤14 |
| 16 | backend | ≤15 |
| 17 | dsl | ≤16 |
| 18 | widget | ≤17 |
| 19 | plugin | ≤18 |
| 20 | app | ≤19 |
| 21 | api | ≤20 |
| 21 | autoviz | ≤20 |
| 22 | gui | ≤21 |

判定顺序：禁止边（附三）→ 收窄边（附二）→ 层号（本表）。
### 附二、收窄规则（TERMCHART_NARROW_EDGES）

把模块级允许收窄为文件级白名单；登记后，该模块对的其余访问全部关闭。

| 收窄边（文件对） | 原因 | 效果 |
| --- | --- | --- |
| backend/snapshot/ansi_backend > render/sgr | 导出路径复用唯一 SGR 序列化原语 | backend>render 整体转白名单：仅 ansi_backend.hpp 可 include sgr.hpp，render 内其余文件对 backend 关闭 |

当前仅此一条。新增须写明原因，并在 PR 中说明为何不能放宽到模块级。

### 附三、禁止边（TERMCHART_FORBIDDEN_EDGES）

层号规则之外显式禁止；check_layers.py 优先判定，一票否决。

| 边 | 原因 | 层号是否已覆盖 |
| --- | --- | --- |
| backend > chart | backend 走 Document，不碰 chart 类型 | 否（16 ≥ 12），必须显式禁止 |
| chart > render | chart 不碰渲染管线，保住 to_document() | 是（14 > 12），显式记录 |
| render > interaction | 故意反向：interaction 要能 include render | 是（15 > 14），显式记录 |

### 附四、header-only 清单（由 header_only.txt 生成，禁手改）

| 层 | 文件 |
| --- | --- |
| L0 | core/attr.hpp core/bitmap.hpp core/color_depth.hpp core/component_identity.hpp core/node_handle.hpp core/node_handle_holder.hpp core/point.hpp core/rect.hpp core/rgb.hpp core/span_utils.hpp core/sub_rect.hpp core/unit.hpp |
| L1 | math/color_space math/geom/aabb math/geom/arc math/geom/bezier math/geom/circle math/geom/ellipse math/geom/plane math/geom/polygon math/geom/ray math/geom/segment math/geom/spline math/interpolate/interp_1d math/interpolate/interp_2d math/interpolate/interp_scattered math/interpolate/interpolate math/math math/matrix/mat2 math/matrix/mat2x3 math/matrix/mat3 math/matrix/mat4 math/matrix/mat_decompose math/matrix/mat_eigen math/matrix/matrix math/matrix/matrix_solve math/mesh/mesh_io math/mesh/mesh_prim math/mesh/mesh_repair math/mesh/mesh_simplify math/mesh/mesh_utils math/motion_curve.hpp math/numeric/ode math/numeric/optimize math/numeric/pca math/numeric/quadrature math/numeric/ransac math/numeric/root_finding math/numeric/sparse math/random/pcg32 math/random/random math/random/random_distro math/random/random_sobol math/roots/solve math/scalar/approx math/scalar/bezier math/scalar/exponential math/scalar/fixed_point math/scalar/poly math/scalar/power math/scalar/safe_math math/scalar/scalar_base math/scalar/special math/scalar/special_scalar math/scalar/trig_ext math/shape/bezier_fit math/shape/boolean2d math/shape/contour2d math/shape/convex2d math/shape/curve_measure math/shape/detail/scanline_core math/shape/fill_rule math/shape/hatch math/shape/polyline_offset math/shape/polyline_simplify math/shape/polyline_smooth math/shape/rounded_rect math/shape/stroke math/signal/fft math/signal/signal_convolve math/signal/signal_deriv_integral math/signal/signal_resample math/signal/signal_window math/spatial3d/affine3 math/spatial3d/ao math/spatial3d/atlas math/spatial3d/bbox_tree math/spatial3d/camera math/spatial3d/camera_controller math/spatial3d/clip math/spatial3d/clip_planes math/spatial3d/convex_hull math/spatial3d/coverage math/spatial3d/cross2 math/spatial3d/csg math/spatial3d/curvature math/spatial3d/delaunay3d math/spatial3d/depth_grid math/spatial3d/dual_contouring math/spatial3d/dual_quat math/spatial3d/euler math/spatial3d/fast_marching math/spatial3d/feature math/spatial3d/frustum math/spatial3d/half_edge math/spatial3d/hidden_line math/spatial3d/intersect3 math/spatial3d/kd_tree math/spatial3d/level_set math/spatial3d/lod math/spatial3d/marching_cubes math/spatial3d/marching_tetrahedra math/spatial3d/mat4 math/spatial3d/mesh math/spatial3d/mesh_spectral math/spatial3d/morton math/spatial3d/obb math/spatial3d/octree math/spatial3d/param_map math/spatial3d/pick math/spatial3d/point_cloud math/spatial3d/polygon_offset math/spatial3d/pose math/spatial3d/projection math/spatial3d/quadtree math/spatial3d/quat math/spatial3d/remesh math/spatial3d/rotation math/spatial3d/sample_triangle math/spatial3d/sdf math/spatial3d/shadow_map math/spatial3d/silhouette math/spatial3d/smoothing math/spatial3d/spatial_hash math/spatial3d/sphere math/spatial3d/subdivision math/spatial3d/surface_nets math/spatial3d/tangent_space math/spatial3d/texture math/spatial3d/transform math/spatial3d/transform_stack math/spatial3d/triangle math/spatial3d/triangulate math/spatial3d/viewport math/spatial3d/volume_grid math/spatial3d/voronoi3d math/spatial4d/bounds4 math/spatial4d/camera4 math/spatial4d/cross4 math/spatial4d/delaunay4 math/spatial4d/field4 math/spatial4d/field4_ops math/spatial4d/hopf math/spatial4d/hull4 math/spatial4d/hyperplane math/spatial4d/interp4 math/spatial4d/marching4 math/spatial4d/mat5 math/spatial4d/polytope4 math/spatial4d/projection4d math/spatial4d/rotation4 math/spatial4d/rotor4 math/spatial4d/simplex4 math/spatial4d/slice4 math/spatial4d/so4 math/spatial4d/so4_sampling math/spatial4d/transform4 math/stats/stats math/stats/stats_filter math/stats/stats_fit math/stats/stats_histogram math/strided_span math/vec/vec2 math/vec/vec3 math/vec/vec4 math/vec/vec_swizzle math/vec/vec_utils util/assert.hpp util/base64 util/bits.hpp util/math.hpp util/polymorph/any_props.hpp util/polymorph/component_ref.hpp util/polymorph/dispatch_policy.hpp util/polymorph/interface.hpp util/polymorph/small_any.hpp util/polymorph/type_id.hpp util/polymorph/vtable.hpp util/random.hpp |
| L2 | color/named_colors.hpp color/rgba color/theme color/theme_dark color/theme_light color/theme_mono color/theme_palette io/binary_reader io/char_predicate io/diagnostic io/stream_base |
| L3 | ingest/adapters/adapter_base ingest/adapters/excel_adapter ingest/adapters/parquet_adapter ingest/adapters/sql_adapter ingest/adapters/stream_adapter ingest/ingest ingest/schema/schema_builder ingest/schema/schema_spec ingest/utils/str_helpers ingest/utils/string_trim scale/band scale/category scale/linear scale/log scale/time |
| L4 | data data/conversion/astype data/conversion/conversion data/conversion/mask_convert data/core/array_iterator data/core/data_array data/core/dtype data/core/shape_stride data/creation/constants data/creation/create data/creation/from_buffer data/creation/meshgrid data/creation/sequences data/indexing/indexing data/indexing/take_put data/ops/accumulate data/ops/binary data/ops/clip data/ops/compare data/ops/logic data/ops/nan_ops data/ops/outer data/ops/reduce data/ops/unary data/ops/where data/reshape/expand_squeeze data/reshape/ravel_flatten data/reshape/reshape data/reshape/transpose data/sort_search/search data/sort_search/sort data/sort_search/unique data/transform/fillna data/transform/normalize data/transform/pad data/transform/roll data/transform/rolling data/transform/sampling data/utils/data_algo_aux scene/command.hpp |
| L5 | media/encoder/gpa/bit_ops media/encoder/gpa/metrics media/encoder/i_encoder media/image/bitmap media/image/convert media/image/field media/io/i_byte_sink media/io/memory_sink media/video/muxer/i_video_muxer |
| L6 | font/parse/glyph_curve.hpp |
| L7 | network/abort.hpp network/ack.hpp network/backpressure.hpp network/batch.hpp network/channel.hpp network/codec.hpp network/correlation.hpp network/deserialize.hpp network/dispatch.hpp network/envelope.hpp network/error_frame.hpp network/flush.hpp network/framing.hpp network/handshake.hpp network/heartbeat.hpp network/inbox.hpp network/message.hpp network/multiplex.hpp network/nack.hpp network/outbox.hpp network/protocol.hpp network/publish.hpp network/queue.hpp network/reconnect.hpp network/retry.hpp network/route.hpp network/schema.hpp network/serialize.hpp network/session_token.hpp network/stream.hpp network/subscribe.hpp network/transport.hpp network/versioned.hpp network/wire_format.hpp |
| L8 | document/span document/table_model text_shaping/cluster_width.hpp text_shaping/core/script text_shaping/types |
| L11 | layout/box layout/chart/annotation.hpp layout/chart/auto_margin.hpp layout/chart/axis.hpp layout/chart/box.hpp layout/chart/canvas_sink.hpp layout/chart/facet.hpp layout/chart/grid.hpp layout/chart/label.hpp layout/chart/label_avoid.hpp layout/chart/layout.hpp layout/chart/legend.hpp layout/chart/reference.hpp layout/chart/sink.hpp layout/chart/title.hpp layout/core/baseline_align.hpp layout/core/box_model.hpp layout/core/breakpoint.hpp layout/core/constraint.hpp layout/core/constraints.hpp layout/core/container_query.hpp layout/core/core_axis.hpp layout/core/flex.hpp layout/core/intrinsic.hpp layout/core/intrinsic_size.hpp layout/core/layout_cache.hpp layout/core/measure.hpp layout/core/overflow.hpp layout/core/solver.hpp layout/metrics.hpp |
| L12 | chart/context chart/series chart/spatial3d/annotation.hpp chart/spatial3d/annotation.hpp chart/spatial3d/axis.hpp chart/spatial3d/axis.hpp chart/spatial3d/band.hpp chart/spatial3d/band.hpp chart/spatial3d/bar.hpp chart/spatial3d/bar.hpp chart/spatial3d/billboard.hpp chart/spatial3d/billboard.hpp chart/spatial3d/box.hpp chart/spatial3d/box.hpp chart/spatial3d/camera_path.hpp chart/spatial3d/camera_path.hpp chart/spatial3d/clipbox.hpp chart/spatial3d/clipbox.hpp chart/spatial3d/common chart/spatial3d/common.hpp chart/spatial3d/common.hpp chart/spatial3d/compare3.hpp chart/spatial3d/compare3.hpp chart/spatial3d/compass.hpp chart/spatial3d/compass.hpp chart/spatial3d/contour.hpp chart/spatial3d/contour.hpp chart/spatial3d/density3.hpp chart/spatial3d/density3.hpp chart/spatial3d/depth_sort.hpp chart/spatial3d/depth_sort.hpp chart/spatial3d/error_bar.hpp chart/spatial3d/error_bar.hpp chart/spatial3d/exploded.hpp chart/spatial3d/exploded.hpp chart/spatial3d/fog.hpp chart/spatial3d/fog.hpp chart/spatial3d/ghost.hpp chart/spatial3d/ghost.hpp chart/spatial3d/ghost_trail.hpp chart/spatial3d/ghost_trail.hpp chart/spatial3d/glyph.hpp chart/spatial3d/glyph.hpp chart/spatial3d/hedgehog.hpp chart/spatial3d/hedgehog.hpp chart/spatial3d/hist_surface.hpp chart/spatial3d/hist_surface.hpp chart/spatial3d/histogram3.hpp chart/spatial3d/histogram3.hpp chart/spatial3d/hlr.hpp chart/spatial3d/hlr.hpp chart/spatial3d/implicit.hpp chart/spatial3d/implicit.hpp chart/spatial3d/iso_stack.hpp chart/spatial3d/iso_stack.hpp chart/spatial3d/isosurface_view.hpp chart/spatial3d/isosurface_view.hpp chart/spatial3d/label.hpp chart/spatial3d/label.hpp chart/spatial3d/legend.hpp chart/spatial3d/legend.hpp chart/spatial3d/lic.hpp chart/spatial3d/lic.hpp chart/spatial3d/mesh.hpp chart/spatial3d/mesh.hpp chart/spatial3d/particle.hpp chart/spatial3d/particle.hpp chart/spatial3d/polar3.hpp chart/spatial3d/polar3.hpp chart/spatial3d/quiver.hpp chart/spatial3d/quiver.hpp chart/spatial3d/raster_target.hpp chart/spatial3d/raster_target.hpp chart/spatial3d/ribbon.hpp chart/spatial3d/ribbon.hpp chart/spatial3d/ribbon_sankey.hpp chart/spatial3d/ribbon_sankey.hpp chart/spatial3d/scatter chart/spatial3d/scatter.hpp chart/spatial3d/scatter.hpp chart/spatial3d/scene3d.hpp chart/spatial3d/scene3d.hpp chart/spatial3d/slice_view.hpp chart/spatial3d/slice_view.hpp chart/spatial3d/stem.hpp chart/spatial3d/stem.hpp chart/spatial3d/stream.hpp chart/spatial3d/stream.hpp chart/spatial3d/stream_surface.hpp chart/spatial3d/stream_surface.hpp chart/spatial3d/surface chart/spatial3d/surface.hpp chart/spatial3d/surface.hpp chart/spatial3d/surface_param.hpp chart/spatial3d/surface_param.hpp chart/spatial3d/terrain.hpp chart/spatial3d/terrain.hpp chart/spatial3d/trajectory.hpp chart/spatial3d/trajectory.hpp chart/spatial3d/tree_map3.hpp chart/spatial3d/tree_map3.hpp chart/spatial3d/tube.hpp chart/spatial3d/tube.hpp chart/spatial3d/vector_surface.hpp chart/spatial3d/vector_surface.hpp chart/spatial3d/violin.hpp chart/spatial3d/violin.hpp chart/spatial3d/volume_view.hpp chart/spatial3d/volume_view.hpp chart/spatial3d/voxel_view.hpp chart/spatial3d/voxel_view.hpp chart/spatial3d/waterfall.hpp chart/spatial3d/waterfall.hpp chart/spatial3d/wire.hpp chart/spatial3d/wire.hpp chart/spatial3d/zbuffer.hpp chart/spatial3d/zbuffer.hpp chart/spatial4d/bubble4.hpp chart/spatial4d/bubble4.hpp chart/spatial4d/cell_shade.hpp chart/spatial4d/cell_shade.hpp chart/spatial4d/cloud.hpp chart/spatial4d/cloud.hpp chart/spatial4d/contour4.hpp chart/spatial4d/contour4.hpp chart/spatial4d/density.hpp chart/spatial4d/density.hpp chart/spatial4d/depth.hpp chart/spatial4d/depth.hpp chart/spatial4d/hopf_view.hpp chart/spatial4d/hopf_view.hpp chart/spatial4d/hull_view.hpp chart/spatial4d/hull_view.hpp chart/spatial4d/hyperplane_arrangement.hpp chart/spatial4d/hyperplane_arrangement.hpp chart/spatial4d/hypersurface.hpp chart/spatial4d/hypersurface.hpp chart/spatial4d/interference4.hpp chart/spatial4d/interference4.hpp chart/spatial4d/isovolume.hpp chart/spatial4d/isovolume.hpp chart/spatial4d/lattice.hpp chart/spatial4d/lattice.hpp chart/spatial4d/legend.hpp chart/spatial4d/legend.hpp chart/spatial4d/montage.hpp chart/spatial4d/montage.hpp chart/spatial4d/pairplot4.hpp chart/spatial4d/pairplot4.hpp chart/spatial4d/parallel.hpp chart/spatial4d/parallel.hpp chart/spatial4d/polytope_view.hpp chart/spatial4d/polytope_view.hpp chart/spatial4d/quiver.hpp chart/spatial4d/quiver.hpp chart/spatial4d/rotation_anim.hpp chart/spatial4d/rotation_anim.hpp chart/spatial4d/scene4d.hpp chart/spatial4d/scene4d.hpp chart/spatial4d/schlegel.hpp chart/spatial4d/schlegel.hpp chart/spatial4d/slice_view.hpp chart/spatial4d/slice_view.hpp chart/spatial4d/so4_orbit.hpp chart/spatial4d/so4_orbit.hpp chart/spatial4d/spherechart.hpp chart/spatial4d/spherechart.hpp chart/spatial4d/stream.hpp chart/spatial4d/stream.hpp chart/spatial4d/trajectory.hpp chart/spatial4d/trajectory.hpp chart/spatial4d/volume4.hpp chart/spatial4d/volume4.hpp chart/spatial4d/wire chart/spatial4d/wire.hpp chart/spatial4d/wire.hpp chart/spatial4d/zbuffer4.hpp chart/spatial4d/zbuffer4.hpp |
| L13 | graph/attributes graph/route/junction |
| L14 | render/present.hpp |
| L15 | interaction/chord_timeout.hpp interaction/detail/overlay_cells interaction/event interaction/key interaction/key_chord.hpp interaction/keymap.hpp interaction/keymap_presets.hpp interaction/mouse interaction/repeat_last.hpp |
| L16 | backend/adapter/ansi/alter_screen.hpp backend/adapter/ansi/box_drawing.hpp backend/adapter/ansi/braille_canvas.hpp backend/adapter/ansi/char_frame.hpp backend/adapter/ansi/color_quantize.hpp backend/adapter/ansi/cursor.hpp backend/adapter/ansi/damage_flush.hpp backend/adapter/ansi/double_buffer.hpp backend/adapter/ansi/draw_fill.hpp backend/adapter/ansi/draw_line.hpp backend/adapter/ansi/draw_text.hpp backend/adapter/ansi/focus_report.hpp backend/adapter/ansi/image_fallback.hpp backend/adapter/ansi/keymap_ansi.hpp backend/adapter/ansi/mouse_report.hpp backend/adapter/ansi/paste_bracket.hpp backend/adapter/ansi/refresh_policy.hpp backend/adapter/ansi/resize_handler.hpp backend/adapter/ansi/size_probe.hpp backend/adapter/ansi/surface.hpp backend/adapter/ansi/title.hpp backend/adapter/headless/assert_hooks.hpp backend/adapter/headless/caps_override.hpp backend/adapter/headless/diff_hook.hpp backend/adapter/headless/fake_clock_bridge.hpp backend/adapter/headless/fake_input.hpp backend/adapter/headless/frame_capture.hpp backend/adapter/headless/golden_writer.hpp backend/adapter/headless/locale_fix.hpp backend/adapter/headless/matrix_runner.hpp backend/adapter/headless/report.hpp backend/adapter/headless/seed_fix.hpp backend/adapter/headless/surface.hpp backend/adapter/png/antialias.hpp backend/adapter/png/blend.hpp backend/adapter/png/clip_mask.hpp backend/adapter/png/dither.hpp backend/adapter/png/dpi.hpp backend/adapter/png/font_resolve.hpp backend/adapter/png/gamma.hpp backend/adapter/png/glyph_raster.hpp backend/adapter/png/hinting.hpp backend/adapter/png/line_raster.hpp backend/adapter/png/painter.hpp backend/adapter/png/path_fill.hpp backend/adapter/png/png_colormap.hpp backend/adapter/png/png_scale.hpp backend/adapter/png/snapshot_hook.hpp backend/adapter/png/surface.hpp backend/adapter/png/text_layout.hpp backend/adapter/tk/native_surface.hpp backend/adapter/tk/surface.hpp backend/adapter/tk/tk_canvas.hpp backend/adapter/tk/tk_clipboard.hpp backend/adapter/tk/tk_cursor.hpp backend/adapter/tk/tk_dialog.hpp backend/adapter/tk/tk_dispatch.hpp backend/adapter/tk/tk_dnd.hpp backend/adapter/tk/tk_dpi.hpp backend/adapter/tk/tk_draw.hpp backend/adapter/tk/tk_event_map.hpp backend/adapter/tk/tk_focus.hpp backend/adapter/tk/tk_font.hpp backend/adapter/tk/tk_graphics.hpp backend/adapter/tk/tk_icon.hpp backend/adapter/tk/tk_idle.hpp backend/adapter/tk/tk_image.hpp backend/adapter/tk/tk_ime.hpp backend/adapter/tk/tk_key.hpp backend/adapter/tk/tk_layout.hpp backend/adapter/tk/tk_loop.hpp backend/adapter/tk/tk_measure.hpp backend/adapter/tk/tk_menu.hpp backend/adapter/tk/tk_notify.hpp backend/adapter/tk/tk_pixmap.hpp backend/adapter/tk/tk_pointer.hpp backend/adapter/tk/tk_scrollbar.hpp backend/adapter/tk/tk_session.hpp backend/adapter/tk/tk_shortcut.hpp backend/adapter/tk/tk_style.hpp backend/adapter/tk/tk_text.hpp backend/adapter/tk/tk_theme.hpp backend/adapter/tk/tk_timer.hpp backend/adapter/tk/tk_titlebar.hpp backend/adapter/tk/tk_tray.hpp backend/adapter/tk/tk_wheel.hpp backend/adapter/tk/tk_widget.hpp backend/adapter/tk/window.hpp backend/adapter/web/a11y_inject.hpp backend/adapter/web/animation_frame.hpp backend/adapter/web/aria_map.hpp backend/adapter/web/canvas_paint.hpp backend/adapter/web/clipboard.hpp backend/adapter/web/console_bridge.hpp backend/adapter/web/css_vars.hpp backend/adapter/web/cursor_style.hpp backend/adapter/web/deeplink.hpp backend/adapter/web/dom_patch.hpp backend/adapter/web/drag.hpp backend/adapter/web/drop.hpp backend/adapter/web/error_overlay.hpp backend/adapter/web/export_hooks.hpp backend/adapter/web/focus.hpp backend/adapter/web/font_metrics.hpp backend/adapter/web/grapheme_map.hpp backend/adapter/web/history_sync.hpp backend/adapter/web/hit_test.hpp backend/adapter/web/hydration.hpp backend/adapter/web/idle.hpp backend/adapter/web/ime.hpp backend/adapter/web/intersection.hpp backend/adapter/web/keyboard.hpp backend/adapter/web/measure.hpp backend/adapter/web/perf_marks.hpp backend/adapter/web/pointer.hpp backend/adapter/web/portal.hpp backend/adapter/web/print.hpp backend/adapter/web/resize_observe.hpp backend/adapter/web/router_sync.hpp backend/adapter/web/scroll.hpp backend/adapter/web/selection.hpp backend/adapter/web/surface.hpp backend/adapter/web/suspense.hpp backend/adapter/web/svg_paint.hpp backend/adapter/web/text_wrap.hpp backend/adapter/web/theme_vars.hpp backend/adapter/web/touch.hpp backend/adapter/web/virtual_scroll.hpp backend/adapter/web/visibility.hpp backend/adapter/web/wheel.hpp backend/host/a11y_sink.hpp backend/host/adapter_ansi.hpp backend/host/adapter_headless.hpp backend/host/adapter_tk.hpp backend/host/capability.hpp backend/host/clipboard_port.hpp backend/host/clock.hpp backend/host/degrade.hpp backend/host/embedded.hpp backend/host/file_dialog.hpp backend/host/host.hpp backend/host/input_source.hpp backend/host/negotiate.hpp backend/host/surface.hpp backend/host/target_matrix.hpp backend/vector/svg_entities backend/web/animation_scheduler.hpp backend/web/asset_cache.hpp backend/web/clipboard_export.hpp backend/web/clipboard_import.hpp backend/web/crypto.hpp backend/web/csp.hpp backend/web/csrf.hpp backend/web/dom_bridge.hpp backend/web/download_mgr.hpp backend/web/embed_code.hpp backend/web/export.hpp backend/web/html_snapshot.hpp backend/web/incremental.hpp backend/web/json_state.hpp backend/web/layout_measure.hpp backend/web/memory_bridge.hpp backend/web/module_loader.hpp backend/web/offscreen_canvas.hpp backend/web/origin_check.hpp backend/web/pdf_stub.hpp backend/web/permission_prompt.hpp backend/web/png_export.hpp backend/web/runtime.hpp backend/web/sandbox_origin.hpp backend/web/scroll_observer.hpp backend/web/secure_storage.hpp backend/web/security.hpp backend/web/share_link.hpp backend/web/shim.hpp backend/web/storage_quota.hpp backend/web/svg_export.hpp backend/web/trust_policy.hpp backend/web/worker_bridge.hpp |
| L17 | dsl/json |
| L18 | widget/a11y/a11y_tree_export.hpp widget/a11y/announce.hpp widget/a11y/aria.hpp widget/a11y/aria_describedby.hpp widget/a11y/aria_live.hpp widget/a11y/cursor_visibility.hpp widget/a11y/focus_manager.hpp widget/a11y/focus_trap.hpp widget/a11y/forced_colors.hpp widget/a11y/high_contrast.hpp widget/a11y/hit_target.hpp widget/a11y/keyboard_nav.hpp widget/a11y/landmark.hpp widget/a11y/reduced_motion.hpp widget/a11y/roving_tabindex.hpp widget/a11y/screen_reader_bridge.hpp widget/a11y/skip_link.hpp widget/a11y/text_scale.hpp widget/atom/badge.hpp widget/atom/empty_state.hpp widget/atom/gauge.hpp widget/atom/metric_tile.hpp widget/atom/progress.hpp widget/atom/skeleton.hpp widget/atom/sparkline.hpp widget/atom/stat.hpp widget/atom/tag.hpp widget/behavior.hpp widget/behaviors.hpp widget/binding/async_binding.hpp widget/binding/collection_binding.hpp widget/binding/data_binding.hpp widget/binding/format_binding.hpp widget/binding/refresh_policy.hpp widget/binding/validation_binding.hpp widget/border widget/chart/annotation_layer.hpp widget/chart/axis_editor.hpp widget/chart/brush_layer.hpp widget/chart/chart_error_state.hpp widget/chart/chart_export_menu.hpp widget/chart/chart_loading_state.hpp widget/chart/chart_panel.hpp widget/chart/chart_preset_picker.hpp widget/chart/chart_toolbar.hpp widget/chart/chart_widget.hpp widget/chart/crosshair_layer.hpp widget/chart/dashboard_grid.hpp widget/chart/data_probe.hpp widget/chart/legend_group.hpp widget/chart/legend_widget.hpp widget/chart/link_layer.hpp widget/chart/selection_sync.hpp widget/chart/tooltip_layer.hpp widget/component_base.hpp widget/containment.hpp widget/core/animation_driver.hpp widget/core/component.hpp widget/core/composition.hpp widget/core/context.hpp widget/core/controlled.hpp widget/core/devtools_hook.hpp widget/core/drag_layer.hpp widget/core/drag_source.hpp widget/core/drop_target.hpp widget/core/error_boundary.hpp widget/core/fragment.hpp widget/core/gesture.hpp widget/core/hotkey_scope.hpp widget/core/key_id.hpp widget/core/lazy.hpp widget/core/lifecycle.hpp widget/core/memo.hpp widget/core/mount.hpp widget/core/portal.hpp widget/core/props.hpp widget/core/reconcile.hpp widget/core/ref.hpp widget/core/size_observer.hpp widget/core/slot.hpp widget/core/state.hpp widget/core/suspense.hpp widget/core/test_id.hpp widget/core/transition.hpp widget/core/visibility_observer.hpp widget/data/card.hpp widget/data/cell_editor.hpp widget/data/cell_renderer.hpp widget/data/column_pin.hpp widget/data/column_reorder.hpp widget/data/column_resize.hpp widget/data/comparison_view.hpp widget/data/csv_viewer.hpp widget/data/detail_panel.hpp widget/data/heatmap_matrix.hpp widget/data/hex_viewer.hpp widget/data/json_viewer.hpp widget/data/kpi_board.hpp widget/data/kv_list.hpp widget/data/log_stream.hpp widget/data/master_detail.hpp widget/data/media_view.hpp widget/data/property_grid.hpp widget/data/row_drag.hpp widget/data/table_aggregate.hpp widget/data/table_editable.hpp widget/data/table_filter_builder.hpp widget/data/table_frozen.hpp widget/data/table_group.hpp widget/data/table_tree.hpp widget/data/table_virtual.hpp widget/data/thumbnail_grid.hpp widget/data/timeline.hpp widget/data/tree_table.hpp widget/data/virtual_grid.hpp widget/data/virtual_list.hpp widget/data/xml_viewer.hpp widget/data/yaml_viewer.hpp widget/devtools/a11y.hpp widget/devtools/a11y_audit_panel.hpp widget/devtools/binding.hpp widget/devtools/catalog.hpp widget/devtools/chart_embed.hpp widget/devtools/core.hpp widget/devtools/data.hpp widget/devtools/form.hpp widget/devtools/interaction_recorder.hpp widget/devtools/layout.hpp widget/devtools/matrix_preview.hpp widget/devtools/nav.hpp widget/devtools/overlay.hpp widget/devtools/prop_editor.hpp widget/devtools/screenshot_runner.hpp widget/devtools/state.hpp widget/devtools/story.hpp widget/devtools/text.hpp widget/devtools/theme.hpp widget/devtools/token_inspector.hpp widget/devtools/widget.hpp widget/element.hpp widget/focus_order.hpp widget/focus_visual.hpp widget/form/autocomplete.hpp widget/form/button.hpp widget/form/cascader.hpp widget/form/checkbox.hpp widget/form/checkbox_group.hpp widget/form/color_picker.hpp widget/form/combobox.hpp widget/form/command_input.hpp widget/form/conditional_field.hpp widget/form/currency_input.hpp widget/form/date_picker.hpp widget/form/date_range_picker.hpp widget/form/datetime_picker.hpp widget/form/dropzone.hpp widget/form/file_picker.hpp widget/form/form_field.hpp widget/form/form_group.hpp widget/form/key_value_editor.hpp widget/form/masked_input.hpp widget/form/mentions.hpp widget/form/month_picker.hpp widget/form/number_input.hpp widget/form/otp_input.hpp widget/form/password_input.hpp widget/form/percent_input.hpp widget/form/quarter_picker.hpp widget/form/radio.hpp widget/form/radio_group.hpp widget/form/range_slider.hpp widget/form/rating.hpp widget/form/repeatable_group.hpp widget/form/slider.hpp widget/form/switch.hpp widget/form/tag_input.hpp widget/form/text_input.hpp widget/form/time_picker.hpp widget/form/toggle.hpp widget/form/transfer.hpp widget/form/tree_select.hpp widget/form/upload.hpp widget/form/validation.hpp widget/form/week_picker.hpp widget/intent.hpp widget/interaction/focus_scope.hpp widget/interaction/pointer.hpp widget/invalidation.hpp widget/layout/absolute.hpp widget/layout/align.hpp widget/layout/aspect_ratio.hpp widget/layout/center.hpp widget/layout/inset.hpp widget/layout/masonry.hpp widget/layout/resize_observer_layout.hpp widget/layout/spacer.hpp widget/layout/splitter.hpp widget/layout/stack.hpp widget/layout/sticky.hpp widget/layout/table_layout.hpp widget/layout/wrap_flow.hpp widget/nav/accordion.hpp widget/nav/back_forward.hpp widget/nav/breadcrumb.hpp widget/nav/command_bar.hpp widget/nav/filter_bar.hpp widget/nav/find_bar.hpp widget/nav/link.hpp widget/nav/menu.hpp widget/nav/menu_bar.hpp widget/nav/nav_rail.hpp widget/nav/outline.hpp widget/nav/pagination.hpp widget/nav/quick_open.hpp widget/nav/sidebar.hpp widget/nav/status_bar.hpp widget/nav/stepper.hpp widget/nav/tab_bar.hpp widget/nav/tab_drag.hpp widget/nav/tabs.hpp widget/nav/toolbar.hpp widget/nav/tree_view.hpp widget/nav/workspace_tabs.hpp widget/node_arena.hpp widget/node_desc.hpp widget/overlay/alert_dialog.hpp widget/overlay/anchor.hpp widget/overlay/confirm.hpp widget/overlay/context_menu.hpp widget/overlay/dialog.hpp widget/overlay/drawer.hpp widget/overlay/dropdown.hpp widget/overlay/floating_panel.hpp widget/overlay/hover_card.hpp widget/overlay/lightbox.hpp widget/overlay/notification_center.hpp widget/overlay/overlay_router.hpp widget/overlay/popconfirm.hpp widget/overlay/popover.hpp widget/overlay/prompt.hpp widget/overlay/sheet.hpp widget/overlay/snackbar_queue.hpp widget/overlay/submenu.hpp widget/overlay/tooltip.hpp widget/overlay/tooltip_group.hpp widget/overlay/tour.hpp widget/role.hpp widget/state/atom.hpp widget/state/computed.hpp widget/state/devtools_hook.hpp widget/state/effect.hpp widget/state/reducer.hpp widget/state/selector.hpp widget/state/state_store.hpp widget/state/subscription.hpp widget/state_slot.hpp widget/store.hpp widget/style/scope.hpp widget/style/token.hpp widget/style_registry.hpp widget/style_sheet widget/styles widget/text/bidi_engine.hpp widget/text/clipboard_bridge.hpp widget/text/code_view.hpp widget/text/diff_view.hpp widget/text/editor.hpp widget/text/editor_bracket.hpp widget/text/editor_command.hpp widget/text/editor_completion.hpp widget/text/editor_diagnostics.hpp widget/text/editor_find.hpp widget/text/editor_fold.hpp widget/text/editor_history.hpp widget/text/editor_hover.hpp widget/text/editor_indent.hpp widget/text/editor_inline_hint.hpp widget/text/editor_minimap.hpp widget/text/editor_multi_cursor.hpp widget/text/editor_replace.hpp widget/text/editor_selection.hpp widget/text/inline_code.hpp widget/text/markdown_view.hpp widget/text/rich_text.hpp widget/text/search_bar.hpp widget/text/tab_stops.hpp widget/text/text_block.hpp widget/text/text_layout_cache.hpp widget/text/wrap_engine.hpp widget/theme widget/theme/color_scheme_derive.hpp widget/theme/contrast_audit.hpp widget/theme/density.hpp widget/theme/density_map.hpp widget/theme/elevation.hpp widget/theme/icon_set.hpp widget/theme/palette_bridge.hpp widget/theme/radius_scale.hpp widget/theme/spacing_scale.hpp widget/theme/theme_compose.hpp widget/theme/theme_loader.hpp widget/theme/theme_snapshot.hpp widget/theme/theme_variant.hpp widget/theme/token_inheritance.hpp widget/theme/token_resolver.hpp widget/theme/typography_scale.hpp widget/theme_dark widget/theme_light widget/theme_mono widget/virtual/height_index.hpp widget/virtual/virtual_list.hpp |
| L19 | plugin/api_abi.hpp plugin/conformance.hpp plugin/dependency.hpp plugin/descriptor.hpp plugin/discovery.hpp plugin/extension_point.hpp plugin/hot_reload.hpp plugin/lifecycle.hpp plugin/loader_shared.hpp plugin/loader_static.hpp plugin/permissions.hpp plugin/plugin_error.hpp plugin/plugin_registry.hpp plugin/quarantine.hpp plugin/sandbox.hpp plugin/signature.hpp plugin/telemetry.hpp plugin/version.hpp |
| L20 | app/command/action.hpp app/command/alias.hpp app/command/args_schema.hpp app/command/command_spec.hpp app/command/completion.hpp app/command/guard.hpp app/command/history.hpp app/command/macro.hpp app/command/palette.hpp app/command/registry.hpp app/command/scope.hpp app/command/script_runner.hpp app/command/serialization.hpp app/command/undo_stack.hpp app/command/which_key.hpp app/config/cli_parser.hpp app/config/config_diff.hpp app/config/config_loader.hpp app/config/config_merge.hpp app/config/config_migration.hpp app/config/config_schema.hpp app/config/config_scope.hpp app/config/config_validate.hpp app/config/config_watch.hpp app/config/env_overlay.hpp app/config/feature_flag.hpp app/config/profile.hpp app/config/secrets.hpp app/config/usage_gen.hpp app/diag/assertion.hpp app/diag/benchmark_harness.hpp app/diag/bug_report.hpp app/diag/diag_log.hpp app/diag/diag_metrics.hpp app/diag/dump_writer.hpp app/diag/event_log.hpp app/diag/frame_timeline.hpp app/diag/health_check.hpp app/diag/heap_track.hpp app/diag/inspector.hpp app/diag/layout_stats.hpp app/diag/log_sink.hpp app/diag/memory_snapshot.hpp app/diag/profiler_hook.hpp app/diag/render_stats.hpp app/diag/replay.hpp app/diag/stack_trace.hpp app/diag/symbol_resolve.hpp app/diag/trace.hpp app/doc/autosave.hpp app/doc/backend_embedded.hpp app/doc/backend_file.hpp app/doc/backend_remote.hpp app/doc/close_guard.hpp app/doc/conflict_resolve.hpp app/doc/dirty_tracker.hpp app/doc/document.hpp app/doc/document_store.hpp app/doc/document_type.hpp app/doc/document_view.hpp app/doc/encoding_detect.hpp app/doc/export_pipeline.hpp app/doc/external_change.hpp app/doc/file_watch.hpp app/doc/format_detect.hpp app/doc/import_pipeline.hpp app/doc/layout_state.hpp app/doc/migration.hpp app/doc/newline_detect.hpp app/doc/persist.hpp app/doc/recents.hpp app/doc/reopen_closed.hpp app/doc/save_pipeline.hpp app/doc/snapshot_history.hpp app/doc/split_view.hpp app/doc/workspace.hpp app/extension/registry.hpp app/frame_scheduler.hpp app/i18n/catalog.hpp app/i18n/collation.hpp app/i18n/fallback_chain.hpp app/i18n/i18n_format.hpp app/i18n/i18n_lint.hpp app/i18n/locale.hpp app/i18n/message_extract.hpp app/i18n/plural_rules.hpp app/i18n/pseudo.hpp app/i18n/relative_time.hpp app/i18n/rtl.hpp app/i18n/translator.hpp app/runtime/actor.hpp app/runtime/backpressure.hpp app/runtime/cancellation.hpp app/runtime/crash_guard.hpp app/runtime/frame_budget.hpp app/runtime/hot_restart.hpp app/runtime/idle_task.hpp app/runtime/job_queue.hpp app/runtime/lifecycle.hpp app/runtime/lifecycle_hooks.hpp app/runtime/mailbox.hpp app/runtime/plugin_host.hpp app/runtime/priority_queue.hpp app/runtime/promise.hpp app/runtime/resource_pool.hpp app/runtime/scheduler.hpp app/runtime/signal_bridge.hpp app/runtime/timer_wheel.hpp app/runtime/watchdog.hpp app/security/audit_log.hpp app/security/path_guard.hpp app/security/permission_prompt.hpp app/security/sandbox_policy.hpp app/security/secret_redaction.hpp app/security/trust_store.hpp app/session/crash_session.hpp app/session/multi_session.hpp app/session/session_catalog.hpp app/session/session_restore.hpp app/session/session_store.hpp app/session/session_sync.hpp app/telemetry/anonymize.hpp app/telemetry/batch.hpp app/telemetry/endpoint.hpp app/telemetry/opt_in.hpp app/test/assertion_helpers.hpp app/test/coverage_hooks.hpp app/test/fake_clock.hpp app/test/fixture.hpp app/test/fuzz_driver.hpp app/test/fuzzy_compare.hpp app/test/golden_manager.hpp app/test/input_script.hpp app/test/matrix_runner.hpp app/test/record_replay.hpp app/test/region_diff.hpp app/test/scenario.hpp app/test/snapshot.hpp app/window/floating_window.hpp app/window/focus_router.hpp app/window/fullscreen.hpp app/window/layout_persist_hook.hpp app/window/layout_preset.hpp app/window/overlay_stack.hpp app/window/pane.hpp app/window/pane_drag.hpp app/window/pane_resize.hpp app/window/splitter_tree.hpp app/window/tab_group.hpp app/window/title_bar.hpp app/window/window.hpp app/window/window_manager.hpp app/window/window_state.hpp app/window/zoom_level.hpp |
| L21 | autoviz/autoviz autoviz/candidate |
### 附五、实现状态勘误（2026-10-14 全量审计）

> structure.md 按"每类型一个文件"规划，但实现侧为降低维护成本采用了更紧凑的组织
> （单文件 + 枚举 / 统一入口）。以下规划文件**功能已完整实现**，仅未拆成独立文件，
> 不属于漏建；请勿据此重复创建。

| 规划文件 | 实际实现位置 | 说明 |
| --- | --- | --- |
| graph/shape/{box,ellipse,diamond,hexagon,stadium,cylinder,icon}.hpp | graph/shape/shape.hpp + shape.cpp（ShapeKind 枚举 + build_shape 分支全覆盖） | 8 种形状全实现 |
| graph/route/orthogonal.hpp, straight.hpp | graph/route/route.cpp（RouteStyle::Orthogonal/Straight + orthogonal_path） | 正交/直线路由全实现 |
| graph/layout/grid.hpp | graph/layout/layout.cpp（layout_grid） | 网格布局已实现 |
| backend/vector/png_native.hpp | gui/scene_renderer.cpp（FreeType 位图 PNG 导出） | PNG 位图能力已实现 |

**命名漂移**（功能在，仅文件名不同）：chart/cartesian 实际为 `line_chart.hpp` / `bar_chart.hpp` / `scatter_chart.hpp`（structure.md 用短名 `line`/`bar`/`scatter`.hpp）。

**真实功能缺口（补建进度）**：
- graph/layout/sugiyama.hpp：✅ 已补（在 `layout_layered` 之上加 median/barycenter 双向扫描交叉最小化）
- scale/{time,category,band}.hpp：✅ 已补（header-only 子类 + `src/scale/registry.cpp` 接入 `ScaleRegistry`）
- raster/sextant.hpp：✅ 已补（2×3 六分仪字符；`RasterKind` 枚举 + `rasterizer.cpp`/`registry.cpp`/`auto_select.cpp` 4 处 switch 同步）
- render/compositor.hpp：✅ 已补（多 `CellBuffer` 按偏移合成，空格透出下层）
- widget/ 控件文件：✅ 已补（container/vbox/hbox/grid_layout/dock/panel/scroll 各带 `.cpp`；border/styles/style_sheet/theme 为 header-only；`theme` 以 theme_dark/light/mono 三常量表 + `theme.hpp` 聚合，非单文件）
- 顶层 termchart_full.hpp：✅ 已补（`tools/gen_full_header.py` 自动 glob 生成，319 个 include）
- 平行栈 `include/termchart_gui/`：✅ **已落地脚手架 + 交互件 + 双参考后端**（独立 header-only 库 `termchart_gui`，链接 `termchart`；复用 `termchart::gui` 的 font/scene_renderer 做渲染与文本核心，不再重复 `render/scene_renderer`）。覆盖 `layout/`(constraint/flex/grid/layout)、`widget_tree/`(node/widget/container/mount/reconcile + 控件 label/button/slider/checkbox/progress_bar + 组合图 chart_widget)、`native_loop/`(event/loop/dispatcher/invalidate/timer)、`backend_tk/`(backend/tk_window/tk_canvas/tk_event_map + **两种零依赖参考后端**：无头 `BitmapCanvas`/`HeadlessBackend`、终端 `TuiBackend`/`tui_backend`)、`render/`(style_map)。`src_gui/` 因 header-only 未另建。`BitmapCanvas::draw_text` 已接 `termchart::gui` 5×7 点阵字体（advance=6/格高=8）。详见下方说明；端到端示例见 `examples/57_gui_app.cpp`（控件树→无头挂载→绘制→PNG）与 `examples/61_gui_terminal.cpp`（TuiBackend 真彩 halfblock 刷终端）、`examples/65_gui_interactive.cpp`（事件驱动交互闭环），均已登记 ctest。

> **关于 termchart_gui 平行栈**：gui 的复用边界只到 `scene`（L4）及以下（`layout/widget/interaction/app` 由 GUI 自写），因此 `termchart_gui` 是**独立顶层库**（与 `termchart` 并列，不在 `include/termchart/` 分层体系内），不碰 `cell`/`SGR`/`CellBuffer`。渲染核心（`gui/font` + `gui/scene_renderer`）已在 `termchart::gui`（层 22）先期落地，平行栈直接复用，故未再建 `render/scene_renderer`。`backend_tk` 提供抽象接口 + **两种零依赖参考后端**：无头 `HeadlessBackend`（`termchart::media::image::Bitmap` 当画布、内部队列当事件源，供无窗口系统下编译/测试）与终端 `TuiBackend`（`bitmap_to_halfblock` 把位图用 `▀` 上半块按真彩 SGR 刷终端，颜色经 `color::resolve` 按深度量化）；接真实 tk（Qt/Tk/Win32）时只需替换 backend 实现，`widget_tree/layout/native_loop` 不动——但真实 GUI 工具包需外部依赖 + 编译型平台代码，违背零强制依赖硬约束，故归为可选插件、不进核心。**现已落地 Win32 可选插件**（`plugins/gui_win32`，CMake 选项 `TERMCHART_BUILD_GUI_WIN32` 默认关）：真窗口 + 离屏 Bitmap + GDI `StretchDIBits` 上屏 + OS 消息泵产事件，`<windows.h>` 关在 `.cpp`、公开头 PIMPL；`--smoke` 实证建窗→渲染→干净退出。三种零依赖/系统级后端并列：无头 `HeadlessBackend`、终端 `TuiBackend`、原生 `Win32Backend`；Qt/Tk 后续研究。**组合图表控件** `widget_tree/chart_widget`：数据 → Scene → `SceneRenderer` 光栅化缓存 → 新增 `TkCanvas::blit` 原语贴上屏（`BitmapCanvas` alpha 合成 + `opacity`；面积因 SceneRenderer 不填任意多边形而用逐列填充矩形，并经 `blit` opacity≈0.45 半透明合成到柱子之上——alpha 在合成层做，Scene IR 不带透明度）；悬停命中画信息框、Resize 自适应重排、resize 带 smoothstep 过渡动画（`tick(dt)` 驱动，Win32 双缓冲平滑 / TUI 硬切）；示例 `plugins/gui_win32/example/chart_demo`（原生窗口演示悬停 + 缩放 + 过渡动画）。本栈经 `tests/unit/gui/test_gui_stack.cpp` 锁定（坐标/命中/量化/绘制/定时器/差异更新/控件交互/halfblock/combo 渲染/悬停/缩放自适应）。
