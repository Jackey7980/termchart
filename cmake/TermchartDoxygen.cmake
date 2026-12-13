# TermchartDoxygen.cmake —— 可选 target：docs_doxygen
#
# 找不到 Doxygen 就静默跳过（Doxygen 不是构建依赖，缺失不影响任何编译目标）。
# 单独构建文档：
#   cmake --build build/<preset> --target docs_doxygen
# 产物：build/doxygen/html/index.html（HTML），告警写 build/doxygen/warnings.log。

find_program(TERMCHART_DOXYGEN_EXECUTABLE NAMES doxygen)
if(TERMCHART_DOXYGEN_EXECUTABLE)
  add_custom_target(docs_doxygen
    COMMAND "${CMAKE_COMMAND}" -E make_directory
            "${CMAKE_CURRENT_BINARY_DIR}/doxygen"
    COMMAND "${TERMCHART_DOXYGEN_EXECUTABLE}" "${CMAKE_SOURCE_DIR}/Doxyfile"
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    COMMENT "Doxygen: 生成 include/ 的 API 文档到 build/doxygen/html"
    VERBATIM)
  message(STATUS "termchart: docs_doxygen target 已启用 (${TERMCHART_DOXYGEN_EXECUTABLE})")
else()
  message(STATUS "termchart: 未找到 doxygen，跳过 docs_doxygen target")
endif()
