# tests/CMakeLists.txt —— 测试构建
#
# 测试框架：vendored doctest（third_party/doctest/doctest.h），唯一来源。
# 每个用例文件对应一组主题；分层校验与生成物校验走 cmake 的 check_* 目标
# （它们是"全仓库"属性，不属于任何单个用例）。

add_executable(termchart_tests
    main.cpp

    # ── C ABI ──
    unit/capi/test_capi_ext.cpp

    # ── media ──
    unit/media/test_media_registry.cpp

    # ── core ──
    unit/core/test_core.cpp
    unit/core/test_grapheme.cpp
    unit/core/test_expected.cpp
    unit/core/test_buffer.cpp
    unit/core/test_sub_rect.cpp
    unit/core/test_node_handle.cpp
    unit/core/test_component_identity.cpp
    unit/core/test_unit.cpp

    # ── math ──
    unit/math/test_math.cpp
    unit/math/test_math_layer.cpp
    unit/math/test_data_ops.cpp
    unit/math/test_easing_full.cpp

    # ── animation（M0：缓动分发 / 交错 / 三参骨架）──
    unit/animation/test_catalog.cpp
    unit/animation/test_stagger.cpp

    # ── io ──
    unit/io/test_io.cpp
    unit/io/test_io_layer.cpp
    unit/io/test_xml.cpp

    # ── ingest ──（解析器已从 L01_io 迁入本层）
    unit/ingest/test_ingest.cpp

    # ── data ──
    unit/data/test_data.cpp
    unit/data/test_data_array.cpp
    unit/data/test_scalar_parse.cpp
    unit/data/test_dataframe.cpp
    unit/data/test_dataframe_ingest.cpp
    unit/data/test_autoviz_pipeline.cpp

    # ── autoviz ──
    unit/autoviz/test_autoviz.cpp

    # ── util ──
    unit/util/test_utf8.cpp
    unit/util/test_grapheme.cpp
    unit/util/test_wcwidth.cpp
    unit/util/test_text.cpp
    unit/util/test_format.cpp
    unit/util/test_util_misc.cpp
    unit/util/test_geo.cpp

    # ── color ──
    unit/color/test_color.cpp
    unit/color/test_color_resolve.cpp

    # ── term ──
    unit/term/test_term.cpp
    unit/term/test_term_size_waker.cpp

    # ── api ──
    unit/api/test_api.cpp
    unit/api/test_print_image.cpp

    # ── render ──
    unit/render/test_render.cpp
    unit/render/test_diff_damage.cpp
    unit/render/test_sgr.cpp
    unit/render/test_render_compositor.cpp
    unit/render/test_frame.cpp

    # ── scene ──
    unit/style/test_color_names.cpp
    unit/style/test_glyph_synthesis.cpp
    unit/style/test_style_catalog.cpp
    unit/style/test_symbol_catalog.cpp
    unit/scene/test_scene.cpp
    unit/scene/test_scene_bounds.cpp
    unit/scene/test_stateful_visitor.cpp

    # ── gui ──（平行栈渲染核心）
    unit/gui/test_gui_font.cpp
    unit/gui/test_gui_cells.cpp
    unit/gui/test_gui_scene_renderer.cpp
    unit/gui/test_gui_stack.cpp
    unit/gui/test_gui_metrics.cpp
    unit/gui/test_gui_hover.cpp
    unit/gui/test_gui_theme_view.cpp

    # ── canvas ──
    unit/canvas/test_canvas.cpp
    unit/canvas/test_canvas_geometry.cpp
    unit/canvas/test_canvas_path_layer.cpp
    unit/canvas/test_connector.cpp

    # ── util ──（与既有 misc/grapheme/text/utf8/wcwidth 并列）
    unit/util/test_base64.cpp
    unit/util/test_geom.cpp
    unit/util/test_util_time.cpp
    unit/util/test_util_file.cpp

    # ── scale ──
    unit/scale/test_scale.cpp
    unit/scale/test_nice.cpp
    unit/scale/test_ticks.cpp
    unit/scale/test_scale_registry.cpp
    unit/scale/test_scale_discrete.cpp

    # ── font / text_shaping ──
    unit/font/test_font_backend_p0.cpp
    unit/font/test_font_bdf.cpp
    unit/font/test_font_cff.cpp
    unit/font/test_font_cff2.cpp
    unit/font/test_font_color.cpp
    unit/font/test_font_dfont.cpp
    unit/font/test_font_face.cpp
    unit/font/test_font_fnt.cpp
    unit/font/test_font_pcf.cpp
    unit/font/test_font_pfr.cpp
    unit/font/test_font_set.cpp
    unit/font/test_font_type1.cpp
    unit/font/test_font_woff.cpp
    unit/font/test_font_woff2.cpp
    unit/font/test_font_ufo.cpp
    unit/font/test_glyph_rasterizer.cpp
    unit/font/test_font_variable.cpp
    unit/font/test_ttf_font.cpp
    unit/font/test_ttf_font_outline.cpp
    unit/font/test_sfnt_writer_transform.cpp
    unit/font/test_woff_writer_transform.cpp
    unit/font/test_font_validate_transform.cpp
    unit/font/test_subset_transform.cpp
    unit/font/test_font_convert.cpp
    unit/font/test_ttx_transform.cpp
    unit/font/test_instance_transform.cpp
    unit/font/test_font_merge_transform.cpp
    unit/font/test_table_edit_transform.cpp
    unit/text_shaping/test_script_analyzer.cpp
    unit/text_shaping/test_shaping.cpp
    unit/text_shaping/test_shape_pipeline.cpp
    unit/text_shaping/test_cluster_width.cpp

    # ── image ──
    unit/image/test_field.cpp
    unit/image/test_bitmap.cpp
    unit/image/test_png_encode.cpp
    unit/image/test_jpeg_encode.cpp
    unit/image/test_image_export.cpp
    unit/image/test_mp4_encode.cpp
    unit/image/test_gif_encode.cpp
    unit/image/test_webp_encode.cpp
    unit/image/test_webp_decode.cpp
    unit/image/test_png_decode.cpp
    unit/image/test_image_convert.cpp
    unit/image/test_bmp.cpp
    unit/image/test_stb_image.cpp
    unit/image/test_cabac.cpp
    unit/image/test_intra_prediction.cpp
    unit/image/test_hevc_mpm.cpp
    unit/image/test_hevc_scan.cpp
    unit/image/test_hevc_interp.cpp
    unit/image/test_hevc_multiref.cpp
    unit/image/test_hevc_bslice.cpp
    unit/image/test_hevc_deblocking.cpp
    unit/image/test_hevc_sao.cpp
    unit/image/test_hevc_rdo.cpp
    unit/image/test_hevc_qp.cpp
    unit/image/test_hevc_transform.cpp
    unit/image/test_hevc_transform_skip.cpp
    unit/image/test_hevc_tu_sizes.cpp
    unit/image/test_av1_obu.cpp
    unit/image/test_av1_range_coder.cpp
    unit/image/test_av1_cdf.cpp
    unit/image/test_av1_intra_edge.cpp
    unit/image/test_av1_transform.cpp
    unit/image/test_av1_deblock.cpp
    unit/image/test_av1_stage78.cpp
    unit/image/test_av1_me.cpp
    unit/image/test_av1_encoder.cpp
    unit/image/test_codec_stress.cpp
    unit/math/spatial3d/test_spatial3d.cpp
    unit/math/spatial3d/test_spatial3d_transform.cpp
    unit/math/spatial4d/test_spatial4d.cpp
    unit/math/spatial4d/test_spatial4d_geom.cpp
    unit/math/mesh/test_mesh_pipeline.cpp
    unit/math/numeric/test_numeric.cpp
    unit/math/shape/test_shape.cpp
    unit/chart/spatial3d/test_scatter_surface.cpp
    unit/chart/spatial3d/test_chart3d_expansion.cpp
    unit/chart/spatial4d/test_wire4d.cpp
    unit/chart/spatial4d/test_chart4d_expansion.cpp

    # ── raster ──
    unit/raster/test_raster_braille.cpp
    unit/raster/test_raster_halfblock.cpp
    unit/raster/test_raster_quadrant.cpp
    unit/raster/test_raster_block.cpp
    unit/raster/test_raster_ascii.cpp
    unit/raster/test_raster_registry.cpp
    unit/raster/test_raster_sextant.cpp

    # ── layout ──
    unit/layout/test_layout_axis.cpp
    unit/layout/test_layout_extras.cpp
    unit/layout/test_reference.cpp
    unit/layout/test_metrics.cpp
    unit/layout/test_layout_core.cpp

    # ── chart ──
    unit/chart/test_chart_registry.cpp
    unit/chart/test_chart_cartesian.cpp
    unit/chart/test_chart_extras.cpp
    unit/chart/test_chart_area_step.cpp
    unit/chart/test_chart_hist_heatmap.cpp
    unit/chart/test_chart_cartesian_a.cpp
    unit/chart/test_chart_cartesian_b.cpp
    unit/chart/test_chart_polar.cpp
    unit/chart/test_chart_statistical.cpp
    unit/chart/test_chart_financial.cpp
    unit/chart/test_chart_hierarchical.cpp
    unit/chart/geo/test_geo_map.cpp
    unit/chart/test_chart_flow.cpp
    unit/chart/test_chart_geo.cpp
    unit/chart/test_chart_text.cpp
    unit/chart/test_chart_indicator.cpp
    unit/chart/test_chart_financial_indicators.cpp
    unit/chart/test_chart_animation.cpp
    unit/chart/test_chart_scene.cpp
    unit/chart/test_chart_to_scene_batch.cpp
    unit/chart/test_chart_to_scene_batch2.cpp
    unit/chart/test_chart_to_scene_batch3.cpp
    unit/chart/test_chart_to_scene_batch4.cpp
    unit/chart/test_chart_to_scene_batch5.cpp
    unit/chart/test_scene_animation.cpp
    unit/chart/test_scene_animation_spec.cpp
    unit/chart/test_chart_palette.cpp

    # ── document ──
    unit/document/test_doc_ir.cpp

    # ── protocol ──
    unit/protocol/test_protocol_sixel.cpp
    unit/protocol/test_protocol_kitty.cpp
    unit/protocol/test_protocol_iterm2.cpp
    unit/protocol/test_protocol_fallback.cpp
    unit/protocol/test_protocol_detect.cpp

    # ── term ──
    unit/term/test_term_sequences.cpp
    unit/term/test_capability_probe.cpp

    # ── interaction ──
    unit/interaction/test_interaction_input.cpp
    unit/interaction/test_interaction_hit.cpp
    unit/interaction/test_interaction_spatial_index.cpp
    unit/interaction/test_interaction_legend.cpp
    unit/interaction/test_interaction_highlight.cpp
    unit/interaction/test_interaction_select.cpp
    unit/interaction/test_interaction_brush.cpp
    unit/interaction/test_interaction_immediate.cpp
    unit/interaction/test_interaction_viewport.cpp
    unit/interaction/test_interaction_overlay.cpp
    unit/interaction/test_interaction_data_zoom.cpp

    # ── graph ──
    unit/graph/test_graph.cpp
    unit/graph/test_graph_shapes.cpp
    unit/graph/test_graph_layout_polar.cpp
    unit/graph/test_wiregrid.cpp
    unit/graph/test_graph_layout.cpp
    unit/graph/test_graph_layout_tree.cpp
    unit/graph/test_graph_layout_force.cpp
    unit/graph/test_graph_route.cpp
    unit/graph/test_graph_route_curves.cpp
    unit/graph/test_graph_junction.cpp
    unit/graph/test_graph_render.cpp
    unit/graph/test_diagrams_flow.cpp
    unit/graph/test_diagrams_orgchart.cpp
    unit/graph/test_graph_layout_metro_cluster.cpp
    unit/graph/test_graph_route_obstacle_bundling.cpp
    unit/graph/test_graph_route_obstacle_fix.cpp
    unit/graph/test_graph_kamada_kawai.cpp
    unit/graph/test_graph_sugiyama.cpp
    unit/graph/test_diagrams_dag.cpp
    unit/graph/test_diagrams_uml.cpp
    unit/graph/test_diagrams_network.cpp
    unit/graph/test_diagrams_relation.cpp

    # ── backend ──
    unit/backend/test_backend_snapshot.cpp
    unit/backend/test_backend_vector.cpp
    unit/backend/test_backend_structured.cpp
    unit/backend/test_backend_extra.cpp
    unit/backend/test_pdf_backend.cpp
    unit/backend/test_eps_backend.cpp
    unit/backend/test_backend_text_outline.cpp

    # ── dsl ──
    unit/dsl/test_dsl_mermaid.cpp
    unit/dsl/test_dsl_dot.cpp
    unit/dsl/test_dsl_plantuml.cpp
    unit/dsl/test_dsl_csv.cpp
    unit/dsl/test_dsl_json.cpp
    unit/dsl/test_dsl_fixtures.cpp
    unit/dsl/test_dsl_d2.cpp
    unit/dsl/test_dsl_ast.cpp

    # ── network ──
    unit/network/test_network.cpp
    unit/network/test_http.cpp
    unit/network/test_proxy.cpp

    # ── 跨模块不变量 ──
    unit/test_contracts.cpp

    # ── backend ──
    unit/backend/test_embedded_host.cpp

    # ── widget ──
    unit/widget/test_widget.cpp
    unit/widget/test_controls.cpp
    unit/widget/test_ui_runtime.cpp
    unit/widget/test_widget_s0.cpp
    unit/widget/test_node_arena.cpp
    unit/widget/test_state_channel.cpp
    unit/widget/test_node_desc.cpp
    unit/widget/test_style.cpp
    unit/widget/test_virtual.cpp
    unit/widget/test_component.cpp
            unit/widget/test_contract_behavior.cpp
            unit/widget/test_p2_semantics.cpp
    unit/widget/test_behavior_layer.cpp
    unit/widget/test_interaction_s9.cpp

    # ── plugin / app ──
    unit/plugin/test_plugin.cpp
    unit/app/test_app.cpp
    unit/app/test_runtime.cpp
    unit/app/test_ports_extensions.cpp

    # ── 结构不变量 ──
    unit/test_layering.cpp
    unit/test_fixtures.cpp

    # ── golden ──
    golden/golden_runner.cpp
    golden/test_golden_ansi_props.cpp
    golden/test_golden_exports.cpp
    golden/test_golden_scene_raster.cpp
    golden/test_golden_chart_spatial.cpp
    golden/test_contract_golden.cpp

    # ── 集成 ──
    integration/test_terminal_restore.cpp
    integration/test_full_render.cpp
    integration/test_roundtrip_scene.cpp
    integration/test_headless_pipeline.cpp
    integration/test_interaction_graph.cpp
    integration/test_app_loop.cpp
    integration/test_thread_post.cpp
    integration/test_resize.cpp

    # ── 可扩展性契约实验（ROADMAP 阶段 3）──
    integration/replace_backend_html_pre.cpp
    integration/replace_chart_radial.cpp
    integration/replace_raster_custom.cpp
)

target_link_libraries(termchart_tests PRIVATE termchart termchart_gui termchart_capi_static)

# 测试要覆盖 Trace 级日志：编译期开关默认只到 Info（见 util/logging.hpp）。
# TERMCHART_GOLDEN_DEFAULT_DIR：快照目录的编译期默认值，让用例与 cwd 无关。
target_compile_definitions(termchart_tests PRIVATE
    DOCTEST_CONFIG_USE_STD_HEADERS
    TERMCHART_MAX_LOG_LEVEL=5
    TERMCHART_GOLDEN_DEFAULT_DIR="${CMAKE_CURRENT_SOURCE_DIR}/../tests/golden"
    # 同理：夹具目录用编译期常量，解析样例不依赖 cwd。
    TERMCHART_FIXTURES_DIR="${CMAKE_CURRENT_SOURCE_DIR}/fixtures")

target_include_directories(termchart_tests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/..
        ${CMAKE_CURRENT_SOURCE_DIR}/../libs/capi/include
)

# vendored 第三方头按 SYSTEM 引入：它的告警不该混进我们的构建输出（否则"零警告"
# 每升一次编译器就要多背几条噪声，而且我们既不该也不方便去改它）。
target_include_directories(termchart_tests SYSTEM PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../third_party/doctest
)

# stb 同样按 SYSTEM 引入；仅当启用 stb_image 才需要（测试直接引用 stb_image_write）。
if(TERMCHART_HAVE_STB_IMAGE)
    target_include_directories(termchart_tests SYSTEM PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/../third_party/stb)
    target_compile_definitions(termchart_tests PRIVATE TERMCHART_HAVE_STB_IMAGE=1)
endif()

termchart_set_warnings(termchart_tests)
termchart_apply_sanitizers(termchart_tests)

add_test(NAME termchart_tests COMMAND termchart_tests)

# 单个用例快跑：ctest -R golden
add_test(NAME tests_golden COMMAND termchart_tests --test-case=*golden*)
add_test(NAME tests_render COMMAND termchart_tests --test-case=*render*)
add_test(NAME tests_core COMMAND termchart_tests --test-case=*core*)
add_test(NAME tests_util COMMAND termchart_tests --test-case=*util*)

# ── AV1 端到端对拍探针 ────────────────────────────────────────────────
# 把编码器包成"给一组运动参数就写 IVF + 重建 YUV"的最小驱动，供
# tools/verify_av1_qidx.py（qidx 全档 / 运动×qidx 交叉）与
# tools/verify_av1_stage8.py（阶段八矩阵）用**外部解码器**逐字节比对，
# 不用自家解码器自证。nightly 也用这个产物，脚本里不再手工拼源文件列表。
add_executable(av1_stage8_probe ${CMAKE_CURRENT_SOURCE_DIR}/../tools/av1_stage8_probe.cpp)
target_link_libraries(av1_stage8_probe PRIVATE termchart)
target_include_directories(av1_stage8_probe PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/../include
    ${CMAKE_CURRENT_SOURCE_DIR}/../src
)
termchart_set_warnings(av1_stage8_probe)

# 缺 ffmpeg 时脚本自己打印 SKIP 并返回 0（dav1d / ffmpeg 只在测试期引入），
# 所以这项可以进默认 ctest 而不会在无外部解码器的机器上假红。
# 这里自己 find_package：顶层 include(TermchartGenerate) 在本子目录之后才执行。
find_package(Python3 COMPONENTS Interpreter QUIET)
if(Python3_Interpreter_FOUND)
    add_test(NAME av1_qidx_oracle
             COMMAND ${Python3_EXECUTABLE}
                     ${CMAKE_CURRENT_SOURCE_DIR}/../tools/verify_av1_qidx.py
                     --probe $<TARGET_FILE:av1_stage8_probe> --quick
                     --random-cases 8)
    set_tests_properties(av1_qidx_oracle PROPERTIES LABELS "av1;oracle")
endif()

# fuzz 目标：默认不构建（TERMCHART_ENABLE_FUZZING=OFF）。放在 tests/ 之下是因为
# 规格把 fuzz/ 归在 tests/ 里；开关判断与目标清单在 tests/fuzz/CMakeLists.txt 里。
if(TERMCHART_ENABLE_FUZZING)
    add_subdirectory(fuzz)
endif()
