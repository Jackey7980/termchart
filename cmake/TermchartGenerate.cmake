# TermchartGenerate.cmake —— 生成规则与"生成物无 diff"校验
#
# 生成物清单（禁手改，改了生成器必须重跑）：
#   include/termchart/detail/*.hpp        ← tools/gen_*.py
#   docs/structure.md 附一 / 附四               ← tools/gen_module_graph.py（读 TermchartModules.cmake）
#   docs/reference/module_matrix.md       ← 同上
#   single_include/termchart.hpp          ← tools/gen_single_header.py（阶段 7）
#
# check_generated 目标跑全部 --check，任何一项过期即非零退出（CI 强制）。

find_package(Python3 COMPONENTS Interpreter QUIET)

set(_gen_dir "${CMAKE_CURRENT_SOURCE_DIR}/tools")

function(_termchart_add_py_target name script)
    # 可选附加参数（cmakeARGN 除 name/script 外原样传给脚本，如 --build-dir）。
    if(NOT Python3_Interpreter_FOUND)
        return()
    endif()
    add_custom_target(${name}
        COMMAND ${Python3_EXECUTABLE} "${_gen_dir}/${script}" ${ARGN}
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        COMMENT "运行 ${script}"
        VERBATIM)
endfunction()

_termchart_add_py_target(generate_unicode_tables gen_unicode_tables.py)
_termchart_add_py_target(generate_grapheme_tables gen_grapheme_tables.py)
_termchart_add_py_target(generate_braille_table gen_braille_table.py)
_termchart_add_py_target(generate_turbo_table gen_turbo_table.py)
_termchart_add_py_target(generate_dsl_samples gen_dsl_samples.py)
# 夹具（sample_data / sample_graph / sample_grapheme）：同样是"生成器 + 产物 + --check"
_termchart_add_py_target(generate_fixtures gen_fixtures.py)
# 地图 GeoJSON 样本校验：产物在 assets/maps/*.json，--check 校验合法性
_termchart_add_py_target(generate_geojson_samples gen_geojson_samples.py)
_termchart_add_py_target(generate_module_graph gen_module_graph.py)
_termchart_add_py_target(generate_api_docs gen_api_docs.py)
_termchart_add_py_target(generate_stats gen_stats.py)
# 阶段 7：单头产物（拓扑排序 + 去重 + 自包含），纯头拼接，--check 可进护栏。
_termchart_add_py_target(generate_single_header gen_single_header.py)
# gallery 生成依赖"已构建的示例二进制"：--build-dir 用当前构建目录；
# 但 --check 是纯静态校验（不跑示例、不加载共享库），已纳入 check_generated；
# 构建后校验（--verify-build）由 CI 的 gallery-verify job 显式构建目标后运行。
_termchart_add_py_target(generate_gallery gen_gallery.py --build-dir "${CMAKE_BINARY_DIR}")

add_custom_target(generate_all
    COMMENT "生成全部产物（数据表 / 附一 / 附四 / module_matrix）")
foreach(_t generate_unicode_tables generate_grapheme_tables generate_braille_table
        generate_turbo_table generate_dsl_samples generate_fixtures generate_geojson_samples
        generate_module_graph generate_api_docs generate_stats generate_gallery generate_single_header)
    if(TARGET ${_t})
        add_dependencies(generate_all ${_t})
    endif()
endforeach()

# ── 校验：护栏三件套 ──────────────────────────────────────────────────────
if(Python3_Interpreter_FOUND)
    add_custom_target(check_layers
        COMMAND ${Python3_EXECUTABLE} "${_gen_dir}/check_layers.py"
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        COMMENT "分层规则校验（禁止边 → 收窄边 → 层号）"
        VERBATIM)

    add_custom_target(check_header_only
        COMMAND ${Python3_EXECUTABLE} "${_gen_dir}/check_header_only.py"
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        COMMENT "头文件自洽性校验（include/ ↔ src/ 同路径同名）"
        VERBATIM)

    # termchart-cli（doctor/init/add/vendor）的离线回归：注入必须幂等、
    # dry-run 不许落盘、单头模式必须显式要静态库。真编译在 TERMCHART_CLI_E2E=1 下才有。
    add_custom_target(check_cli
        COMMAND ${Python3_EXECUTABLE} "${_gen_dir}/tests/test_termchart_cli.py"
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        COMMENT "termchart-cli 回归（doctor/init/add/vendor）"
        VERBATIM)

    # 单位字面量棘轮（规格 6.30）：布局/控件/图表层不许新增"裸数字当几何"。
    # 基线在 tools/unit_literal_baseline.txt，只许变小。
    add_custom_target(check_unit_literal
        COMMAND ${Python3_EXECUTABLE} "${_gen_dir}/check_unit_literal.py"
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        COMMENT "单位字面量门禁（新增裸数字几何即失败）"
        VERBATIM)

    # 概念治理（规格 6.31）：CI 只读，绝不跑会写文件的 relock。
    # 三项依次查：元数据是否齐全、指纹版本是否与 concepts.toml 一致、
    # 八条退出码与原子写约束是否仍成立（离线回归，不碰仓库 golden）。
    add_custom_target(check_concepts
        COMMAND ${Python3_EXECUTABLE} "${_gen_dir}/gen_golden_meta.py" --check
        COMMAND ${Python3_EXECUTABLE} "${_gen_dir}/golden_relock.py" --check
        COMMAND ${Python3_EXECUTABLE} "${_gen_dir}/check_concept_alignment.py"
        COMMAND ${Python3_EXECUTABLE} "${_gen_dir}/tests/test_golden_relock.py"
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        COMMENT "概念版本与 golden 指纹一致性（只读）"
        VERBATIM)

    # 文档覆盖率棘轮（公开头 `//` 宽松口径）：未文档声明只许减不许增，
    # 新增头文件必须 0 未文档；同时校验 Doxyfile 的 WARN_AS_ERROR 耦合锁。
    add_custom_target(check_doc_coverage
        COMMAND ${Python3_EXECUTABLE} "${_gen_dir}/check_doc_coverage.py"
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        COMMENT "公开头文档覆盖率棘轮与 Doxygen 配置耦合锁"
        VERBATIM)

    # 组件所有权纪律（规格 6.41）：组件成员只许 NodeHandle，裸指针只活在一次调用栈内。
    add_custom_target(check_no_raw_pointer
        COMMAND ${Python3_EXECUTABLE} "${_gen_dir}/check_no_raw_pointer_member.py"
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        COMMENT "组件裸指针成员门禁"
        VERBATIM)

    # 状态与通信纪律（规格 1.20.7 / 1.21.9）：组件不许知道 authority，Intent 必须可序列化。
    add_custom_target(check_state_channel
        COMMAND ${Python3_EXECUTABLE} "${_gen_dir}/check_state_channel.py"
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        COMMENT "状态通道纪律门禁"
        VERBATIM)

    # 结构描述与契约卡（规格 1.22.9 / 6.32）：唯一格式、纯数据 NodeDesc、契约卡闭合。
    add_custom_target(check_widget_contract
        COMMAND ${Python3_EXECUTABLE} "${_gen_dir}/check_widget_contract.py" --verify-style
        COMMAND ${Python3_EXECUTABLE} "${_gen_dir}/tests/test_gen_components.py"
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        COMMENT "结构描述与组件契约卡门禁（含 236 身份组件收敛回归）"
        VERBATIM)

    # §6 二十一组纪律总门禁（S15.4）：复用已有脚本 + 文本规则，统一退出点。
    add_custom_target(check_disciplines
        COMMAND ${Python3_EXECUTABLE} "${_gen_dir}/check_disciplines.py"
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        COMMENT "§6 二十一组纪律门禁"
        VERBATIM)

    # 公开头字符门禁：拒绝误入的韩文/假名/西里尔等脚本（曾在 behavior.hpp 出现 '은'）。
    add_custom_target(check_header_chars
        COMMAND ${Python3_EXECUTABLE} "${_gen_dir}/check_header_chars.py"
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        COMMENT "公开头字符门禁"
        VERBATIM)

    # §5 设计点自查（S15.7）与 §7 二十一组验收（S15.5）：验收的 doctest
    # 条目需要测试可执行体，构建后由 CI 的 acceptance job 带 --binary 跑。
    add_custom_target(check_design_points
        COMMAND ${Python3_EXECUTABLE} "${_gen_dir}/check_design_points.py"
        COMMAND ${Python3_EXECUTABLE} "${_gen_dir}/tests/test_acceptance.py"
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        COMMENT "§5 设计点自查与 §7 验收绑定回归"
        VERBATIM)

    add_custom_target(check_generated
        COMMAND ${Python3_EXECUTABLE} "${_gen_dir}/gen_unicode_tables.py" --check
        COMMAND ${Python3_EXECUTABLE} "${_gen_dir}/gen_grapheme_tables.py" --check
        COMMAND ${Python3_EXECUTABLE} "${_gen_dir}/gen_braille_table.py" --check
        COMMAND ${Python3_EXECUTABLE} "${_gen_dir}/gen_turbo_table.py" --check
        COMMAND ${Python3_EXECUTABLE} "${_gen_dir}/gen_dsl_samples.py" --check
        COMMAND ${Python3_EXECUTABLE} "${_gen_dir}/gen_fixtures.py" --check
        COMMAND ${Python3_EXECUTABLE} "${_gen_dir}/gen_geojson_samples.py" --check
        COMMAND ${Python3_EXECUTABLE} "${_gen_dir}/gen_module_graph.py" --check
        COMMAND ${Python3_EXECUTABLE} "${_gen_dir}/gen_api_docs.py" --check
        COMMAND ${Python3_EXECUTABLE} "${_gen_dir}/gen_stats.py" --check
        COMMAND ${Python3_EXECUTABLE} "${_gen_dir}/gen_color_names.py" --check
        COMMAND ${Python3_EXECUTABLE} "${_gen_dir}/gen_glyph_synthesis.py" --check
        COMMAND ${Python3_EXECUTABLE} "${_gen_dir}/gen_animation_catalog.py" --check
        COMMAND ${Python3_EXECUTABLE} "${_gen_dir}/gen_style_catalog.py" --check
        COMMAND ${Python3_EXECUTABLE} "${_gen_dir}/gen_symbol_catalog.py" --check
        COMMAND ${Python3_EXECUTABLE} "${_gen_dir}/gen_single_header.py" --check
        # 三桥绑定从 C ABI 头派生，纯 Python 解析、跨平台文本一致，进默认护栏。
        COMMAND ${Python3_EXECUTABLE} "${_gen_dir}/gen_bindings.py" --check
        COMMAND ${Python3_EXECUTABLE} "${_gen_dir}/gen_components.py" --check
        COMMAND ${Python3_EXECUTABLE} "${_gen_dir}/gen_capability_matrix.py" --check
        # gallery --check 为纯静态校验（索引/快照/PNG 元数据），不依赖构建产物；
        # 需要示例二进制与共享库的 --verify-build 在 CI 构建后 job（gallery-verify）跑。
        COMMAND ${Python3_EXECUTABLE} "${_gen_dir}/gen_gallery.py" --check
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        COMMENT "生成物与生成器一致（无 diff）"
        VERBATIM)

    add_custom_target(check_headers
        COMMAND ${Python3_EXECUTABLE} "${_gen_dir}/check_headers.py"
                --compiler "${CMAKE_CXX_COMPILER}" --include "${CMAKE_CURRENT_SOURCE_DIR}/include"
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        COMMENT "每头独立编译（自包含性）"
        VERBATIM)

    add_custom_target(check_comment_semantics
        COMMAND ${Python3_EXECUTABLE} "${_gen_dir}/check_comment_semantics.py"
        WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
        COMMENT "P1 注释语义三条机检（形容词/裸编号/中文头）"
        VERBATIM)
    add_custom_target(check_all
        COMMENT "全部护栏：分层 + 自洽 + 生成物 + 头文件自包含 + 单位字面量 + 概念指纹 + 文档覆盖率 + 所有权 + 状态通道 + 组件契约")
    add_dependencies(check_all check_comment_semantics check_layers check_header_only check_generated check_headers check_cli
                     check_unit_literal check_concepts check_doc_coverage check_no_raw_pointer
                     check_state_channel check_widget_contract check_disciplines
                     check_design_points check_header_chars)
endif()

# ── golden 快照 ─────────────────────────────────────────────────────────
# 快照由测试二进制自己写（TERMCHART_UPDATE_GOLDEN=1），所以这里必须先构建它。
if(Python3_Interpreter_FOUND AND TARGET termchart_tests)
    add_custom_target(generate_golden
        COMMAND ${Python3_EXECUTABLE} "${_gen_dir}/gen_golden.py"
                "$<TARGET_FILE:termchart_tests>"
        WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}"
        COMMENT "重新生成 tests/golden 快照"
        VERBATIM)
    add_dependencies(generate_golden termchart_tests)
endif()
